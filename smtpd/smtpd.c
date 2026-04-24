/*
 * minismtpd.c — minimal SMTP server for dial-up/NAT, stores messages to spool.
 *
 * Features:
 *  - HELO/EHLO (minimal), MAIL FROM, RCPT TO, DATA, RSET, NOOP, QUIT
 *  - Single-process listener, fork per connection with timeouts
 *  - Message size cap, line length cap, recipients cap
 *  - Atomic file write to spool/incoming with envelope metadata
 *
 * Security notes:
 *  - No TLS or AUTH; intended for LAN or controlled exposure
 *  - Validate and firewall as needed
 */

#define _POSIX_C_SOURCE 200809L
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
#include <sys/resource.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

typedef enum {
    SMTP_STATE_INIT = 0,
    SMTP_STATE_GREETED,
    SMTP_STATE_MAIL,
    SMTP_STATE_RCPT,
    SMTP_STATE_DATA_HDRS,
    SMTP_STATE_DATA_BODY,
    SMTP_STATE_DONE
} smtp_state_t;

typedef enum {
    SMTP_REPLY_OK_220 = 220,
    SMTP_REPLY_OK_250 = 250,
    SMTP_REPLY_INTERMEDIATE_354 = 354,
    SMTP_REPLY_TEMP_FAIL_421 = 421,
    SMTP_REPLY_TEMP_FAIL_450 = 450,
    SMTP_REPLY_PERM_FAIL_500 = 500,
    SMTP_REPLY_PERM_FAIL_501 = 501,
    SMTP_REPLY_PERM_FAIL_503 = 503,
    SMTP_REPLY_PERM_FAIL_550 = 550
} smtp_reply_t;

typedef struct {
    int fd;
    char peer_ip[64];
    unsigned int peer_port;
    smtp_state_t state;
    char helo_name[256];
    char mail_from[512];
    char rcpt_to[64][512];
    size_t rcpt_count;
    size_t bytes_written;
    char spool_path[1024];
    char msg_path_tmp[1024];
    char msg_path_final[1024];
    int msg_fd;
    bool data_mode;
    bool last_was_cr;
} session_t;

typedef struct {
    char listen_host[128];
    unsigned short listen_port;
    char spool_base[1024];
    int max_children;
    int accept_timeout_sec;
    int io_timeout_sec;
    size_t max_message_bytes;
    size_t max_line_bytes;
    size_t max_recipients;
} config_t;

/* ---------------- Constants ---------------- */

static const char *SERVER_NAME = "minismtpd";
static const char *SERVER_DOMAIN = "cia.gov";

enum {
    DEFAULT_LISTEN_PORT = 25
};

static const config_t DEFAULT_CFG = {
    .listen_host = "0.0.0.0",
    .listen_port = DEFAULT_LISTEN_PORT,
    .spool_base = "minismtpd",
    .max_children = 32,
    .accept_timeout_sec = 5,
    .io_timeout_sec = 300,
    .max_message_bytes = 10 * 1024 * 1024, /* 10 MiB */
    .max_line_bytes = 2000,                /* RFC says 1000 including CRLF; we allow some headroom */
    .max_recipients = 64
};

/* ---------------- Utilities ---------------- */

static void die(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    fputc('\n', stderr);
    exit(EXIT_FAILURE);
}

static void log_err(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    fprintf(stderr, "[ERR] ");
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    fputc('\n', stderr);
}

static void log_info(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    fprintf(stdout, "[INF] ");
    vfprintf(stdout, fmt, ap);
    va_end(ap);
    fputc('\n', stdout);
}

static int set_nonblock(int fd) {
    int flags = fcntl(fd, F_GETFL, 0);
    if (flags < 0) return -1;
    if (fcntl(fd, F_SETFL, flags | O_NONBLOCK) < 0) return -1;
    return 0;
}

static int safe_snprintf(char *buf, size_t sz, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(buf, sz, fmt, ap);
    va_end(ap);
    if (n < 0 || (size_t)n >= sz) return -1;
    return n;
}

/* Trim leading/trailing spaces */
static void trim(char *s) {
    char *p = s;
    while (*p == ' ' || *p == '\t') p++;
    if (p != s) memmove(s, p, strlen(p) + 1);
    size_t len = strlen(s);
    while (len > 0 && (s[len - 1] == ' ' || s[len - 1] == '\t')) {
        s[--len] = '\0';
    }
}

/* Extract reverse path in MAIL FROM:<...> and forward-path in RCPT TO:<...> */
static bool parse_path_arg(const char *cmd, const char *line, char *out, size_t outsz) {
    size_t cmdlen = strlen(cmd);
    if (strncasecmp(line, cmd, cmdlen) != 0) return false;
    const char *p = line + cmdlen;
    while (*p == ' ' || *p == '\t') p++;
    if (*p != ':') return false;
    p++;
    while (*p == ' ' || *p == '\t') p++;
    if (*p != '<') return false;
    p++;
    const char *start = p;
    const char *end = strchr(p, '>');
    if (!end) return false;
    size_t len = (size_t)(end - start);
    if (len >= outsz) return false;
    memcpy(out, start, len);
    out[len] = '\0';
    trim(out);
    return true;
}

/* ---------------- SMTP session ---------------- */

static void send_reply(session_t *s, smtp_reply_t code, const char *fmt, ...) {
    char line[1024];
    va_list ap;
    va_start(ap, fmt);
    int nmsg = vsnprintf(line, sizeof(line), fmt, ap);
    va_end(ap);
    if (nmsg < 0) nmsg = 0;
    char buf[1200];
    int n = snprintf(buf, sizeof(buf), "%d %s\r\n", code, line);
    if (n < 0) return;
    (void)write(s->fd, buf, (size_t)n);
}

static void session_init(session_t *s, int fd, const char *peer_ip, unsigned int peer_port, const config_t *cfg) {
    memset(s, 0, sizeof(*s));
    s->fd = fd;
    strncpy(s->peer_ip, peer_ip, sizeof(s->peer_ip) - 1);
    s->peer_port = peer_port;
    s->state = SMTP_STATE_INIT;
    strncpy(s->spool_path, cfg->spool_base, sizeof(s->spool_path) - 1);
    s->msg_fd = -1;
}

static int ensure_spool_dirs(const char *base) {
    char path[1024];
    if (mkdir(base, 0755) < 0 && errno != EEXIST) return -1;
    if (safe_snprintf(path, sizeof(path), "%s/incoming", base) < 0) return -1;
    if (mkdir(path, 0755) < 0 && errno != EEXIST) return -1;
    return 0;
}

static int open_message_file(session_t *s) {
    char incoming_dir[1024];
    if (safe_snprintf(incoming_dir, sizeof(incoming_dir), "%s/incoming", s->spool_path) < 0) return -1;

    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    char base[256];
    if (safe_snprintf(base, sizeof(base), "%ld.%09ld.%d", (long)ts.tv_sec, (long)ts.tv_nsec, (int)getpid()) < 0) return -1;

    if (safe_snprintf(s->msg_path_tmp, sizeof(s->msg_path_tmp), "%s/.%s.tmp", incoming_dir, base) < 0) return -1;
    if (safe_snprintf(s->msg_path_final, sizeof(s->msg_path_final), "%s/%s.msg", incoming_dir, base) < 0) return -1;

    int fd = open(s->msg_path_tmp, O_CREAT | O_EXCL | O_WRONLY, 0640);
    if (fd < 0) return -1;
    s->msg_fd = fd;
    return 0;
}

static int writef(int fd, const char *fmt, ...) {
    char buf[2048];
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    if (n < 0) return -1;
    ssize_t w = write(fd, buf, (size_t)n);
    if (w != n) return -1;
    return 0;
}

static int finalize_message(session_t *s) {
    if (s->msg_fd >= 0) {
        close(s->msg_fd);
        s->msg_fd = -1;
    }
    if (rename(s->msg_path_tmp, s->msg_path_final) < 0) {
        unlink(s->msg_path_tmp);
        return -1;
    }
    return 0;
}

static void discard_message(session_t *s) {
    if (s->msg_fd >= 0) {
        close(s->msg_fd);
        s->msg_fd = -1;
    }
    if (s->msg_path_tmp[0]) unlink(s->msg_path_tmp);
}

/* Normalize CRLF: read into buffer, ensure lines end with '\n', cap line length */
static ssize_t read_line_with_timeout(int fd, char *buf, size_t maxlen, int timeout_sec) {
    size_t pos = 0;
    struct timeval tv = { .tv_sec = timeout_sec, .tv_usec = 0 };
    fd_set rfds;
    for (;;) {
        FD_ZERO(&rfds);
        FD_SET(fd, &rfds);
        int r = select(fd + 1, &rfds, NULL, NULL, &tv);
        if (r < 0) {
            if (errno == EINTR) continue;
            return -1;
        } else if (r == 0) {
            errno = ETIMEDOUT;
            return -1;
        }
        char c;
        ssize_t n = read(fd, &c, 1);
        if (n == 0) {
            if (pos == 0) return 0; /* EOF */
            break;
        } else if (n < 0) {
            if (errno == EINTR) continue;
            return -1;
        }
        if (pos + 1 >= maxlen) {
            errno = EMSGSIZE;
            return -1;
        }
        buf[pos++] = c;
        if (c == '\n') break; /* handle CRLF or LF */
    }
    buf[pos] = '\0';
    return (ssize_t)pos;
}

static void smtp_session_run(session_t *s, const config_t *cfg) {
    send_reply(s, SMTP_REPLY_OK_220, "%s.%s ESMTP ready", SERVER_NAME, SERVER_DOMAIN);
    s->state = SMTP_STATE_GREETED;

    char line[4096];

    for (;;) {
        ssize_t n = read_line_with_timeout(s->fd, line, sizeof(line), cfg->io_timeout_sec);
        if (n <= 0) {
            send_reply(s, SMTP_REPLY_TEMP_FAIL_421, "Connection closed");
            break;
        }
        /* Normalize: strip CRLF, keep ASCII only */
        size_t len = strlen(line);
        while (len > 0 && (line[len - 1] == '\r' || line[len - 1] == '\n')) line[--len] = '\0';
        if (len == 0) {
            send_reply(s, SMTP_REPLY_PERM_FAIL_500, "Empty line");
            continue;
        }
        if (len > cfg->max_line_bytes) {
            send_reply(s, SMTP_REPLY_PERM_FAIL_550, "Line too long");
            continue;
        }

        /* DATA mode: collect message until solitary '.' line */
        if (s->data_mode) {
            if (line[0] == '.' && line[1] == '\0') {
                /* End of data */
                send_reply(s, SMTP_REPLY_OK_250, "Message accepted for delivery");
                if (finalize_message(s) < 0) {
                    log_err("Failed to finalize message: %s", strerror(errno));
                }
                s->data_mode = false;
                s->state = SMTP_STATE_DONE;
                s->bytes_written = 0;
                continue;
            }
            /* Dot-stuffing: if line starts with '.', drop first dot */
            const char *payload = line;
            if (line[0] == '.') payload = line + 1;

            size_t to_write = strlen(payload);
            if (s->bytes_written + to_write + 2 > cfg->max_message_bytes) {
                send_reply(s, SMTP_REPLY_PERM_FAIL_550, "Message size exceeds limit");
                discard_message(s);
                s->data_mode = false;
                s->state = SMTP_STATE_DONE;
                continue;
            }
            if (writef(s->msg_fd, "%s\r\n", payload) < 0) {
                send_reply(s, SMTP_REPLY_TEMP_FAIL_450, "Temporary write failure");
                discard_message(s);
                s->data_mode = false;
                s->state = SMTP_STATE_DONE;
                continue;
            }
            s->bytes_written += to_write + 2;
            continue;
        }

        /* Command parsing */
        if (strncasecmp(line, "HELO", 4) == 0 || strncasecmp(line, "EHLO", 4) == 0) {
            char name[256] = {0};
            const char *p = line + 4;
            while (*p == ' ' || *p == '\t') p++;
            strncpy(name, p, sizeof(name) - 1);
            trim(name);
            strncpy(s->helo_name, name, sizeof(s->helo_name) - 1);
            send_reply(s, SMTP_REPLY_OK_250, "%s.%s greets %s", SERVER_NAME, SERVER_DOMAIN,
                       s->helo_name[0] ? s->helo_name : "client");
            s->state = SMTP_STATE_MAIL;
            continue;
        }

        if (strncasecmp(line, "MAIL FROM", 9) == 0) {
            if (s->state < SMTP_STATE_MAIL) {
                send_reply(s, SMTP_REPLY_PERM_FAIL_503, "Send HELO/EHLO first");
                continue;
            }
            char path[512];
            if (!parse_path_arg("MAIL FROM", line, path, sizeof(path))) {
                send_reply(s, SMTP_REPLY_PERM_FAIL_501, "Syntax: MAIL FROM:<address>");
                continue;
            }
            strncpy(s->mail_from, path, sizeof(s->mail_from) - 1);
            s->rcpt_count = 0;
            send_reply(s, SMTP_REPLY_OK_250, "Sender <%s> OK", s->mail_from);
            s->state = SMTP_STATE_RCPT;
            continue;
        }

        if (strncasecmp(line, "RCPT TO", 7) == 0) {
            if (s->state < SMTP_STATE_RCPT) {
                send_reply(s, SMTP_REPLY_PERM_FAIL_503, "Send MAIL FROM first");
                continue;
            }
            if (s->rcpt_count >= cfg->max_recipients) {
                send_reply(s, SMTP_REPLY_PERM_FAIL_550, "Too many recipients");
                continue;
            }
            char path[512];
            if (!parse_path_arg("RCPT TO", line, path, sizeof(path))) {
                send_reply(s, SMTP_REPLY_PERM_FAIL_501, "Syntax: RCPT TO:<address>");
                continue;
            }
            strncpy(s->rcpt_to[s->rcpt_count], path, sizeof(s->rcpt_to[0]) - 1);
            s->rcpt_count++;
            send_reply(s, SMTP_REPLY_OK_250, "Recipient <%s> OK", path);
            continue;
        }

        if (strncasecmp(line, "DATA", 4) == 0) {
            if (s->state < SMTP_STATE_RCPT || s->rcpt_count == 0) {
                send_reply(s, SMTP_REPLY_PERM_FAIL_503, "Need MAIL FROM and RCPT TO before DATA");
                continue;
            }
            if (open_message_file(s) < 0) {
                send_reply(s, SMTP_REPLY_TEMP_FAIL_450, "Unable to open spool");
                continue;
            }
            /* Write metadata headers (not part of RFC2822, but internal trace) */
            writef(s->msg_fd, "X-Envelope-From: <%s>\r\n", s->mail_from);
            for (size_t i = 0; i < s->rcpt_count; i++) {
                writef(s->msg_fd, "X-Envelope-To: <%s>\r\n", s->rcpt_to[i]);
            }
            writef(s->msg_fd, "X-Received-By: %s.%s\r\n", SERVER_NAME, SERVER_DOMAIN);
            writef(s->msg_fd, "X-Remote-IP: %s:%u\r\n", s->peer_ip, s->peer_port);
            writef(s->msg_fd, "\r\n"); /* Separate headers from body */

            send_reply(s, SMTP_REPLY_INTERMEDIATE_354, "End data with <CR><LF>.<CR><LF>");
            s->data_mode = true;
            s->state = SMTP_STATE_DATA_BODY;
            s->bytes_written = 0;
            continue;
        }

        if (strncasecmp(line, "RSET", 4) == 0) {
            discard_message(s);
            s->data_mode = false;
            s->state = SMTP_STATE_MAIL;
            s->mail_from[0] = '\0';
            s->rcpt_count = 0;
            send_reply(s, SMTP_REPLY_OK_250, "Reset state");
            continue;
        }

        if (strncasecmp(line, "NOOP", 4) == 0) {
            send_reply(s, SMTP_REPLY_OK_250, "OK");
            continue;
        }

        if (strncasecmp(line, "QUIT", 4) == 0) {
            send_reply(s, SMTP_REPLY_OK_250, "Bye");
            break;
        }

        send_reply(s, SMTP_REPLY_PERM_FAIL_500, "Command unrecognized");
    }

    discard_message(s);
}

/* ---------------- Listener and forking ---------------- */

static volatile sig_atomic_t g_terminate = 0;

static void sig_handler(int sig) {
    if (sig == SIGINT || sig == SIGTERM) g_terminate = 1;
    if (sig == SIGCHLD) {
        /* Reap zombies */
        for (;;) {
            int status;
            pid_t pid = waitpid(-1, &status, WNOHANG);
            if (pid <= 0) break;
        }
    }
}

static int create_listener(const char *host, unsigned short port) {
    int fd = -1;
    int opt = 1;
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    if (inet_pton(AF_INET, host, &addr.sin_addr) != 1) {
        die("Invalid listen host: %s", host);
    }

    fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) die("socket: %s", strerror(errno));
    if (setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0)
        die("setsockopt SO_REUSEADDR: %s", strerror(errno));
    if (bind(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0)
        die("bind: %s", strerror(errno));
    if (listen(fd, 64) < 0)
        die("listen: %s", strerror(errno));
    return fd;
}

static void parse_args(int argc, char **argv, config_t *cfg) {
    *cfg = DEFAULT_CFG;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--listen") == 0 && i + 1 < argc) {
            char *val = argv[++i];
            char *colon = strchr(val, ':');
            if (!colon) die("--listen expects host:port");
            *colon = '\0';
            strncpy(cfg->listen_host, val, sizeof(cfg->listen_host) - 1);
            cfg->listen_port = (unsigned short)strtoul(colon + 1, NULL, 10);
        } else if (strcmp(argv[i], "--spool") == 0 && i + 1 < argc) {
            strncpy(cfg->spool_base, argv[++i], sizeof(cfg->spool_base) - 1);
        } else if (strcmp(argv[i], "--max-children") == 0 && i + 1 < argc) {
            cfg->max_children = atoi(argv[++i]);
            if (cfg->max_children <= 0) cfg->max_children = DEFAULT_CFG.max_children;
        } else if (strcmp(argv[i], "--msg-cap") == 0 && i + 1 < argc) {
            cfg->max_message_bytes = (size_t)strtoull(argv[++i], NULL, 10);
        } else if (strcmp(argv[i], "--line-cap") == 0 && i + 1 < argc) {
            cfg->max_line_bytes = (size_t)strtoull(argv[++i], NULL, 10);
        } else if (strcmp(argv[i], "--io-timeout") == 0 && i + 1 < argc) {
            cfg->io_timeout_sec = atoi(argv[++i]);
        } else {
            die("Unknown arg: %s", argv[i]);
        }
    }
}

int main(int argc, char **argv) {
    config_t cfg;
    parse_args(argc, argv, &cfg);

    if (ensure_spool_dirs(cfg.spool_base) < 0) {
        die("Failed to ensure spool directories under %s: %s", cfg.spool_base, strerror(errno));
    }

    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = sig_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART;
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);
    sigaction(SIGCHLD, &sa, NULL);

    int lfd = create_listener(cfg.listen_host, cfg.listen_port);
    log_info("Listening on %s:%u; spool=%s; max_children=%d",
             cfg.listen_host, cfg.listen_port, cfg.spool_base, cfg.max_children);

    int active_children = 0;

    while (!g_terminate) {
        struct sockaddr_in peer;
        socklen_t plen = sizeof(peer);
        struct timeval tv = { .tv_sec = cfg.accept_timeout_sec, .tv_usec = 0 };
        fd_set rfds;
        FD_ZERO(&rfds);
        FD_SET(lfd, &rfds);
        int r = select(lfd + 1, &rfds, NULL, NULL, &tv);
        if (r < 0) {
            if (errno == EINTR) continue;
            log_err("select: %s", strerror(errno));
            break;
        } else if (r == 0) {
            continue; /* accept timeout tick */
        }

        int cfd = accept(lfd, (struct sockaddr *)&peer, &plen);
        if (cfd < 0) {
            if (errno == EINTR) continue;
            log_err("accept: %s", strerror(errno));
            continue;
        }

        char ip[64];
        inet_ntop(AF_INET, &peer.sin_addr, ip, sizeof(ip));
        unsigned int port = ntohs(peer.sin_port);

        if (active_children >= cfg.max_children) {
            /* Back-pressure: refuse politely */
            const char *msg = "421 Too many connections, try later\r\n";
            (void)write(cfd, msg, strlen(msg));
            close(cfd);
            continue;
        }

        pid_t pid = fork();
        if (pid < 0) {
            log_err("fork: %s", strerror(errno));
            close(cfd);
            continue;
        }
        if (pid == 0) {
            /* Child */
            close(lfd);
            session_t s;
            session_init(&s, cfd, ip, port, &cfg);
            smtp_session_run(&s, &cfg);
            close(cfd);
            _exit(0);
        } else {
            /* Parent */
            active_children++;
            /* Reap immediately to track child count */
            int status;
            pid_t wp = waitpid(pid, &status, WNOHANG);
            if (wp == pid) {
                active_children--;
            }
            close(cfd);
            log_info("Accepted connection from %s:%u (pid=%d)", ip, port, (int)pid);
        }
    }

    close(lfd);
    log_info("Shutting down");
    return 0;
}

