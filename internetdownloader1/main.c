/*
 * internetdownloader.c
 *
 * Transparent-ish HTTP proxy that preserves original request paths when caching.
 * - Caches GET/HEAD response bodies and headers under $HOME/internetdownloader/<host>/<original-path>
 * - If path is "/" or ends with "/", saves as index.html in that directory
 * - Rejects paths containing ".." to avoid directory traversal
 * - Supports CONNECT tunneling for HTTPS (no interception)
 *
 * Build:
 *   gcc -O2 -Wall -o internetdownloader internetdownloader.c
 *
 * Notes:
 * - Simple HTTP parsing; not production-grade.
 * - Cache grows without eviction; add policies for production.
 */

#define _GNU_SOURCE
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <signal.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define LISTEN_PORT 8080
#define BACKLOG 128
#define BUF_SIZE 8192
#define CACHE_ROOT_ENV "HOME"
#define CACHE_DIRNAME "internetdownloader"

static volatile sig_atomic_t running = 1;

/* --- Logging helpers --- */
static void die(const char *fmt, ...) {
    va_list ap; va_start(ap, fmt); vfprintf(stderr, fmt, ap); va_end(ap);
    perror(" "); exit(EXIT_FAILURE);
}
static void info(const char *fmt, ...) {
    va_list ap; va_start(ap, fmt); vfprintf(stdout, fmt, ap); va_end(ap); fputc('\n', stdout);
}

/* --- Signals --- */
static void on_sigint(int sig) { (void)sig; running = 0; }

/* --- Small utilities --- */
static int set_nonblocking(int fd) {
    int flags = fcntl(fd, F_GETFL, 0);
    if (flags == -1) return -1;
    return fcntl(fd, F_SETFL, flags | O_NONBLOCK);
}

/* mkdir -p */
static int mkdir_p(const char *path) {
    char tmp[4096];
    if (strlen(path) >= sizeof(tmp)) return -1;
    strcpy(tmp, path);
    size_t len = strlen(tmp);
    if (len == 0) return -1;
    if (tmp[len - 1] == '/') tmp[len - 1] = '\0';
    for (char *p = tmp + 1; *p; p++) {
        if (*p == '/') {
            *p = '\0';
            if (mkdir(tmp, 0755) && errno != EEXIST) return -1;
            *p = '/';
        }
    }
    if (mkdir(tmp, 0755) && errno != EEXIST) return -1;
    return 0;
}

/* --- Small structs --- */
typedef struct { int fd; char buf[BUF_SIZE]; ssize_t len; } conn_t;
typedef struct {
    char host[512];
    char path[1024];
    char cache_file[4096];
    char meta_file[4096];
} cache_t;

/* Build base cache directory path */
static void build_cache_base(char *out, size_t outlen, const char *host) {
    const char *home = getenv(CACHE_ROOT_ENV);
    if (!home) home = ".";
    snprintf(out, outlen, "%s/%s/%s", home, CACHE_DIRNAME, host);
}

/* Validate path and mirror it under host directory.
 * - Rejects paths containing ".."
 * - If path ends with '/', append "index.html"
 * - Produces cache_file and meta_file paths
 */
static int cache_init_mirror(cache_t *c, const char *host, const char *path) {
    if (strstr(path, "..")) return -1; /* reject traversal */
    strncpy(c->host, host, sizeof(c->host) - 1);
    strncpy(c->path, path, sizeof(c->path) - 1);

    char base[4096];
    build_cache_base(base, sizeof(base), host);

    /* ensure base exists */
    if (mkdir_p(base) != 0) return -1;

    /* build full path: base + path */
    /* path is expected to start with '/' */
    if (path[0] != '/') return -1;

    char full[4096];
    if (path[strlen(path) - 1] == '/') {
        /* directory path -> index.html */
        if (snprintf(full, sizeof(full), "%s%sindex.html", base, path) >= (int)sizeof(full)) return -1;
    } else {
        if (snprintf(full, sizeof(full), "%s%s", base, path) >= (int)sizeof(full)) return -1;
    }

    /* create parent directories for full */
    char parent[4096];
    strncpy(parent, full, sizeof(parent) - 1);
    parent[sizeof(parent) - 1] = '\0';
    char *last_slash = strrchr(parent, '/');
    if (last_slash) {
        *last_slash = '\0';
        if (mkdir_p(parent) != 0) return -1;
    }

    strncpy(c->cache_file, full, sizeof(c->cache_file) - 1);
    snprintf(c->meta_file, sizeof(c->meta_file), "%s.meta", c->cache_file);
    return 0;
}

/* --- Request parsing --- */
/* Parse request line and Host header. Returns 0 on success. */
static int parse_request(const char *buf, size_t len, char *method, size_t mlen, char *path, size_t plen, char *host, size_t hlen) {
    const char *p = buf;
    const char *end = buf + len;
    const char *line_end = memchr(p, '\n', end - p);
    if (!line_end) return -1;
    size_t line_len = line_end - p;
    char line[1024];
    size_t copy_len = line_len < sizeof(line) - 1 ? line_len : sizeof(line) - 1;
    memcpy(line, p, copy_len);
    line[copy_len] = '\0';
    char *tok = strtok(line, " \t\r\n");
    if (!tok) return -1;
    strncpy(method, tok, mlen - 1);
    tok = strtok(NULL, " \t\r\n");
    if (!tok) return -1;
    strncpy(path, tok, plen - 1);

    const char *hdr = p;
    while (hdr < end) {
        const char *next = memchr(hdr, '\n', end - hdr);
        if (!next) break;
        size_t l = next - hdr;
        if (l >= 5 && (hdr[0] == 'H' || hdr[0] == 'h')) {
            if (strncasecmp(hdr, "Host:", 5) == 0) {
                const char *val = hdr + 5;
                while (val < next && (*val == ' ' || *val == '\t')) val++;
                size_t vlen = next - val;
                while (vlen > 0 && (val[vlen - 1] == '\r' || val[vlen - 1] == '\n' || val[vlen - 1] == ' ')) vlen--;
                size_t tocopy = vlen < hlen - 1 ? vlen : hlen - 1;
                memcpy(host, val, tocopy);
                host[tocopy] = '\0';
                return 0;
            }
        }
        hdr = next + 1;
    }
    return -1;
}

/* --- Reachability check using select() (portable) --- */
static bool host_reachable(const char *host, int timeout_ms) {
    struct addrinfo hints = {0}, *res = NULL, *rp;
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    if (getaddrinfo(host, "80", &hints, &res) != 0) return false;
    bool ok = false;
    for (rp = res; rp; rp = rp->ai_next) {
        int s = socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
        if (s < 0) continue;
        set_nonblocking(s);
        int rc = connect(s, rp->ai_addr, rp->ai_addrlen);
        if (rc == 0) { ok = true; close(s); break; }
        if (errno == EINPROGRESS) {
            fd_set wf;
            FD_ZERO(&wf);
            FD_SET(s, &wf);
            struct timeval tv;
            tv.tv_sec = timeout_ms / 1000;
            tv.tv_usec = (timeout_ms % 1000) * 1000;
            int sel = select(s + 1, NULL, &wf, NULL, &tv);
            if (sel > 0 && FD_ISSET(s, &wf)) {
                int err = 0; socklen_t len = sizeof(err);
                if (getsockopt(s, SOL_SOCKET, SO_ERROR, &err, &len) == 0 && err == 0) { ok = true; close(s); break; }
            }
        }
        close(s);
    }
    freeaddrinfo(res);
    return ok;
}

/* --- Forwarding and caching for HTTP GET/HEAD --- */
static void forward_and_cache(conn_t *c, const cache_t *cache, const char *request, size_t req_len, const char *method) {
    struct addrinfo hints = {0}, *res = NULL, *rp;
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    if (getaddrinfo(cache->host, "80", &hints, &res) != 0) {
        dprintf(c->fd, "HTTP/1.1 502 Bad Gateway\r\nConnection: close\r\nContent-Length: 11\r\n\r\nBad Gateway");
        return;
    }

    int up = -1;
    for (rp = res; rp; rp = rp->ai_next) {
        up = socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
        if (up < 0) continue;
        if (connect(up, rp->ai_addr, rp->ai_addrlen) == 0) break;
        close(up);
        up = -1;
    }
    if (up < 0) {
        dprintf(c->fd, "HTTP/1.1 502 Bad Gateway\r\nConnection: close\r\nContent-Length: 11\r\n\r\nBad Gateway");
        freeaddrinfo(res);
        return;
    }

    /* send request upstream */
    ssize_t sent = 0;
    while (sent < (ssize_t)req_len) {
        ssize_t w = send(up, request + sent, req_len - sent, 0);
        if (w <= 0) { close(up); freeaddrinfo(res); return; }
        sent += w;
    }

    /* prepare temp cache file (only for GET/HEAD) */
    char tmp_cache[4096];
    snprintf(tmp_cache, sizeof(tmp_cache), "%s.tmp", cache->cache_file);
    FILE *cache_fp = NULL;
    FILE *meta_fp = NULL;
    bool do_cache = (strcasecmp(method, "GET") == 0 || strcasecmp(method, "HEAD") == 0);
    if (do_cache) {
        cache_fp = fopen(tmp_cache, "wb");
        meta_fp = fopen(cache->meta_file, "w");
    }

    /* read response, forward to client, and write to cache if applicable */
    char buf[BUF_SIZE];
    ssize_t r;
    bool header_done = false;
    char header_acc[16384];
    size_t header_acc_len = 0;

    while ((r = recv(up, buf, sizeof(buf), 0)) > 0) {
        /* forward to client */
        ssize_t off = 0;
        while (off < r) {
            ssize_t w = send(c->fd, buf + off, r - off, 0);
            if (w <= 0) break;
            off += w;
        }

        /* accumulate header until CRLFCRLF */
        if (!header_done) {
            size_t copy = (header_acc_len + (size_t)r < sizeof(header_acc) - 1) ? (size_t)r : (sizeof(header_acc) - 1 - header_acc_len);
            memcpy(header_acc + header_acc_len, buf, copy);
            header_acc_len += copy;
            header_acc[header_acc_len] = '\0';
            char *endhdr = strstr(header_acc, "\r\n\r\n");
            if (endhdr) {
                header_done = true;
                if (meta_fp) {
                    char *line_end = strstr(header_acc, "\r\n");
                    if (line_end) {
                        *line_end = '\0';
                        fprintf(meta_fp, "Status: %s\n", header_acc);
                        *line_end = '\r';
                    }
                    /* write all headers to meta file */
                    char *hdrptr = line_end ? line_end + 2 : header_acc;
                    fprintf(meta_fp, "%s\n", hdrptr);
                    fflush(meta_fp);
                }
                size_t hdr_total = (endhdr - header_acc) + 4;
                size_t body_in_acc = header_acc_len > hdr_total ? header_acc_len - hdr_total : 0;
                if (cache_fp && body_in_acc > 0) fwrite(header_acc + hdr_total, 1, body_in_acc, cache_fp);
            }
        } else {
            if (cache_fp) fwrite(buf, 1, r, cache_fp);
        }
    }

    if (cache_fp) { fclose(cache_fp); rename(tmp_cache, cache->cache_file); }
    if (meta_fp) fclose(meta_fp);
    close(up);
    freeaddrinfo(res);
}

/* Serve cached file and metadata */
static void serve_cached(conn_t *c, const cache_t *cache) {
    FILE *f = fopen(cache->cache_file, "rb");
    if (!f) {
        dprintf(c->fd, "HTTP/1.1 503 Service Unavailable\r\nConnection: close\r\nContent-Length: 19\r\n\r\nService Unavailable");
        return;
    }

    char content_type[256] = "application/octet-stream";
    FILE *meta = fopen(cache->meta_file, "r");
    if (meta) {
        char line[512];
        while (fgets(line, sizeof(line), meta)) {
            if (strncasecmp(line, "Content-Type:", 13) == 0) {
                char *v = line + 13;
                while (*v == ' ' || *v == '\t') v++;
                size_t l = strlen(v);
                while (l > 0 && (v[l-1] == '\r' || v[l-1] == '\n')) v[--l] = '\0';
                strncpy(content_type, v, sizeof(content_type) - 1);
                break;
            }
        }
        fclose(meta);
    }

    fseek(f, 0, SEEK_END);
    long fsize = ftell(f);
    fseek(f, 0, SEEK_SET);

    dprintf(c->fd, "HTTP/1.1 200 OK\r\nContent-Type: %s\r\nContent-Length: %ld\r\nConnection: close\r\n\r\n", content_type, fsize);

    char buf[BUF_SIZE];
    size_t r;
    while ((r = fread(buf, 1, sizeof(buf), f)) > 0) {
        ssize_t off = 0;
        while (off < (ssize_t)r) {
            ssize_t w = send(c->fd, buf + off, r - off, 0);
            if (w <= 0) break;
            off += w;
        }
    }
    fclose(f);
}

/* --- CONNECT tunneling (no interception) --- */
static int parse_host_port(const char *s, char *host, size_t hlen, char *port, size_t plen) {
    const char *colon = strchr(s, ':');
    if (!colon) {
        strncpy(host, s, hlen - 1);
        strncpy(port, "443", plen - 1);
        return 0;
    }
    size_t hsz = colon - s;
    if (hsz >= hlen) hsz = hlen - 1;
    memcpy(host, s, hsz);
    host[hsz] = '\0';
    const char *p = colon + 1;
    size_t psz = strlen(p);
    if (psz >= plen) psz = plen - 1;
    memcpy(port, p, psz);
    port[psz] = '\0';
    return 0;
}

/* Relay bytes between two sockets until EOF or error */
static void relay_loop(int a, int b) {
    fd_set rd;
    int maxfd = (a > b ? a : b) + 1;
    char buf[BUF_SIZE];
    while (1) {
        FD_ZERO(&rd);
        FD_SET(a, &rd);
        FD_SET(b, &rd);
        int r = select(maxfd, &rd, NULL, NULL, NULL);
        if (r < 0) {
            if (errno == EINTR) continue;
            break;
        }
        if (FD_ISSET(a, &rd)) {
            ssize_t n = recv(a, buf, sizeof(buf), 0);
            if (n <= 0) break;
            ssize_t off = 0;
            while (off < n) {
                ssize_t w = send(b, buf + off, n - off, 0);
                if (w <= 0) break;
                off += w;
            }
        }
        if (FD_ISSET(b, &rd)) {
            ssize_t n = recv(b, buf, sizeof(buf), 0);
            if (n <= 0) break;
            ssize_t off = 0;
            while (off < n) {
                ssize_t w = send(a, buf + off, n - off, 0);
                if (w <= 0) break;
                off += w;
            }
        }
    }
}

/* Handle CONNECT request: open upstream and relay */
static void handle_connect(conn_t *c, const char *target) {
    char host[512] = {0}, port[16] = {0};
    parse_host_port(target, host, sizeof(host), port, sizeof(port));

    struct addrinfo hints = {0}, *res = NULL, *rp;
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    if (getaddrinfo(host, port, &hints, &res) != 0) {
        dprintf(c->fd, "HTTP/1.1 502 Bad Gateway\r\nConnection: close\r\nContent-Length: 11\r\n\r\nBad Gateway");
        return;
    }

    int up = -1;
    for (rp = res; rp; rp = rp->ai_next) {
        up = socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
        if (up < 0) continue;
        if (connect(up, rp->ai_addr, rp->ai_addrlen) == 0) break;
        close(up);
        up = -1;
    }
    freeaddrinfo(res);

    if (up < 0) {
        dprintf(c->fd, "HTTP/1.1 502 Bad Gateway\r\nConnection: close\r\nContent-Length: 11\r\n\r\nBad Gateway");
        return;
    }

    dprintf(c->fd, "HTTP/1.1 200 Connection Established\r\n\r\n");
    relay_loop(c->fd, up);
    close(up);
}

/* --- Connection handling --- */
static ssize_t read_request(conn_t *c) {
    ssize_t r = recv(c->fd, c->buf, sizeof(c->buf) - 1, 0);
    if (r <= 0) return r;
    c->buf[r] = '\0';
    c->len = r;
    return r;
}

static void handle_connection(int client_fd) {
    conn_t c = { .fd = client_fd, .len = 0 };
    if (read_request(&c) <= 0) { close(client_fd); return; }

    char method[16] = {0}, path[1024] = {0}, host[512] = {0};
    if (parse_request(c.buf, c.len, method, sizeof(method), path, sizeof(path), host, sizeof(host)) != 0) {
        dprintf(client_fd, "HTTP/1.1 400 Bad Request\r\nConnection: close\r\nContent-Length: 11\r\n\r\nBad Request");
        close(client_fd);
        return;
    }

    if (strcasecmp(method, "CONNECT") == 0) {
        handle_connect(&c, path);
        close(client_fd);
        return;
    }

    /* Mirror path exactly under host directory (reject "..") */
    cache_t cache;
    if (cache_init_mirror(&cache, host, path) != 0) {
        dprintf(client_fd, "HTTP/1.1 400 Bad Request\r\nConnection: close\r\nContent-Length: 11\r\n\r\nBad Request");
        close(client_fd);
        return;
    }

    bool online = host_reachable(host, 500); /* 500 ms timeout */
    if (online) forward_and_cache(&c, &cache, c.buf, (size_t)c.len, method);
    else serve_cached(&c, &cache);

    close(client_fd);
}

/* --- Server setup --- */
static int create_listen_socket(int port) {
    int s = socket(AF_INET, SOCK_STREAM, 0);
    if (s < 0) return -1;
    int opt = 1;
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(port);
    if (bind(s, (struct sockaddr*)&addr, sizeof(addr)) < 0) { close(s); return -1; }
    if (listen(s, BACKLOG) < 0) { close(s); return -1; }
    return s;
}

int main(void) {
    signal(SIGINT, on_sigint);
    signal(SIGTERM, on_sigint);

    int listen_fd = create_listen_socket(LISTEN_PORT);
    if (listen_fd < 0) die("failed to create listen socket");

    info("internetdownloader listening on port %d", LISTEN_PORT);

    while (running) {
        struct sockaddr_in cli;
        socklen_t clilen = sizeof(cli);
        int client_fd = accept(listen_fd, (struct sockaddr*)&cli, &clilen);
        if (client_fd < 0) {
            if (errno == EINTR) continue;
            perror("accept");
            break;
        }

        pid_t pid = fork();
        if (pid < 0) {
            close(client_fd);
            continue;
        } else if (pid == 0) {
            close(listen_fd);
            handle_connection(client_fd);
            _exit(0);
        } else {
            close(client_fd);
            while (waitpid(-1, NULL, WNOHANG) > 0) {}
        }
    }

    close(listen_fd);
    info("shutting down");
    return 0;
}
