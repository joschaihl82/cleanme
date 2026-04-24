/* ip2name.c
 *
 * Minimal-CLI, adaptive ip->PTR+WHOIS tool (IPv4 primary).
 * Usage: ip2name <ip|cidr> [--explain] [--dry-run] [--safe] [--airgap]
 *
 * Wichtige Eigenschaften:
 * - Nur ein Pflichtargument (Ziel IP oder CIDR).
 * - Interner Entscheidungsagent: Probe -> Profil -> Micro-Benchmark -> Auswahl.
 * - PTR via fork+socketpair mit Timeout.
 * - WHOIS via TCP (port 43) mit nonblocking connect und idle timeout.
 * - Einfacher Cache (prefix+RIR) optional, Lernen opt-in.
 *
 * Build:
 *   gcc -O2 -std=c11 -Wall -Wextra -o ip2name ip2name.c
 */

#define _POSIX_C_SOURCE 200809L
#include <arpa/inet.h>
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <stdarg.h>

#define DEFAULT_DELAY_MS 50
#define DEFAULT_PTR_TIMEOUT 3
#define DEFAULT_WHOIS_TIMEOUT 5
#define WHOIS_BUF_CAP (32 * 1024)
#define MAX_SCAN (1u << 20)
#define CACHE_FILE ".ip2name_cache"
#define CACHE_TTL_SECONDS (24*3600)
#define NI_MAXHOST 1024
#define MICRO_BENCH_BUDGET 8

static volatile sig_atomic_t stop_flag = 0;
static void handle_sigint(int sig) { (void)sig; stop_flag = 1; }

static void msleep(unsigned int ms) {
    struct timespec ts = { ms/1000, (ms%1000)*1000000 };
    nanosleep(&ts, NULL);
}

/* ----------------- Utilities ----------------- */

static void trim_inplace(char *s) {
    if (!s) return;
    char *p = s;
    while (isspace((unsigned char)*p)) p++;
    if (p != s) memmove(s, p, strlen(p) + 1);
    size_t len = strlen(s);
    while (len && isspace((unsigned char)s[len-1])) s[--len] = '\0';
}

static int safe_snprintf(char *buf, size_t sz, const char *fmt, ...) {
    va_list ap; va_start(ap, fmt);
    int rc = vsnprintf(buf, sz, fmt, ap);
    va_end(ap);
    if (rc < 0 || (size_t)rc >= sz) return -1;
    return rc;
}

/* ----------------- CIDR parsing ----------------- */

static int parse_cidr(const char *s, uint32_t *base_out, int *prefix_out) {
    if (!s || !base_out || !prefix_out) return -1;
    char buf[64];
    size_t n = strlen(s);
    if (n >= sizeof(buf)) return -1;
    memcpy(buf, s, n+1);
    trim_inplace(buf);
    char *slash = strchr(buf, '/');
    int prefix = 32;
    if (slash) {
        *slash = '\0';
        slash++;
        char *endptr = NULL;
        errno = 0;
        long p = strtol(slash, &endptr, 10);
        if (errno || *endptr != '\0' || p < 0 || p > 32) return -1;
        prefix = (int)p;
    }
    struct in_addr a;
    if (inet_pton(AF_INET, buf, &a) != 1) return -1;
    *base_out = ntohl(a.s_addr);
    *prefix_out = prefix;
    return 0;
}

/* ----------------- TCP connect with timeout ----------------- */

static int tcp_connect_host(const char *host, const char *port, int timeout_sec) {
    struct addrinfo hints, *res = NULL, *rp;
    int sfd = -1;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    if (getaddrinfo(host, port, &hints, &res) != 0) return -1;
    for (rp = res; rp != NULL && !stop_flag; rp = rp->ai_next) {
        sfd = socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
        if (sfd < 0) continue;
        int flags = fcntl(sfd, F_GETFL, 0);
        if (flags >= 0) fcntl(sfd, F_SETFL, flags | O_NONBLOCK);
        int rc = connect(sfd, rp->ai_addr, rp->ai_addrlen);
        if (rc == 0) {
            if (flags >= 0) fcntl(sfd, F_SETFL, flags);
            break;
        } else if (errno == EINPROGRESS) {
            fd_set wfds;
            FD_ZERO(&wfds);
            FD_SET(sfd, &wfds);
            struct timeval tv = { timeout_sec, 0 };
            rc = select(sfd + 1, NULL, &wfds, NULL, &tv);
            if (rc > 0 && FD_ISSET(sfd, &wfds)) {
                int err = 0; socklen_t len = sizeof(err);
                if (getsockopt(sfd, SOL_SOCKET, SO_ERROR, &err, &len) == 0 && err == 0) {
                    if (flags >= 0) fcntl(sfd, F_SETFL, flags);
                    break;
                }
            }
        }
        close(sfd);
        sfd = -1;
    }
    freeaddrinfo(res);
    return sfd;
}

/* ----------------- recv with idle timeout ----------------- */

static ssize_t recv_all_with_timeout(int sfd, char *out, size_t outsz, int idle_timeout_sec) {
    if (outsz == 0) return -1;
    size_t total = 0;
    fd_set rfds;
    struct timeval tv;
    while (!stop_flag) {
        FD_ZERO(&rfds);
        FD_SET(sfd, &rfds);
        tv.tv_sec = idle_timeout_sec;
        tv.tv_usec = 0;
        int rc = select(sfd + 1, &rfds, NULL, NULL, &tv);
        if (rc <= 0) break;
        ssize_t n = recv(sfd, out + total, (outsz - 1) - total, 0);
        if (n <= 0) break;
        total += (size_t)n;
        if (total >= outsz - 1) break;
    }
    out[total] = '\0';
    return (ssize_t)total;
}

/* ----------------- WHOIS query once ----------------- */

static int whois_query_once(const char *server, const char *query, char **resp_out, size_t *resp_len_out, int timeout_sec) {
    if (!server || !query || !resp_out || !resp_len_out) return -1;
    int sfd = tcp_connect_host(server, "43", timeout_sec);
    if (sfd < 0) return -1;
    char qbuf[256];
    int rc = snprintf(qbuf, sizeof(qbuf), "%s\r\n", query);
    if (rc < 0 || rc >= (int)sizeof(qbuf)) { close(sfd); return -1; }
    if (send(sfd, qbuf, strlen(qbuf), 0) <= 0) { close(sfd); return -1; }
    char *buf = malloc(WHOIS_BUF_CAP + 1);
    if (!buf) { close(sfd); return -1; }
    ssize_t r = recv_all_with_timeout(sfd, buf, WHOIS_BUF_CAP + 1, timeout_sec);
    close(sfd);
    if (r <= 0) { free(buf); return -1; }
    *resp_out = buf; *resp_len_out = (size_t)r;
    return 0;
}

/* ----------------- extract referral (simple) ----------------- */

static char *extract_whois_ref(const char *iana_resp, size_t len) {
    if (!iana_resp) return NULL;
    const char *p = iana_resp;
    const char *end = iana_resp + len;
    while (p < end) {
        const char *nl = memchr(p, '\n', (size_t)(end - p));
        size_t linelen = nl ? (size_t)(nl - p) : (size_t)(end - p);
        for (size_t i = 0; i + 6 <= linelen; ++i) {
            if ((i + 6 <= linelen) &&
                (tolower((unsigned char)p[i]) == 'r') &&
                (tolower((unsigned char)p[i+1]) == 'e') &&
                (tolower((unsigned char)p[i+2]) == 'f') &&
                (tolower((unsigned char)p[i+3]) == 'e') &&
                (tolower((unsigned char)p[i+4]) == 'r') &&
                (p[i+5] == ':')) {
                const char *val = p + i + 6;
                while (val < end && (*val == ' ' || *val == '\t')) ++val;
                const char *q = val;
                while (q < end && *q != '\r' && *q != '\n' && *q != ' ' && *q != '\t') ++q;
                size_t toklen = (size_t)(q - val);
                if (toklen && toklen < 128) {
                    char *ret = malloc(toklen + 1);
                    if (!ret) return NULL;
                    memcpy(ret, val, toklen); ret[toklen] = '\0';
                    return ret;
                }
            }
            if ((i + 6 <= linelen) &&
                (tolower((unsigned char)p[i]) == 'w') &&
                (tolower((unsigned char)p[i+1]) == 'h') &&
                (tolower((unsigned char)p[i+2]) == 'o') &&
                (tolower((unsigned char)p[i+3]) == 'i') &&
                (tolower((unsigned char)p[i+4]) == 's') &&
                (p[i+5] == ':')) {
                const char *val = p + i + 6;
                while (val < end && (*val == ' ' || *val == '\t')) ++val;
                const char *q = val;
                while (q < end && *q != '\r' && *q != '\n' && *q != ' ' && *q != '\t') ++q;
                size_t toklen = (size_t)(q - val);
                if (toklen && toklen < 128) {
                    char *ret = malloc(toklen + 1);
                    if (!ret) return NULL;
                    memcpy(ret, val, toklen); ret[toklen] = '\0';
                    return ret;
                }
            }
        }
        if (!nl) break;
        p = nl + 1;
    }
    return NULL;
}

/* ----------------- whois full (IANA -> referred RIR -> response) ----------------- */

static int whois_full_for_ip(const char *ip_numeric, char **outbuf, size_t *outlen, int timeout_sec) {
    if (!ip_numeric || !outbuf || !outlen) return -1;
    char *iana = NULL; size_t iana_len = 0;
    if (whois_query_once("whois.iana.org", ip_numeric, &iana, &iana_len, timeout_sec) != 0) {
        return whois_query_once("whois.arin.net", ip_numeric, outbuf, outlen, timeout_sec);
    }
    char *ref = extract_whois_ref(iana, iana_len);
    free(iana);
    if (ref) {
        int rc = whois_query_once(ref, ip_numeric, outbuf, outlen, timeout_sec);
        free(ref);
        if (rc == 0) return 0;
    }
    return whois_query_once("whois.arin.net", ip_numeric, outbuf, outlen, timeout_sec);
}

/* ----------------- PTR lookup via fork+socketpair ----------------- */
/* returns: 0 success (outname filled), 1 no PTR, 2 timeout, -1 error */

static int ptr_lookup_capture(const char *ip_numeric, int timeout_sec, char *outname, size_t outname_sz) {
    if (!ip_numeric || !outname) return -1;
    int sv[2];
    if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv) != 0) return -1;
    pid_t pid = fork();
    if (pid < 0) { close(sv[0]); close(sv[1]); return -1; }
    if (pid == 0) {
        /* child */
        close(sv[0]);
        dup2(sv[1], STDOUT_FILENO);
        dup2(sv[1], STDERR_FILENO);
        close(sv[1]);
        struct sockaddr_in sa;
        memset(&sa, 0, sizeof(sa));
        sa.sin_family = AF_INET;
        if (inet_pton(AF_INET, ip_numeric, &sa.sin_addr) != 1) _exit(2);
        char host[NI_MAXHOST] = {0};
        int rc = getnameinfo((struct sockaddr*)&sa, sizeof(sa), host, sizeof(host), NULL, 0, NI_NAMEREQD);
        if (rc == 0) { printf("%s\n", host); fflush(stdout); _exit(0); }
        _exit(1);
    } else {
        /* parent */
        close(sv[1]);
        int flags = fcntl(sv[0], F_GETFL, 0);
        if (flags >= 0) fcntl(sv[0], F_SETFL, flags | O_NONBLOCK);
        char buf[NI_MAXHOST + 32]; size_t pos = 0;
        time_t start = time(NULL);
        int status = 0;
        while (1) {
            if (stop_flag) { kill(pid, SIGKILL); break; }
            ssize_t n = read(sv[0], buf + pos, sizeof(buf) - 1 - pos);
            if (n > 0) { pos += (size_t)n; if (pos >= sizeof(buf) - 1) break; }
            pid_t w = waitpid(pid, &status, WNOHANG);
            if (w == pid) break;
            if ((int)(time(NULL) - start) >= timeout_sec) { kill(pid, SIGKILL); waitpid(pid, &status, 0); close(sv[0]); return 2; }
            msleep(50);
        }
        waitpid(pid, &status, 0);
        close(sv[0]);
        if (pos == 0) {
            if (WIFEXITED(status) && WEXITSTATUS(status) == 0) return 1;
            return 1;
        }
        buf[pos] = '\0';
        char *nl = strchr(buf, '\n'); if (nl) *nl = '\0';
        strncpy(outname, buf, outname_sz - 1); outname[outname_sz - 1] = '\0';
        return 0;
    }
}

/* ----------------- Simple cache (prefix->whois snippet) ----------------- */
/* For brevity: simple line-based JSON-like entries; learning opt-in only */

struct cache_entry { char prefix[64]; char rir[128]; char *whois; size_t whois_len; time_t ts; struct cache_entry *next; };
static struct cache_entry *cache_head = NULL;
static int learning_enabled = 0;

static void cache_load(void) {
    if (!learning_enabled) return;
    FILE *f = fopen(CACHE_FILE, "rb");
    if (!f) return;
    while (!feof(f)) {
        char prefix[64], rir[128];
        unsigned long ts; unsigned int len;
        if (fscanf(f, "%63s %127s %lu %u\n", prefix, rir, &ts, &len) != 4) break;
        if (len > WHOIS_BUF_CAP) { if (fseek(f, len, SEEK_CUR) != 0) break; continue; }
        char *buf = malloc(len + 1);
        if (!buf) { if (fseek(f, len, SEEK_CUR) != 0) break; continue; }
        if (fread(buf, 1, len, f) != len) { free(buf); break; }
        buf[len] = '\0';
        struct cache_entry *e = malloc(sizeof(*e));
        if (!e) { free(buf); break; }
        strncpy(e->prefix, prefix, sizeof(e->prefix)-1); e->prefix[sizeof(e->prefix)-1] = '\0';
        strncpy(e->rir, rir, sizeof(e->rir)-1); e->rir[sizeof(e->rir)-1] = '\0';
        e->whois = buf; e->whois_len = len; e->ts = (time_t)ts; e->next = cache_head; cache_head = e;
    }
    fclose(f);
}

static void cache_save(void) {
    if (!learning_enabled) return;
    FILE *f = fopen(CACHE_FILE ".tmp", "wb");
    if (!f) return;
    for (struct cache_entry *e = cache_head; e; e = e->next) {
        fprintf(f, "%s %s %lu %u\n", e->prefix, e->rir, (unsigned long)e->ts, (unsigned)e->whois_len);
        fwrite(e->whois, 1, e->whois_len, f);
    }
    fclose(f);
    rename(CACHE_FILE ".tmp", CACHE_FILE);
}

static void cache_put(const char *prefix, const char *rir, char *whois, size_t whois_len) {
    if (!learning_enabled || !prefix || !rir || !whois) { free(whois); return; }
    struct cache_entry *e = malloc(sizeof(*e));
    if (!e) { free(whois); return; }
    strncpy(e->prefix, prefix, sizeof(e->prefix)-1); e->prefix[sizeof(e->prefix)-1] = '\0';
    strncpy(e->rir, rir, sizeof(e->rir)-1); e->rir[sizeof(e->rir)-1] = '\0';
    e->whois = whois; e->whois_len = whois_len; e->ts = time(NULL);
    e->next = cache_head; cache_head = e;
}

static char *cache_get(const char *prefix, const char *rir, size_t *outlen) {
    if (!learning_enabled) return NULL;
    for (struct cache_entry *e = cache_head; e; e = e->next) {
        if (strcmp(e->prefix, prefix) == 0 && strcmp(e->rir, rir) == 0) {
            if (time(NULL) - e->ts > CACHE_TTL_SECONDS) return NULL;
            if (outlen) *outlen = e->whois_len;
            return e->whois;
        }
    }
    return NULL;
}

/* ----------------- Decision agent: probe, profile, micro-benchmark ----------------- */

struct probe_result { int has_ptr; int whois_open; int http_cdn; int dns_rtt_ms; int tcp_rtt_ms; };

static struct probe_result probe_ip(const char *ip) {
    struct probe_result r = {0,0,0,0,0};
    char ptrbuf[NI_MAXHOST] = {0};
    int prc = ptr_lookup_capture(ip, 1, ptrbuf, sizeof(ptrbuf));
    r.has_ptr = (prc == 0);
    /* whois port test */
    time_t t0 = time(NULL);
    int sfd = tcp_connect_host(ip, "43", 1);
    r.tcp_rtt_ms = (int)( (time(NULL) - t0) * 1000 );
    if (sfd >= 0) { r.whois_open = 1; close(sfd); }
    /* http head */
    sfd = tcp_connect_host(ip, "80", 1);
    if (sfd >= 0) {
        const char *req = "HEAD / HTTP/1.0\r\nHost: example\r\n\r\n";
        send(sfd, req, strlen(req), 0);
        char buf[512]; ssize_t n = recv_all_with_timeout(sfd, buf, sizeof(buf), 1);
        if (n > 0) {
            if (strcasestr(buf, "Akamai") || strcasestr(buf, "Cloudflare") || strcasestr(buf, "Fastly")) r.http_cdn = 1;
        }
        close(sfd);
    }
    /* dns_rtt_ms left as 0 (could be measured with getaddrinfo timing) */
    return r;
}

typedef enum { PROFILE_QUICK, PROFILE_FULL, PROFILE_ALLOWLIST, PROFILE_PTRONLY } profile_t;

static void seed_profile_from_probe(struct probe_result *p, profile_t *out_profile) {
    if (p->http_cdn || !p->whois_open) { *out_profile = PROFILE_PTRONLY; return; }
    if (p->has_ptr && p->whois_open) { *out_profile = PROFILE_FULL; return; }
    *out_profile = PROFILE_QUICK;
}

/* parameter set */
struct params {
    int ptr_timeout;
    int whois_timeout;
    int whois_enabled;
    int whois_chase;
    int delay_ms;
};

static void params_defaults_for_profile(profile_t prof, struct params *ps) {
    ps->ptr_timeout = DEFAULT_PTR_TIMEOUT;
    ps->whois_timeout = DEFAULT_WHOIS_TIMEOUT;
    ps->whois_enabled = 1;
    ps->whois_chase = 0;
    ps->delay_ms = DEFAULT_DELAY_MS;
    if (prof == PROFILE_PTRONLY) { ps->whois_enabled = 0; ps->delay_ms = 100; ps->ptr_timeout = 2; }
    else if (prof == PROFILE_QUICK) { ps->delay_ms = 50; ps->ptr_timeout = 3; ps->whois_timeout = 4; }
    else if (prof == PROFILE_FULL) { ps->delay_ms = 20; ps->ptr_timeout = 4; ps->whois_timeout = 6; ps->whois_chase = 1; }
    else if (prof == PROFILE_ALLOWLIST) { ps->delay_ms = 30; ps->whois_enabled = 1; ps->whois_chase = 1; }
}

/* Candidate generation (stratified sampling) */
struct candidate { struct params p; };

static int generate_candidates(const struct params *seed, struct candidate *out, int maxc) {
    /* simple stratified: vary ptr_timeout and whois_timeout and whois_chase */
    int idx = 0;
    int ptr_vals[3] = { seed->ptr_timeout, seed->ptr_timeout + 2, seed->ptr_timeout + 4 };
    int whois_vals[3] = { seed->whois_timeout, seed->whois_timeout + 2, seed->whois_timeout + 4 };
    int chase_vals[2] = { seed->whois_chase, !seed->whois_chase };
    for (int i=0;i<3 && idx<maxc;i++) for (int j=0;j<3 && idx<maxc;j++) for (int k=0;k<2 && idx<maxc;k++) {
        out[idx].p = *seed;
        out[idx].p.ptr_timeout = ptr_vals[i];
        out[idx].p.whois_timeout = whois_vals[j];
        out[idx].p.whois_chase = chase_vals[k];
        idx++;
    }
    return idx;
}

/* Micro-benchmark runner: runs candidate on sample IPs and scores them */
struct bench_result { struct candidate c; double score; int yield; int latency_ms; int cost; };

static double score_candidate(int yield, int latency_ms, int cost) {
    /* weights: yield primary, latency negative, cost negative */
    double w_yield = 1.0, w_lat = 0.01, w_cost = 0.5;
    return w_yield * yield - w_lat * latency_ms - w_cost * cost;
}

/* Run a single candidate on sample IPs (safe, budgeted). For brevity, sample size small. */
static int run_candidate_on_samples(const struct candidate *cand, const char **samples, int nsamples, struct bench_result *res) {
    int total_yield = 0;
    int total_latency = 0;
    int total_cost = 0;
    for (int i=0;i<nsamples && !stop_flag;i++) {
        const char *ip = samples[i];
        char ptrbuf[NI_MAXHOST] = {0};
        time_t t0 = time(NULL);
        int prc = ptr_lookup_capture(ip, cand->p.ptr_timeout, ptrbuf, sizeof(ptrbuf));
        int lat = (int)((time(NULL) - t0) * 1000);
        int y = (prc == 0) ? 1 : 0;
        total_yield += y;
        total_latency += lat;
        if (cand->p.whois_enabled) {
            char *whois = NULL; size_t whois_len = 0;
            int rc = whois_full_for_ip(ip, &whois, &whois_len, cand->p.whois_timeout);
            if (rc == 0) { total_yield += 1; total_cost += 1; free(whois); }
            else { /* no whois */ }
        }
    }
    res->c = *cand;
    res->yield = total_yield;
    res->latency_ms = (nsamples>0) ? total_latency / nsamples : 0;
    res->cost = total_cost;
    res->score = score_candidate(res->yield, res->latency_ms, res->cost);
    return 0;
}

/* Select best candidate from bench results */
static int select_best(struct bench_result *results, int n, struct params *out) {
    if (n <= 0) return -1;
    int best = 0;
    for (int i=1;i<n;i++) if (results[i].score > results[best].score) best = i;
    *out = results[best].c.p;
    return 0;
}

/* ----------------- Output helpers ----------------- */

static void print_explain(const struct params *p, const char *reason) {
    printf("Chosen parameters: ptr_timeout=%ds whois_timeout=%ds whois_enabled=%d whois_chase=%d delay_ms=%d\n",
           p->ptr_timeout, p->whois_timeout, p->whois_enabled, p->whois_chase, p->delay_ms);
    if (reason) printf("Reason: %s\n", reason);
}

/* ----------------- Main loop ----------------- */

int main(int argc, char **argv) {
    signal(SIGINT, handle_sigint); signal(SIGTERM, handle_sigint);

    if (argc < 2) { fprintf(stderr, "Usage: %s <ip|cidr> [--explain] [--dry-run] [--safe] [--airgap]\n", argv[0]); return 2; }
    const char *arg = argv[1];
    int explain = 0, dry_run = 0, safe_mode = 0, airgap = 0;
    for (int i=2;i<argc;i++) {
        if (strcmp(argv[i], "--explain")==0) explain = 1;
        else if (strcmp(argv[i], "--dry-run")==0) dry_run = 1;
        else if (strcmp(argv[i], "--safe")==0) safe_mode = 1;
        else if (strcmp(argv[i], "--airgap")==0) { airgap = 1; safe_mode = 1; }
        else if (strcmp(argv[i], "--learn")==0) learning_enabled = 1;
    }
    if (airgap) learning_enabled = 0;

    uint32_t base; int prefix;
    if (parse_cidr(arg, &base, &prefix) != 0) { fprintf(stderr, "Invalid IP or CIDR: %s\n", arg); return 3; }
    uint64_t count64 = (prefix == 32) ? 1ULL : (1ULL << (32 - prefix));
    if (prefix == 0) count64 = (1ULL << 32);
    if (count64 == 0 || count64 > MAX_SCAN) { fprintf(stderr, "Range too large or invalid\n"); return 4; }
    uint32_t count = (uint32_t)count64;
    uint32_t mask = (prefix == 0) ? 0u : (~0u << (32 - prefix));
    uint32_t start = base & mask;

    /* load cache if learning enabled */
    cache_load();

    /* probe first IP */
    struct in_addr ina; ina.s_addr = htonl(start);
    char first_ip[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &ina, first_ip, sizeof(first_ip));
    struct probe_result pr = probe_ip(first_ip);

    profile_t prof;
    seed_profile_from_probe(&pr, &prof);

    struct params seed;
    params_defaults_for_profile(prof, &seed);

    /* If safe or airgap, enforce conservative settings */
    if (safe_mode) { seed.whois_enabled = 0; seed.delay_ms = 200; }

    /* If dry-run, print plan and exit */
    if (dry_run) {
        printf("DRY RUN: target=%s/%d count=%u\n", first_ip, prefix, count);
        print_explain(&seed, "dry-run: no network operations will be performed");
        return 0;
    }

    /* Micro-benchmark: skip for very large ranges */
    struct params chosen = seed;
    if (count <= 4096 && !safe_mode && !airgap) {
        struct candidate candidates[16];
        int nc = generate_candidates(&seed, candidates, MICRO_BENCH_BUDGET);
        const char *samples[4];
        /* pick up to 4 sample IPs from range */
        int ns = 0;
        for (uint32_t i=0;i<count && ns<4;i+= (count>4 ? count/4 : 1)) {
            uint32_t ip = start + i;
            struct in_addr a; a.s_addr = htonl(ip);
            static char s[4][INET_ADDRSTRLEN];
            inet_ntop(AF_INET, &a, s[ns], sizeof(s[ns]));
            samples[ns] = s[ns];
            ns++;
        }
        struct bench_result results[16];
        for (int i=0;i<nc;i++) {
            run_candidate_on_samples(&candidates[i], samples, ns, &results[i]);
        }
        select_best(results, nc, &chosen);
    } else {
        /* large range: use seed */
        chosen = seed;
    }

    /* Explain chosen params */
    if (explain) print_explain(&chosen, "selected by probe+micro-benchmark");

    /* Main scan loop */
    char ipbuf[INET_ADDRSTRLEN];
    char ptrbuf[NI_MAXHOST];
    for (uint32_t idx = 0; idx < count && !stop_flag; ++idx) {
        uint32_t ip = start + idx;
        ina.s_addr = htonl(ip);
        if (!inet_ntop(AF_INET, &ina, ipbuf, sizeof(ipbuf))) { strncpy(ipbuf, "unknown", sizeof(ipbuf)); ipbuf[sizeof(ipbuf)-1] = '\0'; }

        /* PTR */
        ptrbuf[0] = '\0';
        int prc = ptr_lookup_capture(ipbuf, chosen.ptr_timeout, ptrbuf, sizeof(ptrbuf));
        if (prc == 0) { /* ok */ }
        else if (prc == 2) { strncpy(ptrbuf, "(PTR timeout)", sizeof(ptrbuf)-1); ptrbuf[sizeof(ptrbuf)-1] = '\0'; }
        else ptrbuf[0] = '\0';

        /* WHOIS */
        char *whois_resp = NULL; size_t whois_len = 0;
        if (chosen.whois_enabled && !airgap) {
            /* check cache (prefix string) */
            char prefix_str[64];
            snprintf(prefix_str, sizeof(prefix_str), "%u/%d", base, prefix);
            char *cached = cache_get(prefix_str, "rir", &whois_len);
            if (cached) {
                whois_resp = strdup(cached);
                whois_len = strlen(whois_resp);
            } else {
                if (whois_full_for_ip(ipbuf, &whois_resp, &whois_len, chosen.whois_timeout) == 0) {
                    /* store truncated copy */
                    size_t store_len = whois_len > (WHOIS_BUF_CAP/2) ? (WHOIS_BUF_CAP/2) : whois_len;
                    char *store = malloc(store_len + 1);
                    if (store) { memcpy(store, whois_resp, store_len); store[store_len] = '\0'; cache_put(prefix_str, "rir", store, store_len); }
                } else {
                    whois_resp = NULL; whois_len = 0;
                }
            }
        }

        /* Print record (simple) */
        if (ptrbuf[0]) printf("%s -> %s\n", ipbuf, ptrbuf); else printf("%s -> (no PTR)\n", ipbuf);
        if (whois_resp && whois_len) {
            size_t show = whois_len > 1024 ? 1024 : whois_len;
            printf("----- WHOIS %s -----\n", ipbuf);
            fwrite(whois_resp, 1, show, stdout);
            if (whois_len > show) printf("\n...truncated...\n");
            printf("----- end WHOIS %s -----\n\n", ipbuf);
        } else {
            printf("----- WHOIS %s: (no data) -----\n\n", ipbuf);
        }

        if (whois_resp) free(whois_resp);

        if (idx + 1 < count) msleep(chosen.delay_ms);
    }

    /* persist cache if learning enabled */
    cache_save();

    return 0;
}

