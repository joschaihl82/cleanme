// socks5_http_test.c
// Build: gcc -O2 -std=c11 socks5_http_test.c -o socks5_http_test
// Usage: ./socks5_http_test socks5.txt [-t_connect 50] [-t_io 500] [-v]
//
// For each SOCKS5 proxy (IP:PORT) in socks5.txt:
//  1) TCP non-blocking connect (timeout t_connect ms)
//  2) SOCKS5 no-auth handshake
//  3) SOCKS5 CONNECT to default target 93.184.216.34:80 (example.com)
//  4) Send HTTP GET / and read a small response chunk (timeout t_io ms)
//  5) Report success/failure, bytes received, and timing

#define _POSIX_C_SOURCE 200809L
#include <arpa/inet.h>
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <netdb.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>

#define MAX_LINE 256

typedef struct {
    char host[64];
    int port;
    long long connect_ns;  // TCP connect latency
    int ok;                // 1 if HTTP data received via SOCKS
    int bytes_read;        // bytes from HTTP response
} ProxyTest;

static long long now_ns(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (long long)ts.tv_sec * 1000000000LL + (long long)ts.tv_nsec;
}

static void ts_iso8601(char *buf, size_t sz) {
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    struct tm tm;
    localtime_r(&ts.tv_sec, &tm);
    int ms = ts.tv_nsec / 1000000;
    snprintf(buf, sz, "%04d-%02d-%02dT%02d:%02d:%02d.%03d",
             tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday,
             tm.tm_hour, tm.tm_min, tm.tm_sec, ms);
}

static void rtrim(char *s) {
    size_t n = strlen(s);
    while (n && (s[n-1] == '\n' || s[n-1] == '\r' || isspace((unsigned char)s[n-1]))) {
        s[--n] = '\0';
    }
}

static void ltrim(char *s) {
    size_t i = 0, n = strlen(s);
    while (i < n && isspace((unsigned char)s[i])) i++;
    if (i) memmove(s, s + i, n - i + 1);
}

static void draw_progress(size_t done, size_t total, size_t ok, size_t fail) {
    const int barw = 40;
    int pct = total ? (int)((done * 100) / total) : 100;
    int filled = (int)((done * barw) / (total ? total : 1));
    char bar[barw + 1];
    for (int i = 0; i < barw; i++) bar[i] = (i < filled) ? '#' : '-';
    bar[barw] = '\0';
    fprintf(stderr, "\r[%s] %3d%% | %zu/%zu | ok:%zu fail:%zu", bar, pct, done, total, ok, fail);
    fflush(stderr);
}

// Non-blocking TCP connect to ip:port, timeout_ms; returns fd or -1, sets *latency_ns
static int tcp_connect_nb(const char *ip, int port, int timeout_ms, long long *latency_ns, int verbose) {
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) return -1;
    int flags = fcntl(fd, F_GETFL, 0);
    if (flags == -1 || fcntl(fd, F_SETFL, flags | O_NONBLOCK) == -1) {
        close(fd); return -1;
    }
    struct sockaddr_in addr; memset(&addr, 0, sizeof addr);
    addr.sin_family = AF_INET; addr.sin_port = htons(port);
    if (inet_pton(AF_INET, ip, &addr.sin_addr) != 1) { close(fd); return -1; }

    long long start = now_ns();
    int rc = connect(fd, (struct sockaddr *)&addr, sizeof(addr));
    if (rc == 0) {
        *latency_ns = now_ns() - start;
        return fd;
    }
    if (rc < 0 && errno != EINPROGRESS) { close(fd); return -1; }

    struct pollfd pfd = { .fd = fd, .events = POLLOUT };
    rc = poll(&pfd, 1, timeout_ms);
    if (rc == 1 && (pfd.revents & POLLOUT)) {
        int so_error = 0; socklen_t len = sizeof(so_error);
        if (getsockopt(fd, SOL_SOCKET, SO_ERROR, &so_error, &len) == 0 && so_error == 0) {
            *latency_ns = now_ns() - start;
            return fd;
        }
        if (verbose) {
            char t[32]; ts_iso8601(t, sizeof t);
            fprintf(stderr, "[%s] CONNECT_SO_ERROR %s:%d -> %s\n", t, ip, port, strerror(so_error));
        }
    }
    close(fd);
    return -1;
}

// Send all with poll-based write timeout
static int send_all_timeout(int fd, const void *buf, size_t len, int timeout_ms) {
    const unsigned char *p = (const unsigned char *)buf;
    size_t sent = 0;
    while (sent < len) {
        struct pollfd pfd = { .fd = fd, .events = POLLOUT };
        int rc = poll(&pfd, 1, timeout_ms);
        if (rc != 1 || !(pfd.revents & POLLOUT)) return -1;
        ssize_t n = send(fd, p + sent, len - sent, 0);
        if (n <= 0) return -1;
        sent += (size_t)n;
    }
    return 0;
}

// Recv some with poll-based read timeout
static ssize_t recv_some_timeout(int fd, void *buf, size_t len, int timeout_ms) {
    struct pollfd pfd = { .fd = fd, .events = POLLIN };
    int rc = poll(&pfd, 1, timeout_ms);
    if (rc != 1 || !(pfd.revents & POLLIN)) return -1;
    return recv(fd, buf, len, 0);
}

// SOCKS5 no-auth handshake -> returns 0 on success
static int socks5_handshake_noauth(int fd, int timeout_ms, int verbose) {
    unsigned char req[3] = {0x05, 0x01, 0x00}; // VER=5, NMETHODS=1, METHOD=0(no auth)
    if (send_all_timeout(fd, req, 3, timeout_ms) < 0) return -1;
    unsigned char rep[2];
    ssize_t n = recv_some_timeout(fd, rep, 2, timeout_ms);
    if (n != 2 || rep[0] != 0x05 || rep[1] != 0x00) {
        if (verbose) {
            char t[32]; ts_iso8601(t, sizeof t);
            fprintf(stderr, "[%s] SOCKS5_METHOD_REJECTED or invalid reply\n", t);
        }
        return -1;
    }
    return 0;
}

// SOCKS5 CONNECT to IPv4 target ip4 (network order) and port
static int socks5_connect_ipv4(int fd, uint32_t ip_be, uint16_t port_be, int timeout_ms, int verbose) {
    unsigned char req[10];
    req[0] = 0x05; // VER
    req[1] = 0x01; // CMD=CONNECT
    req[2] = 0x00; // RSV
    req[3] = 0x01; // ATYP=IPv4
    memcpy(&req[4], &ip_be, 4);
    memcpy(&req[8], &port_be, 2);
    if (send_all_timeout(fd, req, 10, timeout_ms) < 0) return -1;

    unsigned char rep[10];
    ssize_t n = recv_some_timeout(fd, rep, 10, timeout_ms);
    if (n < 4 || rep[0] != 0x05 || rep[1] != 0x00) { // 0x00 = succeeded
        if (verbose) {
            char t[32]; ts_iso8601(t, sizeof t);
            fprintf(stderr, "[%s] SOCKS5_CONNECT_FAILED (code=0x%02x)\n", t, (n >= 2 ? rep[1] : 0xff));
        }
        return -1;
    }
    return 0;
}

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s socks5.txt [-t_connect ms] [-t_io ms] [-v]\n", argv[0]);
        return 1;
    }
    const char *path = argv[1];
    int t_connect = 10000;  // ms
    int t_io = 10000;      // ms
    int verbose = 1;

    for (int i = 2; i < argc; i++) {
        if (strcmp(argv[i], "-t_connect") == 0 && i + 1 < argc) {
            t_connect = atoi(argv[++i]); if (t_connect <= 0) t_connect = 50;
        } else if (strcmp(argv[i], "-t_io") == 0 && i + 1 < argc) {
            t_io = atoi(argv[++i]); if (t_io <= 0) t_io = 500;
        } else if (strcmp(argv[i], "-v") == 0) {
            verbose = 1;
        } else {
            fprintf(stderr, "Unknown arg: %s\n", argv[i]);
            return 1;
        }
    }

    // Fixed HTTP target: example.com (93.184.216.34:80)
    uint32_t dst_ip_be = htonl(0x5DE8D822); // 93.184.216.34
    uint16_t dst_port_be = htons(80);
    const char *http_req =
        "GET / HTTP/1.1\r\n"
        "Host: example.com\r\n"
        "Connection: close\r\n"
        "User-Agent: socks5-http-test/1.0\r\n"
        "\r\n";

    // Load proxies
    FILE *f = fopen(path, "r");
    if (!f) { perror("open socks5.txt"); return 1; }
    size_t cap = 1024, count = 0;
    ProxyTest *list = (ProxyTest *)malloc(cap * sizeof(ProxyTest));
    if (!list) { fclose(f); fprintf(stderr, "alloc failed\n"); return 1; }

    char line[MAX_LINE];
    while (fgets(line, sizeof line, f)) {
        rtrim(line); ltrim(line);
        if (!line[0] || line[0] == '#') continue;
        char *sep = strchr(line, ':'); if (!sep) continue;
        *sep = '\0';
        const char *ip = line; const char *port_str = sep + 1;
        char *endp = NULL; long port_l = strtol(port_str, &endp, 10);
        if (endp == port_str || port_l < 1 || port_l > 65535) continue;

        if (count == cap) {
            cap *= 2;
            ProxyTest *tmp = (ProxyTest *)realloc(list, cap * sizeof(ProxyTest));
            if (!tmp) { fprintf(stderr, "realloc failed\n"); free(list); fclose(f); return 1; }
            list = tmp;
        }
        strncpy(list[count].host, ip, sizeof(list[count].host)-1);
        list[count].host[sizeof(list[count].host)-1] = '\0';
        list[count].port = (int)port_l;
        list[count].connect_ns = -1;
        list[count].ok = 0;
        list[count].bytes_read = 0;
        count++;
    }
    fclose(f);

    size_t ok_total = 0, fail_total = 0;
    draw_progress(0, count, ok_total, fail_total);

    for (size_t i = 0; i < count; i++) {
        char tbuf[32]; ts_iso8601(tbuf, sizeof tbuf);
        if (verbose) fprintf(stderr, "\n[%s] TEST %s:%d\n", tbuf, list[i].host, list[i].port);

        long long conn_ns = -1;
        int fd = tcp_connect_nb(list[i].host, list[i].port, t_connect, &conn_ns, verbose);
        list[i].connect_ns = conn_ns;

        if (fd < 0) {
            fail_total++;
            draw_progress(i + 1, count, ok_total, fail_total);
            continue;
        }

        int rc = socks5_handshake_noauth(fd, t_io, verbose);
        if (rc == 0) rc = socks5_connect_ipv4(fd, dst_ip_be, dst_port_be, t_io, verbose);
        if (rc == 0) {
            // Send HTTP GET
            if (send_all_timeout(fd, http_req, strlen(http_req), t_io) == 0) {
                unsigned char buf[1024];
                ssize_t n = recv_some_timeout(fd, buf, sizeof buf, t_io);
                if (n > 0) {
                    list[i].ok = 1;
                    list[i].bytes_read = (int)n;
                    ok_total++;
                    if (verbose) {
                        char t2[32]; ts_iso8601(t2, sizeof t2);
                        fprintf(stderr, "[%s] HTTP_RECV %d bytes via SOCKS\n", t2, (int)n);
                    }
                } else {
                    fail_total++;
                    if (verbose) {
                        char t2[32]; ts_iso8601(t2, sizeof t2);
                        fprintf(stderr, "[%s] HTTP_RECV_TIMEOUT/ERR\n", t2);
                    }
                }
            } else {
                fail_total++;
                if (verbose) {
                    char t2[32]; ts_iso8601(t2, sizeof t2);
                    fprintf(stderr, "[%s] HTTP_SEND_TIMEOUT/ERR\n", t2);
                }
            }
        } else {
            fail_total++;
        }

        close(fd);
        draw_progress(i + 1, count, ok_total, fail_total);
    }
    fprintf(stderr, "\n");

    // Print report
    for (size_t i = 0; i < count; i++) {
        if (list[i].ok) {
            printf("%s:%d CONNECT=%lld ns HTTP=%d bytes OK\n",
                   list[i].host, list[i].port,
                   list[i].connect_ns, list[i].bytes_read);
        } else {
            printf("%s:%d CONNECT=%lld ns FAIL\n",
                   list[i].host, list[i].port,
                   list[i].connect_ns);
        }
    }

    free(list);
    return 0;
}

