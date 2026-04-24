/*
 * main.c
 *
 * Static EPOLL-based SOCKS5 probe tool (single-file, robust)
 *
 * - Static config at the top (no CLI)
 * - Removes proxy-related environment variables on start
 * - Edge-triggered epoll, non-blocking sockets
 * - Timer heap for timeouts
 * - Per-IP concurrency cap
 * - EWMA smoothing
 * - Two-line progress display (time and overall)
 * - Top-N (16) min-heap selection
 * - Robust shutdown: no double-close, no epoll-after-close, drained events
 *
 * Edit PROXY_LIST_PATH / TEST_TARGET / TEST_PORT first.
 */

#define _POSIX_C_SOURCE 200809L
#define _GNU_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stddef.h>
#include <stdarg.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <time.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/epoll.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <inttypes.h>
#include <signal.h>
#include <limits.h>
#include <stdatomic.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <stdbool.h>

/* ========================= STATIC CONFIGURATION ========================= */

static const char *PROXY_LIST_PATH = "/etc/socks5.txt"; /* <-- change */
static const char *TEST_TARGET = "93.184.216.34";       /* <-- change */
static const uint16_t TEST_PORT = 80;                   /* <-- change */

static const int MAX_TASKS = 200000;
static const int CONCURRENCY = 1000;
static const int PER_IP_LIMIT = 4;

static const int CONNECT_TIMEOUT_MS = 200;
static const int SOCKS5_TIMEOUT_MS = 200;
static const int SHORT_TEST_TIMEOUT_MS = 400;
static const int GLOBAL_TASK_TIMEOUT_MS = 800;

static const uint64_t MAX_RUN_MS = 10ULL * 60ULL * 1000ULL; /* 10 minutes */

static const float EWMA_ALPHA = 0.25f;

static const int EPOLL_MAX_EVENTS = 4096;
#define MAX_BUF 8192
static const int TOPN = 16;
static const int PROGRESS_BAR_WIDTH = 40;
static const int PROGRESS_UPDATE_MS = 100;

/* ======================================================================== */

/* ------------------------- Utilities ----------------------------------- */

static inline uint64_t now_ns(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC_RAW, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ull + (uint64_t)ts.tv_nsec;
}
static inline uint64_t now_ms(void) { return now_ns() / 1000000ull; }

static void fatal(const char *fmt, ...) {
    va_list ap; va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    exit(1);
}
static void warnf(const char *fmt, ...) {
    va_list ap; va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
}

/* scrub proxy-related env vars */
static void scrub_proxy_environment(void) {
    const char *vars[] = {
        "SOCKS5_PROXY","SOCKS5_PROXY_HOST","SOCKS5_PROXY_PORT",
        "HTTP_PROXY","HTTPS_PROXY","FTP_PROXY","ALL_PROXY","NO_PROXY",
        "http_proxy","https_proxy","ftp_proxy","all_proxy","no_proxy",
        NULL
    };
    for (int i = 0; vars[i]; ++i) {
        char *v = getenv(vars[i]);
        if (v) {
            fprintf(stderr, "[WARN] removing environment variable %s (was: '%s')\n", vars[i], v);
            unsetenv(vars[i]);
        }
    }
}

/* safe snprintf wrapper */
static void safe_strncpy(char *dst, const char *src, size_t dstsz) {
    if (dstsz == 0) return;
    strncpy(dst, src ? src : "", dstsz-1);
    dst[dstsz-1] = '\0';
}

/* ---------------------- Timer min-heap -------------------------------- */

typedef struct { uint64_t when_ms; int tid; } timer_node_t;
typedef struct {
    timer_node_t *a;
    int n;
    int cap;
} timer_heap_t;

static timer_heap_t *timer_heap_new(int cap) {
    if (cap < 16) cap = 16;
    timer_heap_t *h = calloc(1, sizeof(timer_heap_t));
    if (!h) return NULL;
    h->a = calloc((size_t)cap, sizeof(timer_node_t));
    if (!h->a) { free(h); return NULL; }
    h->n = 0; h->cap = cap; return h;
}
static void timer_heap_free(timer_heap_t *h) { if(!h) return; free(h->a); free(h); }
static void timer_heap_swap(timer_node_t *x, timer_node_t *y) { timer_node_t t = *x; *x = *y; *y = t; }
static void timer_heap_push(timer_heap_t *h, uint64_t when_ms, int tid) {
    if (h->n + 1 > h->cap) {
        int nc = h->cap * 2;
        timer_node_t *na = realloc(h->a, (size_t)nc * sizeof(timer_node_t));
        if (!na) return;
        h->a = na; h->cap = nc;
    }
    int i = h->n++;
    h->a[i].when_ms = when_ms; h->a[i].tid = tid;
    while (i > 0) {
        int p = (i - 1) >> 1;
        if (h->a[p].when_ms <= h->a[i].when_ms) break;
        timer_heap_swap(&h->a[p], &h->a[i]);
        i = p;
    }
}
static int timer_heap_peek(timer_heap_t *h, uint64_t *out_when) {
    if (!h || h->n == 0) return 0;
    if (out_when) *out_when = h->a[0].when_ms;
    return 1;
}
static int timer_heap_pop(timer_heap_t *h, timer_node_t *out) {
    if (!h || h->n == 0) return 0;
    if (out) *out = h->a[0];
    h->a[0] = h->a[--h->n];
    int i = 0;
    while (1) {
        int l = i*2 + 1, r = l + 1, s = i;
        if (l < h->n && h->a[l].when_ms < h->a[s].when_ms) s = l;
        if (r < h->n && h->a[r].when_ms < h->a[s].when_ms) s = r;
        if (s == i) break;
        timer_heap_swap(&h->a[i], &h->a[s]);
        i = s;
    }
    return 1;
}

/* ---------------------- Simple ipmap (open-addressing) ---------------- */

typedef struct {
    uint32_t *keys;
    int *vals;
    size_t cap;
    size_t size;
} ipmap_t;

static ipmap_t *ipmap_new(size_t cap) {
    ipmap_t *m = calloc(1, sizeof(ipmap_t));
    if (!m) return NULL;
    size_t c = 1; while (c < cap) c <<= 1;
    m->cap = c;
    m->keys = calloc(c, sizeof(uint32_t));
    m->vals = calloc(c, sizeof(int));
    m->size = 0;
    return m;
}
static void ipmap_free(ipmap_t *m) { if(!m) return; free(m->keys); free(m->vals); free(m); }
static inline size_t ipmap_hash(uint32_t k) { return (size_t)(k * 2654435761u); }
static int ipmap_get_or_insert(ipmap_t *m, uint32_t ip) {
    if (!m || ip == 0) return -1;
    size_t idx = ipmap_hash(ip) & (m->cap - 1);
    while (1) {
        if (m->keys[idx] == 0) { m->keys[idx] = ip; m->vals[idx] = 0; m->size++; return (int)idx; }
        if (m->keys[idx] == ip) return (int)idx;
        idx = (idx + 1) & (m->cap - 1);
    }
}

/* ---------------------- Task structure -------------------------------- */

typedef enum { S_INIT=0, S_CONNECTING, S_SOCKS_GREETING_SENT, S_SOCKS_WAIT_METHOD, S_SOCKS_REQ_SENT, S_SHORT_WRITE, S_SHORT_READ, S_DONE, S_FAILED } state_t;

typedef struct {
    int id;
    char original[256];
    char host[128];
    uint16_t port;
    struct sockaddr_in addr;
    int resolved;
    state_t state;
    int sockfd;
    uint64_t t_start_ns;
    uint64_t t_connect_ns;
    uint64_t t_firstbyte_ns;
    uint64_t last_activity_ns;
    double connect_ms;
    double firstbyte_ms;
    double short_kbps;
    double ewma_thr;
    double ewma_lat;
    int attempts;
    int succeeded;
    int failed;
    int ipmap_idx;
    int alive; /* flag used to prevent use-after-free */
    uint8_t buf[MAX_BUF];
    size_t buf_len;
    size_t write_off;
} task_t;

/* Globals */
static task_t *tasks = NULL;
static int tasks_cap = 0;
static int tasks_count = 0;

static timer_heap_t *timers = NULL;
static ipmap_t *gipmap = NULL;
static int active_conn = 0;

/* Progress state */
static uint64_t g_start_ms = 0;
static uint64_t g_last_progress_ms = 0;
static int g_total_tasks = 0;
static atomic_int g_finished_tasks = 0;
static atomic_bool g_shutting_down = ATOMIC_VAR_INIT(false);

static int term_width = 80;

/* ---------------------- Utility IO helpers --------------------------- */

static int set_nonblock_fd(int fd) {
    int flags = fcntl(fd, F_GETFL, 0);
    if (flags < 0) return -1;
    return fcntl(fd, F_SETFL, flags | O_NONBLOCK);
}

static ssize_t nb_send_drain(int fd, const uint8_t *buf, size_t len, size_t *off) {
    while (*off < len) {
        ssize_t w = send(fd, buf + *off, len - *off, 0);
        if (w > 0) { *off += (size_t)w; continue; }
        if (w == -1 && (errno == EAGAIN || errno == EWOULDBLOCK)) return -2;
        if (w == -1 && errno == EINTR) continue;
        return -1;
    }
    return (ssize_t)(*off);
}

static ssize_t nb_recv_drain(int fd, uint8_t *buf, size_t maxlen) {
    ssize_t total = 0;
    while (1) {
        ssize_t r = recv(fd, buf + total, maxlen - total, 0);
        if (r > 0) { total += r; if ((size_t)total == maxlen) break; continue; }
        if (r == 0) return total > 0 ? total : 0;
        if (r == -1) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) return total > 0 ? total : -2;
            if (errno == EINTR) continue;
            return -1;
        }
    }
    return total;
}

static int check_connect_ok(int fd) {
    int err = 0; socklen_t len = sizeof(err);
    if (getsockopt(fd, SOL_SOCKET, SO_ERROR, &err, &len) < 0) return -1;
    if (err != 0) return -1;
    return 0;
}

/* ---------------------- SOCKS5 helpers ------------------------------- */

static inline void prepare_socks5_greeting(task_t *t) {
    t->buf[0] = 0x05; t->buf[1] = 0x01; t->buf[2] = 0x00;
    t->buf_len = 3; t->write_off = 0;
}
static inline int prepare_socks5_connect(task_t *t) {
    struct in_addr ia;
    if (!inet_aton(TEST_TARGET, &ia)) return -1;
    t->buf[0] = 0x05; t->buf[1] = 0x01; t->buf[2] = 0x00; t->buf[3] = 0x01;
    memcpy(&t->buf[4], &ia.s_addr, 4);
    uint16_t p = htons(TEST_PORT);
    memcpy(&t->buf[8], &p, 2);
    t->buf_len = 10; t->write_off = 0;
    return 0;
}
static inline void prepare_short_http(task_t *t) {
    const char *req = "GET / HTTP/1.0\r\nHost: test\r\nConnection: close\r\n\r\n";
    size_t L = strlen(req); if (L > MAX_BUF) L = MAX_BUF;
    memcpy(t->buf, req, L); t->buf_len = L; t->write_off = 0;
}

/* ---------------------- Load proxies (blocking) --------------------- */

static int parse_hostport(const char *line, char *host, uint16_t *port) {
    char tmp[256];
    safe_strncpy(tmp, line, sizeof(tmp));
    char *p = strchr(tmp, ':'); if (!p) return -1;
    *p = '\0'; p++;
    long pn = strtol(p, NULL, 10);
    if (pn <= 0 || pn > 65535) return -1;
    safe_strncpy(host, tmp, 128);
    *port = (uint16_t)pn;
    return 0;
}

static int load_and_resolve(void) {
    FILE *f = fopen(PROXY_LIST_PATH, "r");
    if (!f) return -1;
    tasks_cap = MAX_TASKS;
    tasks = calloc((size_t)tasks_cap, sizeof(task_t));
    if (!tasks) { fclose(f); return -1; }
    char line[512];
    int id = 0;
    while (fgets(line, sizeof(line), f)) {
        char *nl = strchr(line, '\n'); if (nl) *nl = '\0';
        if (line[0] == '\0') continue;
        if (id >= tasks_cap) break;
        task_t *t = &tasks[id];
        memset(t, 0, sizeof(task_t));
        safe_strncpy(t->original, line, sizeof(t->original));
        if (parse_hostport(line, t->host, &t->port) != 0) { warnf("[WARN] bad line skipped: %s\n", line); continue; }
        struct addrinfo hints = {0}, *res = NULL; char pstr[8];
        snprintf(pstr, sizeof(pstr), "%u", t->port);
        hints.ai_family = AF_INET; hints.ai_socktype = SOCK_STREAM;
        if (getaddrinfo(t->host, pstr, &hints, &res) != 0) { warnf("[WARN] resolve failed: %s\n", t->host); continue; }
        struct sockaddr_in *sin = (struct sockaddr_in*)res->ai_addr;
        t->addr = *sin; t->resolved = 1; t->id = id; t->sockfd = -1; t->alive = 1;
        freeaddrinfo(res);
        id++;
    }
    fclose(f);
    tasks_count = id;
    return 0;
}

/* ---------------------- Start connect and register epoll ------------- */

static int start_connect_and_register(int epfd, task_t *t) {
    if (!t->resolved || !t->alive) return -1;
    int s = socket(AF_INET, SOCK_STREAM | SOCK_NONBLOCK, 0);
    if (s < 0) return -1;
    int r = connect(s, (struct sockaddr*)&t->addr, sizeof(t->addr));
    if (r != 0 && errno != EINPROGRESS) { close(s); return -1; }
    t->sockfd = s; t->state = S_CONNECTING; t->t_start_ns = now_ns(); t->last_activity_ns = t->t_start_ns; t->attempts++;
    struct epoll_event ev; ev.data.ptr = t;
    ev.events = EPOLLIN | EPOLLOUT | EPOLLRDHUP | EPOLLERR | EPOLLHUP | EPOLLET;
    if (epoll_ctl(epfd, EPOLL_CTL_ADD, s, &ev) != 0) { close(s); t->sockfd = -1; return -1; }
    timer_heap_push(timers, now_ms() + GLOBAL_TASK_TIMEOUT_MS, t->id);
    return 0;
}

/* ---------------------- Finalize close ------------------------------ */

static void safe_finalize_close(int epfd, task_t *t) {
    if (!t) return;
    if (t->sockfd != -1) {
        /* ignore errors on DEL; still try to close cleanly */
        epoll_ctl(epfd, EPOLL_CTL_DEL, t->sockfd, NULL);
        close(t->sockfd);
        t->sockfd = -1;
    }
    t->alive = 0;
}

/* ---------------------- Event handler -------------------------------- */

static void handle_event(int epfd, task_t *t, uint32_t events) {
    if (!t || !t->alive) return;
    uint64_t nown = now_ns();
    t->last_activity_ns = nown;

    if (events & (EPOLLERR | EPOLLHUP | EPOLLRDHUP)) {
        safe_finalize_close(epfd, t);
        t->failed++; t->state = S_FAILED;
        atomic_fetch_add(&g_finished_tasks, 1);
        if (t->ipmap_idx >= 0 && gipmap) { if (gipmap->vals[t->ipmap_idx] > 0) gipmap->vals[t->ipmap_idx]--; }
        if (active_conn > 0) active_conn--;
        return;
    }

    if (events & EPOLLOUT) {
        if (t->state == S_CONNECTING) {
            if (check_connect_ok(t->sockfd) == 0) {
                t->t_connect_ns = nown;
                t->connect_ms = (double)(t->t_connect_ns - t->t_start_ns) / 1e6;
                prepare_socks5_greeting(t);
                ssize_t s = nb_send_drain(t->sockfd, t->buf, t->buf_len, &t->write_off);
                if (s >= 0) {
                    t->state = S_SOCKS_WAIT_METHOD;
                    timer_heap_push(timers, now_ms() + SOCKS5_TIMEOUT_MS, t->id);
                    /* reduce interest to IN only; still use ET */
                    struct epoll_event ev = { .events = EPOLLIN | EPOLLRDHUP | EPOLLERR | EPOLLHUP | EPOLLET, .data.ptr = t };
                    epoll_ctl(epfd, EPOLL_CTL_MOD, t->sockfd, &ev);
                } else if (s == -2) {
                    t->state = S_SOCKS_GREETING_SENT;
                } else {
                    safe_finalize_close(epfd, t); t->failed++; t->state = S_FAILED;
                    atomic_fetch_add(&g_finished_tasks, 1);
                    if (t->ipmap_idx >= 0 && gipmap) { if (gipmap->vals[t->ipmap_idx] > 0) gipmap->vals[t->ipmap_idx]--; }
                    if (active_conn > 0) active_conn--;
                    return;
                }
            } else {
                safe_finalize_close(epfd, t); t->failed++; t->state = S_FAILED;
                atomic_fetch_add(&g_finished_tasks, 1);
                if (t->ipmap_idx >= 0 && gipmap) { if (gipmap->vals[t->ipmap_idx] > 0) gipmap->vals[t->ipmap_idx]--; }
                if (active_conn > 0) active_conn--;
                return;
            }
        } else if (t->state == S_SOCKS_GREETING_SENT || t->state == S_SOCKS_REQ_SENT || t->state == S_SHORT_WRITE) {
            ssize_t s = nb_send_drain(t->sockfd, t->buf, t->buf_len, &t->write_off);
            if (s >= 0) {
                if (t->state == S_SOCKS_GREETING_SENT) {
                    t->state = S_SOCKS_WAIT_METHOD;
                    timer_heap_push(timers, now_ms() + SOCKS5_TIMEOUT_MS, t->id);
                } else if (t->state == S_SOCKS_REQ_SENT) {
                    t->state = S_SHORT_READ;
                    timer_heap_push(timers, now_ms() + SHORT_TEST_TIMEOUT_MS, t->id);
                } else if (t->state == S_SHORT_WRITE) {
                    t->state = S_SHORT_READ;
                    timer_heap_push(timers, now_ms() + SHORT_TEST_TIMEOUT_MS, t->id);
                }
                /* after writing we prefer to listen for IN events only (mod epoll) */
                struct epoll_event ev = { .events = EPOLLIN | EPOLLRDHUP | EPOLLERR | EPOLLHUP | EPOLLET, .data.ptr = t };
                epoll_ctl(epfd, EPOLL_CTL_MOD, t->sockfd, &ev);
            } else if (s == -2) {
                /* would block - wait for next EPOLLOUT */
            } else {
                safe_finalize_close(epfd, t); t->failed++; t->state = S_FAILED;
                atomic_fetch_add(&g_finished_tasks, 1);
                if (t->ipmap_idx >= 0 && gipmap) { if (gipmap->vals[t->ipmap_idx] > 0) gipmap->vals[t->ipmap_idx]--; }
                if (active_conn > 0) active_conn--;
                return;
            }
        }
    }

    if (events & EPOLLIN) {
        if (t->state == S_SOCKS_WAIT_METHOD) {
            uint8_t tmp[8];
            ssize_t r = nb_recv_drain(t->sockfd, tmp, sizeof(tmp));
            if (r > 0) {
                if (r >= 2 && tmp[0] == 0x05 && tmp[1] == 0x00) {
                    if (prepare_socks5_connect(t) != 0) { safe_finalize_close(epfd,t); t->failed++; t->state = S_FAILED; atomic_fetch_add(&g_finished_tasks, 1); if (active_conn>0) active_conn--; return; }
                    ssize_t s = nb_send_drain(t->sockfd, t->buf, t->buf_len, &t->write_off);
                    if (s >= 0) { t->state = S_SOCKS_REQ_SENT; timer_heap_push(timers, now_ms() + SOCKS5_TIMEOUT_MS, t->id); struct epoll_event ev = { .events = EPOLLIN | EPOLLRDHUP | EPOLLERR | EPOLLHUP | EPOLLET, .data.ptr = t }; epoll_ctl(epfd, EPOLL_CTL_MOD, t->sockfd, &ev); }
                    else if (s == -2) { t->state = S_SOCKS_REQ_SENT; }
                    else { safe_finalize_close(epfd,t); t->failed++; t->state = S_FAILED; atomic_fetch_add(&g_finished_tasks, 1); if (active_conn>0) active_conn--; return; }
                } else { safe_finalize_close(epfd,t); t->failed++; t->state = S_FAILED; atomic_fetch_add(&g_finished_tasks, 1); if (active_conn>0) active_conn--; return; }
            } else if (r == -2) { /* no data */ }
            else { safe_finalize_close(epfd,t); t->failed++; t->state = S_FAILED; atomic_fetch_add(&g_finished_tasks, 1); if (active_conn>0) active_conn--; return; }
        } else if (t->state == S_SOCKS_REQ_SENT) {
            uint8_t tmp[64];
            ssize_t r = nb_recv_drain(t->sockfd, tmp, sizeof(tmp));
            if (r > 0) {
                if (r >= 4 && tmp[0] == 0x05 && tmp[1] == 0x00) {
                    prepare_short_http(t);
                    ssize_t s = nb_send_drain(t->sockfd, t->buf, t->buf_len, &t->write_off);
                    if (s >= 0) { t->state = S_SHORT_READ; timer_heap_push(timers, now_ms() + SHORT_TEST_TIMEOUT_MS, t->id); t->t_firstbyte_ns = 0; struct epoll_event ev = { .events = EPOLLIN | EPOLLRDHUP | EPOLLERR | EPOLLHUP | EPOLLET, .data.ptr = t }; epoll_ctl(epfd, EPOLL_CTL_MOD, t->sockfd, &ev); }
                    else if (s == -2) { t->state = S_SHORT_WRITE; }
                    else { safe_finalize_close(epfd,t); t->failed++; t->state = S_FAILED; atomic_fetch_add(&g_finished_tasks, 1); if (active_conn>0) active_conn--; return; }
                } else { safe_finalize_close(epfd,t); t->failed++; t->state = S_FAILED; atomic_fetch_add(&g_finished_tasks, 1); if (active_conn>0) active_conn--; return; }
            } else if (r == -2) { /* none */ } else { safe_finalize_close(epfd,t); t->failed++; t->state = S_FAILED; atomic_fetch_add(&g_finished_tasks, 1); if (active_conn>0) active_conn--; return; }
        } else if (t->state == S_SHORT_READ) {
            uint8_t tmp[4096];
            ssize_t r = nb_recv_drain(t->sockfd, tmp, sizeof(tmp));
            if (r > 0) {
                uint64_t nown2 = now_ns();
                if (t->t_firstbyte_ns == 0) {
                    t->t_firstbyte_ns = nown2;
                    t->firstbyte_ms = (double)(t->t_firstbyte_ns - t->t_connect_ns) / 1e6;
                }
                double dt_s = (double)(nown2 - (t->t_firstbyte_ns ? t->t_firstbyte_ns : t->t_connect_ns)) / 1e9;
                if (dt_s <= 0) dt_s = 1e-6;
                double kbps = ((double)r) / dt_s / 1024.0;
                t->short_kbps = kbps;
                t->ewma_thr = (t->ewma_thr == 0.0) ? t->short_kbps : (EWMA_ALPHA * t->short_kbps + (1.0 - EWMA_ALPHA) * t->ewma_thr);
                t->ewma_lat = (t->ewma_lat == 0.0) ? t->connect_ms : (EWMA_ALPHA * t->connect_ms + (1.0 - EWMA_ALPHA) * t->ewma_lat);
                safe_finalize_close(epfd,t);
                t->succeeded = 1; t->state = S_DONE;
                if (t->ipmap_idx >= 0 && gipmap) { if (gipmap->vals[t->ipmap_idx] > 0) gipmap->vals[t->ipmap_idx]--; }
                atomic_fetch_add(&g_finished_tasks, 1);
                if (active_conn > 0) active_conn--;
                return;
            } else if (r == -2) { /* no data now */ } else if (r == 0) {
                if (t->t_firstbyte_ns) {
                    safe_finalize_close(epfd,t);
                    t->succeeded = 1; t->state = S_DONE;
                    if (t->ipmap_idx >= 0 && gipmap) { if (gipmap->vals[t->ipmap_idx] > 0) gipmap->vals[t->ipmap_idx]--; }
                    atomic_fetch_add(&g_finished_tasks, 1);
                    if (active_conn > 0) active_conn--;
                    return;
                } else {
                    safe_finalize_close(epfd,t);
                    t->failed++; t->state = S_FAILED;
                    if (t->ipmap_idx >= 0 && gipmap) { if (gipmap->vals[t->ipmap_idx] > 0) gipmap->vals[t->ipmap_idx]--; }
                    atomic_fetch_add(&g_finished_tasks, 1);
                    if (active_conn > 0) active_conn--;
                    return;
                }
            } else {
                safe_finalize_close(epfd,t);
                t->failed++; t->state = S_FAILED;
                if (t->ipmap_idx >= 0 && gipmap) { if (gipmap->vals[t->ipmap_idx] > 0) gipmap->vals[t->ipmap_idx]--; }
                atomic_fetch_add(&g_finished_tasks, 1);
                if (active_conn > 0) active_conn--;
                return;
            }
        }
    }
}

/* ---------------------- Timers processing --------------------------- */

static void process_timers(int epfd) {
    uint64_t nowm = now_ms();
    timer_node_t node;
    while (timer_heap_peek(timers, &node.when_ms) && node.when_ms <= nowm) {
        if (!timer_heap_pop(timers, &node)) break;
        int tid = node.tid;
        if (tid < 0 || tid >= tasks_count) continue;
        task_t *t = &tasks[tid];
        if (!t || !t->alive) continue;
        if (t->state == S_DONE || t->state == S_FAILED) continue;
        uint64_t elapsed = (now_ns() - t->t_start_ns) / 1000000ull;
        if (elapsed >= GLOBAL_TASK_TIMEOUT_MS) {
            safe_finalize_close(epfd,t);
            t->failed++; t->state = S_FAILED;
            if (t->ipmap_idx >= 0 && gipmap) { if (gipmap->vals[t->ipmap_idx] > 0) gipmap->vals[t->ipmap_idx]--; }
            atomic_fetch_add(&g_finished_tasks, 1);
            if (active_conn > 0) active_conn--;
            continue;
        }
        if (t->state == S_CONNECTING && elapsed > CONNECT_TIMEOUT_MS) {
            safe_finalize_close(epfd,t);
            t->failed++; t->state = S_FAILED;
            if (t->ipmap_idx >= 0 && gipmap) { if (gipmap->vals[t->ipmap_idx] > 0) gipmap->vals[t->ipmap_idx]--; }
            atomic_fetch_add(&g_finished_tasks, 1);
            if (active_conn > 0) active_conn--;
            continue;
        }
        if ((t->state == S_SOCKS_WAIT_METHOD || t->state == S_SOCKS_GREETING_SENT || t->state == S_SOCKS_REQ_SENT) &&
            elapsed > (CONNECT_TIMEOUT_MS + SOCKS5_TIMEOUT_MS)) {
            safe_finalize_close(epfd,t);
            t->failed++; t->state = S_FAILED;
            if (t->ipmap_idx >= 0 && gipmap) { if (gipmap->vals[t->ipmap_idx] > 0) gipmap->vals[t->ipmap_idx]--; }
            atomic_fetch_add(&g_finished_tasks, 1);
            if (active_conn > 0) active_conn--;
            continue;
        }
        if ((t->state == S_SHORT_READ || t->state == S_SHORT_WRITE) &&
            elapsed > (CONNECT_TIMEOUT_MS + SOCKS5_TIMEOUT_MS + SHORT_TEST_TIMEOUT_MS)) {
            safe_finalize_close(epfd,t);
            if (t->t_firstbyte_ns) { t->succeeded = 1; t->state = S_DONE; }
            else { t->failed++; t->state = S_FAILED; }
            if (t->ipmap_idx >= 0 && gipmap) { if (gipmap->vals[t->ipmap_idx] > 0) gipmap->vals[t->ipmap_idx]--; }
            atomic_fetch_add(&g_finished_tasks, 1);
            if (active_conn > 0) active_conn--;
            continue;
        }
    }
}

/* ---------------------- TopN min-heap (size TOPN) -------------------- */

typedef struct { int tid; double score; double latency; double thr; } topn_node_t;
typedef struct { topn_node_t a[TOPN+5]; int n; } topn_heap_t;

static void topn_init(topn_heap_t *h) { h->n = 0; }
static void topn_push(topn_heap_t *h, int tid, double score, double latency, double thr) {
    if (h->n < TOPN) {
        h->a[h->n].tid = tid; h->a[h->n].score = score; h->a[h->n].latency = latency; h->a[h->n].thr = thr; h->n++;
        int i = h->n - 1;
        while (i > 0) {
            int p = (i - 1) >> 1;
            if (h->a[p].score <= h->a[i].score) break;
            topn_node_t tmp = h->a[p]; h->a[p] = h->a[i]; h->a[i] = tmp; i = p;
        }
    } else {
        if (score <= h->a[0].score) return;
        h->a[0].tid = tid; h->a[0].score = score; h->a[0].latency = latency; h->a[0].thr = thr;
        int i = 0;
        while (1) {
            int l = i*2 + 1, r = l+1, smallest = i;
            if (l < h->n && h->a[l].score < h->a[smallest].score) smallest = l;
            if (r < h->n && h->a[r].score < h->a[smallest].score) smallest = r;
            if (smallest == i) break;
            topn_node_t tmp = h->a[i]; h->a[i] = h->a[smallest]; h->a[smallest] = tmp;
            i = smallest;
        }
    }
}

/* ---------------------- Scoring ------------------------------------- */

static double compute_score_for_task(task_t *t) {
    double base = t->succeeded ? 1.0 : 0.0;
    double lat = (t->ewma_lat > 0.0) ? t->ewma_lat : (t->connect_ms + (t->firstbyte_ms > 0.0 ? t->firstbyte_ms : 0.0));
    if (lat <= 0.0) lat = 1.0;
    double lat_score = 1.0 / (1.0 + lat);
    double thr = (t->ewma_thr > 0.0) ? t->ewma_thr : t->short_kbps;
    if (thr < 0.0) thr = 0.0;
    double thr_score = thr / (thr + 1000.0);
    double score = base*2.0 + lat_score*2.0 + thr_score*3.0 - t->failed*1.0;
    if (!isfinite(score)) score = 0.0;
    return score;
}

/* ---------------------- Progress bars (2 lines) ---------------------- */

static void get_terminal_width(void) {
    struct winsize w;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &w) == 0) {
        if (w.ws_col > 20) term_width = (int)w.ws_col;
    }
}

static void draw_progress_bar_line(const char *label, double frac) {
    if (frac < 0.0) frac = 0.0;
    if (frac > 1.0) frac = 1.0;
    int width = PROGRESS_BAR_WIDTH;
    if (width + 40 > term_width) width = term_width - 40;
    if (width < 10) width = 10;
    int filled = (int)(frac * (double)width + 0.5);
    printf("%-8s [", label);
    for (int i = 0; i < width; ++i) putchar(i < filled ? '#' : ' ');
    printf("] %3.0f%%", frac * 100.0);
}

static void update_progress_display(void) {
    uint64_t nowm = now_ms();
    double elapsed_ms = (double)(nowm - g_start_ms);
    double time_frac = (double)elapsed_ms / (double)MAX_RUN_MS;
    double overall_frac = (g_total_tasks <= 0) ? 0.0 : (double)atomic_load(&g_finished_tasks) / (double)g_total_tasks;
    static int first = 1;
    if (!first) {
        printf("\033[2A"); /* move up two lines */
    } else first = 0;
    draw_progress_bar_line("Time:", time_frac);
    printf("\n");
    draw_progress_bar_line("Overall:", overall_frac);
    printf("\n");
    fflush(stdout);
}

/* ---------------------- Signal handling ----------------------------- */

static void sigint_handler(int signo) {
    (void)signo;
    atomic_store(&g_shutting_down, true);
}

/* ---------------------- Main ---------------------------------------- */

int main(void) {
    /* basic startup */
    scrub_proxy_environment();
    get_terminal_width();

    warnf("Starting static SOCKS5 evaluator\n");
    warnf("Proxy list: %s\nTest target: %s:%u\nConcurrency: %d  Per-IP: %d\n",
          PROXY_LIST_PATH, TEST_TARGET, (unsigned)TEST_PORT, CONCURRENCY, PER_IP_LIMIT);

    if (signal(SIGINT, sigint_handler) == SIG_ERR) warnf("[WARN] failed to set SIGINT handler\n");
    if (signal(SIGPIPE, SIG_IGN) == SIG_ERR) warnf("[WARN] failed to ignore SIGPIPE\n");

    if (load_and_resolve() != 0) fatal("failed to load proxies from %s\n", PROXY_LIST_PATH);
    warnf("Loaded %d proxies\n", tasks_count);
    g_total_tasks = tasks_count;

    if (tasks_count == 0) {
        warnf("No proxies found, exiting.\n");
        return 0;
    }

    gipmap = ipmap_new((size_t)tasks_count * 2 + 16);
    if (!gipmap) fatal("failed to allocate ipmap\n");
    for (int i = 0; i < tasks_count; ++i) {
        uint32_t ip = tasks[i].addr.sin_addr.s_addr;
        int idx = ipmap_get_or_insert(gipmap, ip);
        tasks[i].ipmap_idx = idx;
    }

    timers = timer_heap_new(4096);
    if (!timers) fatal("failed to create timers\n");

    int epfd = epoll_create1(EPOLL_CLOEXEC);
    if (epfd < 0) fatal("epoll_create1 failed: %s\n", strerror(errno));

    int concurrency_limit = CONCURRENCY;
    if (concurrency_limit > tasks_count) concurrency_limit = tasks_count;

    int next_idx = 0;
    g_start_ms = now_ms();
    g_last_progress_ms = g_start_ms;
    uint64_t run_deadline_ms = g_start_ms + MAX_RUN_MS;

    struct epoll_event events[EPOLL_MAX_EVENTS];

    /* initial two-line reservation */
    printf("\n\n");
    fflush(stdout);

    while (!atomic_load(&g_shutting_down) && now_ms() < run_deadline_ms) {
        /* schedule new tasks */
        for (; next_idx < tasks_count && active_conn < concurrency_limit && !atomic_load(&g_shutting_down); ++next_idx) {
            task_t *t = &tasks[next_idx];
            if (!t->resolved) { atomic_fetch_add(&g_finished_tasks, 1); continue; }
            int ipidx = t->ipmap_idx;
            if (gipmap->vals[ipidx] >= PER_IP_LIMIT) continue;
            if (start_connect_and_register(epfd, t) == 0) {
                active_conn++;
                gipmap->vals[ipidx] += 1;
            } else {
                t->failed++; t->state = S_FAILED; atomic_fetch_add(&g_finished_tasks, 1);
            }
        }

        /* timer-driven epoll timeout */
        uint64_t next_timer_ms;
        int timeout_ms = PROGRESS_UPDATE_MS;
        if (timer_heap_peek(timers, &next_timer_ms)) {
            uint64_t nowm = now_ms();
            if (next_timer_ms <= nowm) timeout_ms = 0;
            else {
                uint64_t diff = next_timer_ms - nowm;
                if (diff < (uint64_t)timeout_ms) timeout_ms = (int)diff;
            }
        }

        int n = epoll_wait(epfd, events, EPOLL_MAX_EVENTS, timeout_ms);
        if (n < 0) {
            if (errno == EINTR) { process_timers(epfd); goto progress_update; }
            fatal("epoll_wait failed: %s\n", strerror(errno));
        }

        for (int i = 0; i < n; ++i) {
            task_t *t = (task_t*)events[i].data.ptr;
            if (!t || !t->alive) continue;
            handle_event(epfd, t, events[i].events);
            /* handler increments finished counter when terminal */
        }

        process_timers(epfd);

    progress_update:
        if (now_ms() - g_last_progress_ms >= (uint64_t)PROGRESS_UPDATE_MS) {
            update_progress_display();
            g_last_progress_ms = now_ms();
        }

        if ( (next_idx >= tasks_count && active_conn == 0) || atomic_load(&g_shutting_down) ) break;
    }

    /* shutdown: mark shutting down and drain epoll */
    atomic_store(&g_shutting_down, true);

    /* drain any remaining events to avoid use-after-free */
    while (1) {
        int n2 = epoll_wait(epfd, events, EPOLL_MAX_EVENTS, 0);
        if (n2 <= 0) break;
        for (int i = 0; i < n2; ++i) {
            task_t *t = (task_t*)events[i].data.ptr;
            if (!t || !t->alive) continue;
            handle_event(epfd, t, events[i].events);
        }
    }

    /* close all sockets and mark tasks dead */
    for (int i = 0; i < tasks_count; ++i) {
        task_t *t = &tasks[i];
        if (t && t->alive) {
            safe_finalize_close(epfd, t);
            if (t->state != S_DONE && t->state != S_FAILED) {
                t->failed++; t->state = S_FAILED;
                atomic_fetch_add(&g_finished_tasks, 1);
            }
        }
    }

    /* at this point it's safe to close epoll */
    close(epfd);

    /* compute scores & select topN (min-heap) */
    topn_heap_t top; topn_init(&top);
    for (int i = 0; i < tasks_count; ++i) {
        task_t *t = &tasks[i];
        double score = compute_score_for_task(t);
        /* store score in short_kbps for backward compat in print */
        t->short_kbps = score;
        topn_push(&top, i, score, t->ewma_lat > 0.0 ? t->ewma_lat : t->connect_ms, t->ewma_thr);
    }

    /* extract into array descending */
    int outn = top.n;
    int order[TOPN];
    int oi = 0;
    while (top.n > 0) {
        order[oi++] = top.a[0].tid;
        top.a[0] = top.a[--top.n];
        int idx2 = 0;
        while (1) {
            int l = idx2*2 + 1, r = l+1, s = idx2;
            if (l < top.n && top.a[l].score < top.a[s].score) s = l;
            if (r < top.n && top.a[r].score < top.a[s].score) s = r;
            if (s == idx2) break;
            topn_node_t tmp = top.a[idx2]; top.a[idx2] = top.a[s]; top.a[s] = tmp;
            idx2 = s;
        }
    }

    /* clear progress area */
    printf("\033[2A");
    printf("\033[K\n\033[K\n");
    fflush(stdout);

    /* print results largest-first */
    printf("Top %d proxies:\n", outn);
    for (int i = outn - 1; i >= 0; --i) {
        int tid = order[i];
        if (tid < 0 || tid >= tasks_count) continue;
        task_t *t = &tasks[tid];
        printf("%2d) %s port:%u score:%.4f succ:%d fail:%d ewma_thr:%.2f kbps ewma_lat:%.2f ms conn:%.2f ms firstbyte:%.2f ms\n",
               outn - i,
               t->original, t->port, t->short_kbps, t->succeeded, t->failed,
               t->ewma_thr, t->ewma_lat, t->connect_ms, t->firstbyte_ms);
    }

    timer_heap_free(timers);
    ipmap_free(gipmap);
    free(tasks);
    warnf("Finished run. Completed: %d/%d\n", (int)atomic_load(&g_finished_tasks), g_total_tasks);
    return 0;
}

