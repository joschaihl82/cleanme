/*
 * wifibridge.c
 *
 * WiFi-to-WiFi bridge orchestrator with deep adapter capability analysis.
 *
 * Build:
 *   cc -std=c11 -Wall -Wextra -D__BSD_VISIBLE=1 -o wifibridge wifibridge.c -lpthread
 *
 * Run as root.
 *
 * Behavior:
 * - On startup the program performs a deep, non-destructive analysis of the WiFi adapter
 *   and kernel driver to determine whether WiFi-to-WiFi bridging (multiple VAPs + bridge add)
 *   is practically possible. If not, it exits with a clear NO and detailed diagnostics.
 *
 * - Diagnostics read /dev, /proc, getifaddrs(), /sys where available, and common kernel log files.
 * - The analysis is conservative and attempts to clean up any temporary objects it creates.
 *
 * Notes:
 * - This file targets FreeBSD-like systems where SIOCIFCREATE / PF_ROUTE are relevant.
 * - The code avoids executing external programs; it only reads kernel interfaces and files.
 */

#ifndef __BSD_VISIBLE
#define __BSD_VISIBLE 1
#endif

/* System headers */
#include <sys/types.h>
#include <sys/param.h>
#include <sys/time.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/event.h>
#include <sys/ioctl.h>
#include <sys/uio.h>

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <stdarg.h>
#include <signal.h>
#include <fcntl.h>
#include <time.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/sysctl.h>
#include <net/route.h>
#include <net/if_dl.h>
#include <pthread.h>
#include <stdint.h>
#include <inttypes.h>
#include <dirent.h>
#include <limits.h>
#include <stdbool.h>

#ifdef __FreeBSD__
#include <net/if_var.h>
#include <net/if_clone.h>
#endif

#ifdef HAVE_PFVAR_H
#include <net/pfvar.h>
#endif

/* Configuration */
#define AP_VAP "wlan0"
#define STA_VAP "wlan1"
#define BRIDGE_IF "bridge0"
#define BRIDGE_GW "192.168.50.1"
#define BRIDGE_NETMASK "255.255.255.0"
#define DHCP_POOL "192.168.50.100"
#define DHCP_LEASE 3600

/* Minimal DHCP packet */
struct dhcp_packet {
    uint8_t op, htype, hlen, hops;
    uint32_t xid;
    uint16_t secs, flags;
    uint32_t ciaddr, yiaddr, siaddr, giaddr;
    uint8_t chaddr[16];
    uint8_t sname[64];
    uint8_t file[128];
    uint8_t options[312];
} __attribute__((packed));

/* Diagnose callback type */
typedef void (*diagnose_fn_t)(const char *file, int line, const char *func,
                              const char *expr, int err);

/* Assertion helpers */
#define ERR_COLOR_START "\x1b[41;37m"
#define ERR_COLOR_END   "\x1b[0m"

static inline void _assert_fail_common(const char *file, int line, const char *func,
                                       const char *expr, const char *msg,
                                       int severe, diagnose_fn_t diag, int err)
{
    if (diag) diag(file, line, func, expr, err);

    fprintf(stderr, ERR_COLOR_START);
    fprintf(stderr, "ASSERTION FAILED\n");
    fprintf(stderr, "  File: %s\n", file);
    fprintf(stderr, "  Line: %d\n", line);
    fprintf(stderr, "  Func: %s\n", func);
    if (expr && expr[0]) fprintf(stderr, "  Expr: %s\n", expr);
    if (msg && msg[0]) fprintf(stderr, "  Msg : %s\n", msg);
    if (err != 0) fprintf(stderr, "  Errno: %d (%s)\n", err, strerror(err));
    fprintf(stderr, ERR_COLOR_END "\n");
    fflush(stderr);

    if (severe) {
#if defined(__i386__) || defined(__x86_64__)
        __asm__ volatile("int3");
#else
        raise(SIGTRAP);
#endif
    }
    exit(1);
}

/* Assert macros */
#define ASSERT(expr) \
    do { if (!(expr)) _assert_fail_common(__FILE__, __LINE__, __func__, #expr, NULL, 0, NULL, 0); } while (0)

#define ASSERT_FATAL(expr) \
    do { if (!(expr)) _assert_fail_common(__FILE__, __LINE__, __func__, #expr, NULL, 1, NULL, 0); } while (0)

#define ASSERT_DIAG(expr, diag_fn) \
    do { if (!(expr)) _assert_fail_common(__FILE__, __LINE__, __func__, #expr, NULL, 0, (diag_fn), errno); } while (0)

#define ASSERT_FATAL_DIAG(expr, diag_fn) \
    do { if (!(expr)) _assert_fail_common(__FILE__, __LINE__, __func__, #expr, NULL, 1, (diag_fn), errno); } while (0)

#define ASSERT_MSG_DIAG(expr, msg, diag_fn) \
    do { if (!(expr)) _assert_fail_common(__FILE__, __LINE__, __func__, #expr, (msg), 0, (diag_fn), errno); } while (0)

#define ASSERT_PTR_NOT_NULL_FATAL(ptr) \
    do { if ((ptr) == NULL) _assert_fail_common(__FILE__, __LINE__, __func__, #ptr " != NULL", "pointer is NULL", 1, NULL, errno); } while (0)

#define ASSERT_PTR_NOT_NULL_FATAL_DIAG(ptr, diag_fn) \
    do { if ((ptr) == NULL) _assert_fail_common(__FILE__, __LINE__, __func__, #ptr " != NULL", "pointer is NULL", 1, (diag_fn), errno); } while (0)

#define ASSERT_OK(rc) \
    do { if ((rc) != 0) _assert_fail_common(__FILE__, __LINE__, __func__, #rc " == 0", NULL, 0, NULL, (rc)); } while (0)

#define ASSERT_OK_DIAG(rc, diag_fn) \
    do { if ((rc) != 0) _assert_fail_common(__FILE__, __LINE__, __func__, #rc " == 0", NULL, 0, (diag_fn), (rc)); } while (0)

/* Logging helpers */
static void log_info(const char *fmt, ...) {
    va_list ap; va_start(ap, fmt); vfprintf(stdout, fmt, ap); va_end(ap);
    fputc('\n', stdout);
    fflush(stdout);
}
static void log_warn(const char *fmt, ...) {
    va_list ap; va_start(ap, fmt); vfprintf(stderr, fmt, ap); va_end(ap);
    fputc('\n', stderr);
    fflush(stderr);
}

/* Utility */
static char *xstrdup(const char *s) {
    if (!s) return NULL;
    char *r = strdup(s);
    if (!r) { perror("strdup"); exit(1); }
    return r;
}

/* Diagnostic helpers */
static void append_line(char **buf, size_t *len, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    char tmp[1024];
    int n = vsnprintf(tmp, sizeof(tmp), fmt, ap);
    va_end(ap);
    if (n < 0) return;
    size_t need = (size_t)n + 2;
    size_t old = *len;
    char *nb = realloc(*buf, old + need + 1);
    if (!nb) return;
    *buf = nb;
    memcpy(*buf + old, tmp, (size_t)n);
    (*buf)[old + n] = '\n';
    (*buf)[old + n + 1] = '\0';
    *len = old + need;
}

static void collect_ifaddrs_info(char **out, size_t *outlen) {
    struct ifaddrs *ifa = NULL, *it;
    if (getifaddrs(&ifa) != 0) {
        append_line(out, outlen, "getifaddrs failed: %s", strerror(errno));
        return;
    }
    for (it = ifa; it; it = it->ifa_next) {
        if (!it->ifa_name) continue;
        char addrbuf[INET6_ADDRSTRLEN] = {0};
        const char *addrstr = NULL;
        if (it->ifa_addr) {
            if (it->ifa_addr->sa_family == AF_INET) {
                struct sockaddr_in *sin = (struct sockaddr_in *)it->ifa_addr;
                inet_ntop(AF_INET, &sin->sin_addr, addrbuf, sizeof(addrbuf));
                addrstr = addrbuf;
            } else if (it->ifa_addr->sa_family == AF_INET6) {
                struct sockaddr_in6 *sin6 = (struct sockaddr_in6 *)it->ifa_addr;
                inet_ntop(AF_INET6, &sin6->sin6_addr, addrbuf, sizeof(addrbuf));
                addrstr = addrbuf;
            }
        }
        append_line(out, outlen, "iface: %s flags=0x%x addr=%s", it->ifa_name, it->ifa_flags, addrstr ? addrstr : "(none)");
    }
    freeifaddrs(ifa);
}

static void collect_dev_nodes(char **out, size_t *outlen) {
    DIR *d = opendir("/dev");
    if (!d) {
        append_line(out, outlen, "opendir(/dev) failed: %s", strerror(errno));
        return;
    }
    struct dirent *de;
    while ((de = readdir(d)) != NULL) {
        if (de->d_name[0] == '\0') continue;
        if (strstr(de->d_name, "wlan") || strstr(de->d_name, "iwm") || strstr(de->d_name, "iwlwifi") ||
            strstr(de->d_name, "if_") || strstr(de->d_name, "wifi")) {
            append_line(out, outlen, "/dev/%s", de->d_name);
        }
    }
    closedir(d);
}

static void collect_pf_info(char **out, size_t *outlen) {
    int fd = open("/dev/pf", O_RDONLY);
    if (fd < 0) {
        append_line(out, outlen, "/dev/pf open failed: %s", strerror(errno));
    } else {
        append_line(out, outlen, "/dev/pf exists and is openable (fd=%d)", fd);
        close(fd);
    }
}

static void collect_proc_info(char **out, size_t *outlen) {
    FILE *f;
    f = fopen("/proc/modules", "r");
    if (f) {
        append_line(out, outlen, "---- /proc/modules ----");
        char line[512];
        while (fgets(line, sizeof(line), f)) {
            line[strcspn(line, "\n")] = '\0';
            append_line(out, outlen, "%s", line);
        }
        fclose(f);
    } else {
        append_line(out, outlen, "/proc/modules not present or not readable: %s", strerror(errno));
    }
    f = fopen("/proc/devices", "r");
    if (f) {
        append_line(out, outlen, "---- /proc/devices ----");
        char line[512];
        while (fgets(line, sizeof(line), f)) {
            line[strcspn(line, "\n")] = '\0';
            append_line(out, outlen, "%s", line);
        }
        fclose(f);
    } else {
        append_line(out, outlen, "/proc/devices not present or not readable: %s", strerror(errno));
    }
}

static void collect_kernel_module_dirs(char **out, size_t *outlen) {
    struct stat st;
    if (stat("/boot/kernel", &st) == 0 && S_ISDIR(st.st_mode)) {
        append_line(out, outlen, "kernel modules in /boot/kernel (listing up to 50 entries):");
        DIR *d = opendir("/boot/kernel");
        if (d) {
            struct dirent *de;
            int cnt = 0;
            while ((de = readdir(d)) != NULL && cnt < 50) {
                if (de->d_name[0] == '.') continue;
                append_line(out, outlen, "  /boot/kernel/%s", de->d_name);
                cnt++;
            }
            closedir(d);
        } else {
            append_line(out, outlen, "  cannot open /boot/kernel: %s", strerror(errno));
        }
    } else {
        append_line(out, outlen, "/boot/kernel not present or not a directory");
    }
    if (stat("/lib/modules", &st) == 0 && S_ISDIR(st.st_mode)) {
        append_line(out, outlen, "kernel modules in /lib/modules (listing up to 50 entries):");
        DIR *d = opendir("/lib/modules");
        if (d) {
            struct dirent *de;
            int cnt = 0;
            while ((de = readdir(d)) != NULL && cnt < 50) {
                if (de->d_name[0] == '.') continue;
                append_line(out, outlen, "  /lib/modules/%s", de->d_name);
                cnt++;
            }
            closedir(d);
        } else {
            append_line(out, outlen, "  cannot open /lib/modules: %s", strerror(errno));
        }
    } else {
        append_line(out, outlen, "/lib/modules not present or not a directory");
    }
}

/* collect kernel logs */
static void collect_dmesg_like_logs(char **out, size_t *outlen) {
    const char *paths[] = {
        "/var/run/dmesg.boot",
        "/var/log/dmesg",
        "/var/log/kern.log",
        "/var/log/messages",
        "/var/log/syslog"
    };
    for (size_t i = 0; i < sizeof(paths)/sizeof(paths[0]); ++i) {
        const char *p = paths[i];
        FILE *f = fopen(p, "r");
        if (!f) {
            append_line(out, outlen, "%s: not present or unreadable: %s", p, strerror(errno));
            continue;
        }
        append_line(out, outlen, "---- %s (tail 200 lines) ----", p);
        char **lines = calloc(512, sizeof(char *));
        if (!lines) { fclose(f); continue; }
        size_t idx = 0;
        char buf[1024];
        while (fgets(buf, sizeof(buf), f)) {
            if (idx < 512) {
                lines[idx++] = xstrdup(buf);
            } else {
                free(lines[0]);
                memmove(lines, lines+1, (511) * sizeof(char *));
                lines[511] = xstrdup(buf);
            }
        }
        fclose(f);
        size_t start = idx > 200 ? idx - 200 : 0;
        for (size_t j = start; j < idx; ++j) {
            if (lines[j]) {
                lines[j][strcspn(lines[j], "\n")] = '\0';
                append_line(out, outlen, "%s", lines[j]);
                free(lines[j]);
            }
        }
        free(lines);
    }
}

/* collect bridge members (may be unused on some platforms) */
static void collect_bridge_members(const char *bridge, char **out, size_t *outlen) __attribute__((unused));
static void collect_bridge_members(const char *bridge, char **out, size_t *outlen) {
    char path[PATH_MAX];
    snprintf(path, sizeof(path), "/sys/class/net/%s/brif", bridge);
    struct stat st;
    if (stat(path, &st) == 0 && S_ISDIR(st.st_mode)) {
        append_line(out, outlen, "---- Bridge members via %s ----", path);
        DIR *d = opendir(path);
        if (d) {
            struct dirent *de;
            while ((de = readdir(d)) != NULL) {
                if (de->d_name[0] == '\0') continue;
                if (de->d_name[0] == '.') continue;
                append_line(out, outlen, "  member: %s", de->d_name);
            }
            closedir(d);
            return;
        } else {
            append_line(out, outlen, "  cannot open %s: %s", path, strerror(errno));
        }
    }
    FILE *f = fopen("/proc/net/dev", "r");
    if (f) {
        append_line(out, outlen, "---- /proc/net/dev (interfaces) ----");
        char line[256];
        while (fgets(line, sizeof(line), f)) {
            char *p = strchr(line, ':');
            if (!p) continue;
            char ifname[64];
            int n = (int)(p - line);
            if (n <= 0 || n >= (int)sizeof(ifname)) continue;
            strncpy(ifname, line, n);
            ifname[n] = '\0';
            char *s = ifname;
            while (*s == ' ') s++;
            append_line(out, outlen, "  iface: %s", s);
        }
        fclose(f);
    } else {
        append_line(out, outlen, "/proc/net/dev not readable: %s", strerror(errno));
    }
}

/* Master diagnostic collector */
static char *collect_system_diagnostics(const char *context_msg) {
    char *buf = NULL;
    size_t len = 0;
    append_line(&buf, &len, "=== Diagnostic dump: %s ===", context_msg ? context_msg : "(no context)");
    append_line(&buf, &len, "errno: %d (%s)", errno, strerror(errno));
    append_line(&buf, &len, "Timestamp: %ld", (long)time(NULL));
    append_line(&buf, &len, "User: uid=%d euid=%d", (int)getuid(), (int)geteuid());
    append_line(&buf, &len, "Working dir: (attempting getcwd)");
    char cwd[PATH_MAX];
    if (getcwd(cwd, sizeof(cwd))) append_line(&buf, &len, "  %s", cwd);
    else append_line(&buf, &len, "  getcwd failed: %s", strerror(errno));
    append_line(&buf, &len, "---- network interfaces ----");
    collect_ifaddrs_info(&buf, &len);
    append_line(&buf, &len, "---- /dev nodes (filtered) ----");
    collect_dev_nodes(&buf, &len);
    append_line(&buf, &len, "---- /dev/pf check ----");
    collect_pf_info(&buf, &len);
    append_line(&buf, &len, "---- /proc (best-effort) ----");
    collect_proc_info(&buf, &len);
    append_line(&buf, &len, "---- kernel module dirs (best-effort) ----");
    collect_kernel_module_dirs(&buf, &len);
    append_line(&buf, &len, "---- kernel logs (tail) ----");
    collect_dmesg_like_logs(&buf, &len);
    append_line(&buf, &len, "=== end diagnostic dump ===");
    return buf;
}

/* Diagnose analyzers */
static void analyze_error_generic(const char *file, int line, const char *func,
                                  const char *expr, int err)
{
    (void)file; (void)line; (void)func; (void)expr;
    char *diag = collect_system_diagnostics("generic analyzer");
    if (diag) {
        fprintf(stderr, ERR_COLOR_START "DIAGNOSTIC DUMP (generic):\n%s\n" ERR_COLOR_END "\n", diag);
        free(diag);
    }
    fprintf(stderr, "DIAG SUMMARY: errno=%d (%s)\n", err, strerror(err));
    if (err == EINVAL) {
        fprintf(stderr, "POSSIBLE CAUSES: invalid ioctl args or unsupported operation by driver.\n");
    } else if (err == ENOENT) {
        fprintf(stderr, "POSSIBLE CAUSES: missing device node or kernel module.\n");
    } else if (err == EPERM || err == EACCES) {
        fprintf(stderr, "POSSIBLE CAUSES: insufficient privileges.\n");
    } else {
        fprintf(stderr, "POSSIBLE CAUSES: kernel/driver error; check kernel logs above.\n");
    }
    fprintf(stderr, "ACTION: check driver modules and try manual ifconfig create as root if needed.\n");
}

static void analyze_error_clone_failure(const char *file, int line, const char *func,
                                        const char *expr, int err)
{
    (void)file; (void)line; (void)func; (void)expr;
    char *diag = collect_system_diagnostics("clone failure analyzer");
    if (diag) {
        fprintf(stderr, ERR_COLOR_START "DIAGNOSTIC DUMP (clone):\n%s\n" ERR_COLOR_END "\n", diag);
        free(diag);
    }
    fprintf(stderr, "DIAG SUMMARY: SIOCIFCREATE failed errno=%d (%s)\n", err, strerror(err));
    if (err == EINVAL) {
        fprintf(stderr, "LIKELY: driver rejects clone name or clone API mismatch.\n");
        fprintf(stderr, "Check kernel logs above for driver messages when clone was attempted.\n");
    } else if (err == ENOENT) {
        fprintf(stderr, "LIKELY: kernel module or device node missing.\n");
    } else {
        fprintf(stderr, "LIKELY: kernel/driver error; check kernel logs above.\n");
    }
    fprintf(stderr, "RECOMMEND: If you need multiple VAPs, verify driver supports it or use different hardware/driver.\n");
}

/* Smoke tests */
static int iface_exists(const char *ifname) {
    struct ifaddrs *ifa = NULL, *it;
    if (getifaddrs(&ifa) != 0) return 0;
    int found = 0;
    for (it = ifa; it; it = it->ifa_next) {
        if (!it->ifa_name) continue;
        if (strcmp(it->ifa_name, ifname) == 0) { found = 1; break; }
    }
    freeifaddrs(ifa);
    return found;
}

static int iface_exists_and_up(const char *ifname) {
    struct ifaddrs *ifa = NULL, *it;
    if (getifaddrs(&ifa) != 0) return 0;
    int ok = 0;
    for (it = ifa; it; it = it->ifa_next) {
        if (!it->ifa_name) continue;
        if (strcmp(it->ifa_name, ifname) == 0) {
            if (it->ifa_flags & IFF_UP) ok = 1;
            break;
        }
    }
    freeifaddrs(ifa);
    return ok;
}

static void test_iface_present(const char *ifname) {
    log_info("[smoke] test_iface_present: checking %s", ifname);
    if (!iface_exists_and_up(ifname)) {
        _assert_fail_common(__FILE__, __LINE__, __func__, "interface present and UP", "interface missing or not UP", 1, analyze_error_generic, errno);
    }
    log_info("[smoke] test_iface_present: %s OK", ifname);
}

/* Forward declarations */
static char *detect_phy(void);
static int detect_default_iface_sysctl(char *out, size_t outlen);
static int create_vap_clone(const char *vap_name);
static int destroy_vap_clone(const char *vap_name);
static int create_bridge_clone(const char *bridge);
static int bridge_add_member_ioctl(const char *bridge, const char *member);
static int add_ipv4_addr_rt(const char *ifname, const char *ip, const char *netmask);
static int configure_pf_nat_inprocess(const char *ext_if, const char *bridge_net_cidr);
static void *dhcp_server_thread(void *arg);
static void *monitor_route_events_thread(void *arg);
static int enable_ip_forwarding(void);

/* detect_default_iface_sysctl
 * Fills 'out' with the name of the default IPv4 route interface.
 * Returns 0 on success, -1 on failure.
 */
static int detect_default_iface_sysctl(char *out, size_t outlen) {
    log_info("[detect_default_iface_sysctl] starting");
    int mib[6] = { CTL_NET, PF_ROUTE, 0, AF_INET, NET_RT_DUMP, 0 };
    size_t needed = 0;
    int rc = sysctl(mib, 6, NULL, &needed, NULL, 0);
    if (rc != 0) {
        analyze_error_generic(__FILE__, __LINE__, __func__, "sysctl size", errno);
        return -1;
    }
    if (needed == 0) {
        analyze_error_generic(__FILE__, __LINE__, __func__, "sysctl returned zero size", 0);
        return -1;
    }

    char *buf = malloc(needed);
    if (!buf) {
        log_warn("[detect_default_iface_sysctl] malloc failed");
        return -1;
    }

    rc = sysctl(mib, 6, buf, &needed, NULL, 0);
    if (rc != 0) {
        int e = errno;
        free(buf);
        analyze_error_generic(__FILE__, __LINE__, __func__, "sysctl read", e);
        return -1;
    }

    char *end = buf + needed;
    char *p = buf;
    int found = 0;

    while (p + sizeof(struct rt_msghdr) <= end) {
        struct rt_msghdr *rtm = (struct rt_msghdr *)p;
        if (rtm->rtm_version != RTM_VERSION) break;
        char *cp = p + sizeof(struct rt_msghdr);
        struct sockaddr *sa;
        struct sockaddr *dst = NULL, *gate = NULL, *ifa = NULL, *ifp = NULL;
        int addrs = rtm->rtm_addrs;
        for (int i = 0; i < RTAX_MAX; i++) {
            if (addrs & (1 << i)) {
                sa = (struct sockaddr *)cp;
                if (cp + sa->sa_len > end) break;
                switch (i) {
                    case RTAX_DST: dst = sa; break;
                    case RTAX_GATEWAY: gate = sa; break;
                    case RTAX_IFA: ifa = sa; break;
                    case RTAX_IFP: ifp = sa; break;
                }
                cp += sa->sa_len;
            }
        }

        if (dst && dst->sa_family == AF_INET) {
            struct sockaddr_in *sd = (struct sockaddr_in *)dst;
            if (sd->sin_addr.s_addr == 0 && (rtm->rtm_flags & RTF_GATEWAY)) {
                if (ifp && ifp->sa_family == AF_LINK) {
                    struct sockaddr_dl *sdl = (struct sockaddr_dl *)ifp;
                    if (sdl->sdl_index > 0) {
                        char ifname[IFNAMSIZ];
                        if (if_indextoname(sdl->sdl_index, ifname)) {
                            strncpy(out, ifname, outlen - 1);
                            out[outlen - 1] = '\0';
                            found = 1;
                            break;
                        }
                    }
                }
                if (ifa && ifa->sa_family == AF_INET) {
                    struct sockaddr_in *sifa = (struct sockaddr_in *)ifa;
                    struct ifaddrs *ifa_list = NULL, *it;
                    if (getifaddrs(&ifa_list) == 0) {
                        for (it = ifa_list; it; it = it->ifa_next) {
                            if (it->ifa_addr && it->ifa_addr->sa_family == AF_INET) {
                                struct sockaddr_in *sa4 = (struct sockaddr_in *)it->ifa_addr;
                                if (sa4->sin_addr.s_addr == sifa->sin_addr.s_addr) {
                                    strncpy(out, it->ifa_name, outlen - 1);
                                    out[outlen - 1] = '\0';
                                    found = 1;
                                    break;
                                }
                            }
                        }
                        freeifaddrs(ifa_list);
                        if (found) break;
                    }
                }
                if (gate && gate->sa_family == AF_INET) {
                    struct ifaddrs *ifa_list = NULL, *it;
                    if (getifaddrs(&ifa_list) == 0) {
                        for (it = ifa_list; it; it = it->ifa_next) {
                            if (it->ifa_addr && it->ifa_addr->sa_family == AF_INET) {
                                if (strcmp(it->ifa_name, "lo0") != 0) {
                                    strncpy(out, it->ifa_name, outlen - 1);
                                    out[outlen - 1] = '\0';
                                    found = 1;
                                    break;
                                }
                            }
                        }
                        freeifaddrs(ifa_list);
                        if (found) break;
                    }
                }
            }
        }

        if (rtm->rtm_msglen <= 0) break;
        p += rtm->rtm_msglen;
    }

    free(buf);

    if (!found) {
        analyze_error_generic(__FILE__, __LINE__, __func__, "no default iface found", 0);
        return -1;
    }

    log_info("[detect_default_iface_sysctl] success: %s", out);
    return 0;
}

/* Low-level raw clone attempt */
static int try_create_clone_raw(const char *name) {
#ifdef SIOCIFCREATE
    int s = socket(AF_INET, SOCK_DGRAM, 0);
    if (s < 0) return errno;
    struct ifreq ifr;
    memset(&ifr, 0, sizeof(ifr));
    strncpy(ifr.ifr_name, name, IFNAMSIZ-1);
    if (ioctl(s, SIOCIFCREATE, &ifr) != 0) {
        int e = errno;
        close(s);
        return e;
    }
    close(s);
    return 0;
#else
    (void)name;
    return ENOTSUP;
#endif
}

/* Low-level raw destroy attempt */
static int try_destroy_clone_raw(const char *name) {
#ifdef SIOCIFDESTROY
    int s = socket(AF_INET, SOCK_DGRAM, 0);
    if (s < 0) return errno;
    struct ifreq ifr;
    memset(&ifr, 0, sizeof(ifr));
    strncpy(ifr.ifr_name, name, IFNAMSIZ-1);
    if (ioctl(s, SIOCIFDESTROY, &ifr) != 0) {
        int e = errno;
        close(s);
        return e;
    }
    close(s);
    return 0;
#else
    (void)name;
    return ENOTSUP;
#endif
}

/* Low-level raw bridge add attempt */
static int try_bridge_add_raw(const char *bridge, const char *member) {
#if defined(SIOCBRDGADD)
    int s = socket(AF_INET, SOCK_DGRAM, 0);
    if (s < 0) return errno;
    struct ifreq ifr;
    memset(&ifr, 0, sizeof(ifr));
    strncpy(ifr.ifr_name, bridge, IFNAMSIZ-1);
#if defined(IFNAMSIZ) && (IFNAMSIZ <= sizeof(ifr.ifr_data))
    strncpy((char *)ifr.ifr_data, member, IFNAMSIZ-1);
#endif
    if (ioctl(s, SIOCBRDGADD, &ifr) != 0) {
        int e = errno; close(s); return e;
    }
    close(s);
    return 0;
#elif defined(BRDGADD)
    int s = socket(AF_INET, SOCK_DGRAM, 0);
    if (s < 0) return errno;
    struct ifbreq breq;
    memset(&breq, 0, sizeof(breq));
    strncpy(breq.ifbr_ifsname, member, IFNAMSIZ-1);
    strncpy(breq.ifbr_name, bridge, IFNAMSIZ-1);
    if (ioctl(s, BRDGADD, &breq) != 0) {
        int e = errno; close(s); return e;
    }
    close(s);
    return 0;
#else
    (void)bridge; (void)member;
    return ENOTSUP;
#endif
}

/* Try to create a temporary bridge raw */
static int try_create_bridge_raw(const char *bridge) {
#ifdef SIOCIFCREATE
    int s = socket(AF_INET, SOCK_DGRAM, 0);
    if (s < 0) return errno;
    struct ifreq ifr;
    memset(&ifr, 0, sizeof(ifr));
    strncpy(ifr.ifr_name, bridge, IFNAMSIZ-1);
    if (ioctl(s, SIOCIFCREATE, &ifr) != 0) {
        int e = errno; close(s); return e;
    }
    close(s);
    return 0;
#else
    (void)bridge;
    return ENOTSUP;
#endif
}

/* Try to destroy bridge raw */
static int try_destroy_bridge_raw(const char *bridge) {
#ifdef SIOCIFDESTROY
    int s = socket(AF_INET, SOCK_DGRAM, 0);
    if (s < 0) return errno;
    struct ifreq ifr;
    memset(&ifr, 0, sizeof(ifr));
    strncpy(ifr.ifr_name, bridge, IFNAMSIZ-1);
    if (ioctl(s, SIOCIFDESTROY, &ifr) != 0) {
        int e = errno; close(s); return e;
    }
    close(s);
    return 0;
#else
    (void)bridge;
    return ENOTSUP;
#endif
}

/* Helper: set interface UP */
static int set_if_up(const char *ifname) {
    int s = socket(AF_INET, SOCK_DGRAM, 0);
    if (s < 0) return errno;
    struct ifreq ifr;
    memset(&ifr, 0, sizeof(ifr));
    strncpy(ifr.ifr_name, ifname, IFNAMSIZ-1);
    if (ioctl(s, SIOCGIFFLAGS, &ifr) != 0) {
        int e = errno; close(s); return e;
    }
    if (!(ifr.ifr_flags & IFF_UP)) {
        ifr.ifr_flags |= IFF_UP;
        if (ioctl(s, SIOCSIFFLAGS, &ifr) != 0) {
            int e = errno; close(s); return e;
        }
    }
    close(s);
    return 0;
}

/* Deep adapter capability analysis */
static bool analyze_wifi_adapter_capabilities(const char *phy_if) {
    log_info("[analyze] starting deep adapter capability analysis for phy=%s", phy_if ? phy_if : "(none)");

    bool supports_clone_api = false;
    bool can_create_single_vap = false;
    bool can_create_two_vaps = false;
    bool can_create_bridge = false;
    bool can_add_member = false;

#ifdef SIOCIFCREATE
    supports_clone_api = true;
    log_info("[analyze] SIOCIFCREATE available at compile time");
#else
    supports_clone_api = false;
    log_warn("[analyze] SIOCIFCREATE not available at compile time");
#endif

    const char *test_vap1 = "wifitest0";
    const char *test_vap2 = "wifitest1";
    const char *test_bridge = "wifibr0";
    int rc;

    if (supports_clone_api) {
        rc = try_create_clone_raw(test_vap1);
        if (rc == 0) {
            log_info("[analyze] created test VAP %s (raw)", test_vap1);
            can_create_single_vap = true;
            if (iface_exists_and_up(test_vap1)) log_info("[analyze] %s is present and UP", test_vap1);
            else log_info("[analyze] %s present but not UP (ok for capability test)", test_vap1);
        } else {
            log_warn("[analyze] creating test VAP %s failed: errno=%d (%s)", test_vap1, rc, strerror(rc));
            if (rc == EINVAL) log_warn("[analyze] driver likely rejects clone creation (EINVAL)");
        }
    }

    if (can_create_single_vap) {
        rc = try_create_clone_raw(test_vap2);
        if (rc == 0) {
            log_info("[analyze] created second test VAP %s (raw) — multiple VAPs supported", test_vap2);
            can_create_two_vaps = true;
        } else {
            log_warn("[analyze] creating second test VAP %s failed: errno=%d (%s)", test_vap2, rc, strerror(rc));
            if (rc == EINVAL) log_warn("[analyze] driver rejects creating multiple VAPs (EINVAL)");
        }
    }

    rc = try_create_bridge_raw(test_bridge);
    if (rc == 0) {
        log_info("[analyze] created test bridge %s", test_bridge);
        can_create_bridge = true;
        int up_rc = set_if_up(test_bridge);
        if (up_rc == 0) log_info("[analyze] set %s UP", test_bridge);
        else log_warn("[analyze] failed to set %s UP: %s", test_bridge, strerror(up_rc));
    } else {
        log_warn("[analyze] creating test bridge %s failed: errno=%d (%s)", test_bridge, rc, strerror(rc));
    }

    char candidate_member[IFNAMSIZ] = {0};
    if (phy_if && iface_exists(phy_if)) strncpy(candidate_member, phy_if, IFNAMSIZ-1);
    else if (can_create_single_vap && iface_exists(test_vap1)) strncpy(candidate_member, test_vap1, IFNAMSIZ-1);
    else {
        struct ifaddrs *ifa = NULL, *it;
        if (getifaddrs(&ifa) == 0) {
            for (it = ifa; it; it = it->ifa_next) {
                if (!it->ifa_name) continue;
                if (strncmp(it->ifa_name, "wlan", 4) == 0 || strstr(it->ifa_name, "wifi")) {
                    strncpy(candidate_member, it->ifa_name, IFNAMSIZ-1);
                    break;
                }
            }
            freeifaddrs(ifa);
        }
    }

    if (can_create_bridge && candidate_member[0]) {
        rc = try_bridge_add_raw(test_bridge, candidate_member);
        if (rc == 0) {
            log_info("[analyze] successfully added %s to %s (raw)", candidate_member, test_bridge);
            can_add_member = true;
        } else {
            log_warn("[analyze] adding %s to %s failed: errno=%d (%s)", candidate_member, test_bridge, rc, strerror(rc));
            if (rc == ENOTSUP) log_warn("[analyze] bridge-add ioctl not supported on this system");
        }
    } else {
        if (!can_create_bridge) log_warn("[analyze] cannot test bridge-add because bridge creation failed");
        else if (!candidate_member[0]) log_warn("[analyze] no candidate member found to test bridge-add");
    }

    char *diag = collect_system_diagnostics("adapter capability analysis");
    if (diag) {
        fprintf(stderr, ERR_COLOR_START "ADAPTER CAPABILITY DIAGNOSTIC DUMP:\n%s\n" ERR_COLOR_END "\n", diag);
        free(diag);
    }

    if (can_create_bridge) {
        int d = try_destroy_bridge_raw(test_bridge);
        if (d == 0) log_info("[analyze] destroyed test bridge %s", test_bridge);
        else log_warn("[analyze] failed to destroy test bridge %s: %s", test_bridge, strerror(d));
    }
    if (can_create_two_vaps) {
        int d2 = try_destroy_clone_raw(test_vap2);
        if (d2 == 0) log_info("[analyze] destroyed test VAP %s", test_vap2);
        else log_warn("[analyze] failed to destroy test VAP %s: %s", test_vap2, strerror(d2));
    }
    if (can_create_single_vap) {
        int d1 = try_destroy_clone_raw(test_vap1);
        if (d1 == 0) log_info("[analyze] destroyed test VAP %s", test_vap1);
        else log_warn("[analyze] failed to destroy test VAP %s: %s", test_vap1, strerror(d1));
    }

    bool capable = false;
    if (supports_clone_api && can_create_single_vap && can_create_two_vaps && can_create_bridge && can_add_member) capable = true;
    else capable = false;

    if (capable) {
        log_info("WIFI-TO-WIFI-BRIDGE: YES");
        log_info("REASON: clone API available, multiple VAPs creatable, bridge creation and member add supported.");
        return true;
    } else {
        log_warn("WIFI-TO-WIFI-BRIDGE: NO");
        log_warn("REASONS (summary):");
        if (!supports_clone_api) log_warn(" - SIOCIFCREATE not available at compile time");
        if (!can_create_single_vap) log_warn(" - cannot create a single VAP (driver rejected SIOCIFCREATE)");
        if (can_create_single_vap && !can_create_two_vaps) log_warn(" - driver allows one VAP but rejects creating a second VAP");
        if (!can_create_bridge) log_warn(" - cannot create bridge (SIOCIFCREATE for bridge failed)");
        if (can_create_bridge && !can_add_member) log_warn(" - bridge exists but adding member failed (bridge-add ioctl unsupported or rejected)");
        log_warn("Detailed diagnostic dump printed above.");
        return false;
    }
}

/* Helper: try to set IPv4 address via ioctl (fallback) */
static int set_ifaddr_ioctl(const char *ifname, const char *ip, const char *netmask) {
    int s = socket(AF_INET, SOCK_DGRAM, 0);
    if (s < 0) {
        log_warn("[set_ifaddr_ioctl] socket failed: %s", strerror(errno));
        return -1;
    }

    struct ifreq ifr;
    memset(&ifr, 0, sizeof(ifr));
    strncpy(ifr.ifr_name, ifname, IFNAMSIZ-1);

    struct sockaddr_in sin;
    memset(&sin, 0, sizeof(sin));
#ifdef __linux__
    sin.sin_family = AF_INET;
    if (inet_pton(AF_INET, ip, &sin.sin_addr) != 1) {
        close(s);
        log_warn("[set_ifaddr_ioctl] inet_pton failed for ip=%s", ip);
        return -1;
    }
    memcpy(&ifr.ifr_addr, &sin, sizeof(sin));
    if (ioctl(s, SIOCSIFADDR, &ifr) == 0) {
        struct ifreq ifr2;
        memset(&ifr2, 0, sizeof(ifr2));
        strncpy(ifr2.ifr_name, ifname, IFNAMSIZ-1);
        struct sockaddr_in snet;
        memset(&snet, 0, sizeof(snet));
        snet.sin_family = AF_INET;
        if (inet_pton(AF_INET, netmask, &snet.sin_addr) == 1) {
            memcpy(&ifr2.ifr_netmask, &snet, sizeof(snet));
            if (ioctl(s, SIOCSIFNETMASK, &ifr2) != 0) {
                log_warn("[set_ifaddr_ioctl] SIOCSIFNETMASK failed: %s", strerror(errno));
            }
        }
        close(s);
        log_info("[set_ifaddr_ioctl] SIOCSIFADDR succeeded for %s", ifname);
        return 0;
    } else {
        log_warn("[set_ifaddr_ioctl] SIOCSIFADDR failed: %s", strerror(errno));
    }
#endif

#ifdef __FreeBSD__
    struct ifaliasreq ifa;
    memset(&ifa, 0, sizeof(ifa));
    strncpy(ifa.ifra_name, ifname, IFNAMSIZ-1);
    struct sockaddr_in *sa = (struct sockaddr_in *)&ifa.ifra_addr;
    sa->sin_family = AF_INET;
    if (inet_pton(AF_INET, ip, &sa->sin_addr) != 1) {
        close(s);
        log_warn("[set_ifaddr_ioctl] inet_pton failed for ip=%s", ip);
        return -1;
    }
    struct sockaddr_in *sm = (struct sockaddr_in *)&ifa.ifra_mask;
    sm->sin_family = AF_INET;
    if (inet_pton(AF_INET, netmask, &sm->sin_addr) != 1) {
        /* ignore mask set failure */
    }
    if (ioctl(s, SIOCAIFADDR, &ifa) == 0) {
        close(s);
        log_info("[set_ifaddr_ioctl] SIOCAIFADDR succeeded for %s", ifname);
        return 0;
    } else {
        log_warn("[set_ifaddr_ioctl] SIOCAIFADDR failed: %s", strerror(errno));
    }
#endif

    close(s);
    return -1;
}

/* Replacement add_ipv4_addr_rt with diagnostics and ioctl fallback */
static int add_ipv4_addr_rt(const char *ifname, const char *ip, const char *netmask) {
    log_info("[add_ipv4_addr_rt] starting for %s ip=%s netmask=%s", ifname, ip, netmask);

    int rtsock = socket(PF_ROUTE, SOCK_RAW, 0);
    if (rtsock < 0) {
        log_warn("[add_ipv4_addr_rt] PF_ROUTE socket failed: %s", strerror(errno));
        if (set_ifaddr_ioctl(ifname, ip, netmask) == 0) {
            log_info("[add_ipv4_addr_rt] address set via ioctl fallback");
            return 0;
        }
        return -1;
    }

    char buf[512];
    memset(buf, 0, sizeof(buf));
    struct rt_msghdr *rtm = (struct rt_msghdr *)buf;
    rtm->rtm_version = RTM_VERSION;
    rtm->rtm_type = RTM_ADD;
    rtm->rtm_flags = RTF_UP;
    rtm->rtm_addrs = RTA_IFA | RTA_NETMASK;
    rtm->rtm_seq = 1;
    rtm->rtm_pid = getpid();

    char *cp = buf + sizeof(struct rt_msghdr);

    struct sockaddr_in sin;
    memset(&sin, 0, sizeof(sin));
#ifdef __FreeBSD__
    sin.sin_len = sizeof(sin);
#endif
    sin.sin_family = AF_INET;
    if (inet_pton(AF_INET, ip, &sin.sin_addr) != 1) {
        close(rtsock);
        log_warn("[add_ipv4_addr_rt] inet_pton failed for ip=%s", ip);
        return -1;
    }
    memcpy(cp, &sin, sizeof(sin)); cp += sizeof(sin);

    struct sockaddr_in snet;
    memset(&snet, 0, sizeof(snet));
#ifdef __FreeBSD__
    snet.sin_len = sizeof(snet);
#endif
    snet.sin_family = AF_INET;
    if (inet_pton(AF_INET, netmask, &snet.sin_addr) != 1) {
        inet_pton(AF_INET, BRIDGE_NETMASK, &snet.sin_addr);
    }
    memcpy(cp, &snet, sizeof(snet)); cp += sizeof(snet);

    rtm->rtm_msglen = (int)(cp - buf);

    ssize_t w = write(rtsock, buf, rtm->rtm_msglen);
    if (w < 0) {
        int e = errno;
        close(rtsock);

        log_warn("[add_ipv4_addr_rt] write(RTM_ADD) failed: errno=%d (%s)", e, strerror(e));

        char *diag = collect_system_diagnostics("RTM_ADD failure diagnostics");
        if (diag) {
            fprintf(stderr, ERR_COLOR_START "RTM_ADD DIAGNOSTIC DUMP:\n%s\n" ERR_COLOR_END "\n", diag);
            free(diag);
        }

        struct ifaddrs *ifa = NULL, *it;
        if (getifaddrs(&ifa) == 0) {
            for (it = ifa; it; it = it->ifa_next) {
                if (!it->ifa_name) continue;
                if (strcmp(it->ifa_name, ifname) == 0) {
                    char addrbuf[INET6_ADDRSTRLEN] = {0};
                    const char *addrstr = "(none)";
                    if (it->ifa_addr) {
                        if (it->ifa_addr->sa_family == AF_INET) {
                            struct sockaddr_in *sin2 = (struct sockaddr_in *)it->ifa_addr;
                            inet_ntop(AF_INET, &sin2->sin_addr, addrbuf, sizeof(addrbuf));
                            addrstr = addrbuf;
                        }
                    }
                    log_info("[add_ipv4_addr_rt] iface %s flags=0x%x addr=%s", it->ifa_name, it->ifa_flags, addrstr);
                }
            }
            freeifaddrs(ifa);
        } else {
            log_warn("[add_ipv4_addr_rt] getifaddrs failed while collecting interface snapshot: %s", strerror(errno));
        }

        log_warn("[add_ipv4_addr_rt] attempting ioctl fallback to set address on %s", ifname);
        if (set_ifaddr_ioctl(ifname, ip, netmask) == 0) {
            log_info("[add_ipv4_addr_rt] ioctl fallback succeeded; continuing");
            return 0;
        }

        log_warn("[add_ipv4_addr_rt] ioctl fallback failed; cannot set address automatically");
        return -1;
    }

    fd_set rfds;
    struct timeval tv;
    time_t start = time(NULL);
    int success = 0;
    while (1) {
        FD_ZERO(&rfds); FD_SET(rtsock, &rfds);
        tv.tv_sec = 1; tv.tv_usec = 0;
        int sel = select(rtsock + 1, &rfds, NULL, NULL, &tv);
        if (sel < 0) { if (errno==EINTR) continue; break; }
        if (sel == 0) { if (time(NULL) - start > 3) break; continue; }
        char rbuf[1024];
        ssize_t n = read(rtsock, rbuf, sizeof(rbuf));
        if (n <= 0) break;
        struct rt_msghdr *rr = (struct rt_msghdr *)rbuf;
        if (rr->rtm_pid == getpid() && rr->rtm_seq == rtm->rtm_seq) {
            if (rr->rtm_errno != 0) {
                char _msg[256];
                snprintf(_msg, sizeof(_msg), "RTM_ADD returned errno %d", rr->rtm_errno);
                _assert_fail_common(__FILE__, __LINE__, __func__, "RTM_ADD confirmation", _msg, 0, analyze_error_generic, rr->rtm_errno);
            } else {
                success = 1;
                break;
            }
        }
    }
    close(rtsock);
    if (!success) {
        log_warn("[add_ipv4_addr_rt] no confirmation received for RTM_ADD; attempting ioctl fallback");
        if (set_ifaddr_ioctl(ifname, ip, netmask) == 0) {
            log_info("[add_ipv4_addr_rt] ioctl fallback succeeded after missing RTM confirmation");
            return 0;
        }
        log_warn("[add_ipv4_addr_rt] ioctl fallback failed after missing RTM confirmation");
        return -1;
    }

    log_info("[add_ipv4_addr_rt] success via PF_ROUTE");
    test_iface_present(BRIDGE_IF);
    return 0;
}

/* create_vap_clone with conservative fallback */
static int create_vap_clone(const char *vap_name) {
    log_info("[create_vap_clone] starting for %s", vap_name);

#ifdef SIOCIFCREATE
    if (iface_exists(vap_name)) {
        log_info("[create_vap_clone] %s already exists", vap_name);
        test_iface_present(vap_name);
        return 0;
    }

    int s = socket(AF_INET, SOCK_DGRAM, 0);
    if (s < 0) {
        log_warn("[create_vap_clone] socket failed: %s", strerror(errno));
        return -1;
    }

    struct ifreq ifr;
    memset(&ifr, 0, sizeof(ifr));
    strncpy(ifr.ifr_name, vap_name, IFNAMSIZ-1);

    if (ioctl(s, SIOCIFCREATE, &ifr) == 0) {
        close(s);
        for (int tries = 0; tries < 5; ++tries) {
            if (iface_exists(vap_name)) {
                log_info("[create_vap_clone] %s created", vap_name);
                test_iface_present(vap_name);
                return 0;
            }
            sleep(1);
        }
        log_warn("[create_vap_clone] %s not visible after create", vap_name);
        return -1;
    }

    int e = errno;
    close(s);
    log_warn("[create_vap_clone] SIOCIFCREATE failed for %s: errno=%d (%s)", vap_name, e, strerror(e));

    if (e == EINVAL) {
        log_warn("[create_vap_clone] EINVAL: driver likely does not support creating additional VAPs.");
        char *diag = collect_system_diagnostics("SIOCIFCREATE EINVAL fallback");
        if (diag) {
            fprintf(stderr, ERR_COLOR_START "DIAGNOSTIC DUMP (SIOCIFCREATE EINVAL):\n%s\n" ERR_COLOR_END "\n", diag);
            free(diag);
        }

        if (iface_exists(AP_VAP)) {
            log_warn("[create_vap_clone] Reusing existing %s instead of creating %s", AP_VAP, vap_name);
            if (iface_exists_and_up(AP_VAP)) {
                log_info("[create_vap_clone] %s is UP and will be reused", AP_VAP);
                return 0;
            } else {
                log_warn("[create_vap_clone] %s exists but is not UP; cannot safely reuse", AP_VAP);
                return -1;
            }
        }

        struct ifaddrs *ifa = NULL, *it;
        if (getifaddrs(&ifa) == 0) {
            const char *candidate = NULL;
            for (it = ifa; it; it = it->ifa_next) {
                if (!it->ifa_name) continue;
                if (strncmp(it->ifa_name, "wlan", 4) == 0 || strstr(it->ifa_name, "wifi")) {
                    candidate = it->ifa_name;
                    break;
                }
            }
            if (candidate) {
                log_warn("[create_vap_clone] Found existing interface %s; attempting to reuse it", candidate);
                if (iface_exists_and_up(candidate)) {
                    freeifaddrs(ifa);
                    log_info("[create_vap_clone] %s is UP and will be reused", candidate);
                    return 0;
                } else {
                    log_warn("[create_vap_clone] %s exists but is not UP; cannot safely reuse", candidate);
                    freeifaddrs(ifa);
                    return -1;
                }
            }
            freeifaddrs(ifa);
        } else {
            log_warn("[create_vap_clone] getifaddrs failed during fallback: %s", strerror(errno));
            return -1;
        }

        log_warn("[create_vap_clone] No existing wlan interface found to reuse; cannot create %s automatically", vap_name);
        return -1;
    }

    {
        char *diag = collect_system_diagnostics("SIOCIFCREATE failure (non-EINVAL)");
        if (diag) {
            fprintf(stderr, ERR_COLOR_START "DIAGNOSTIC DUMP (SIOCIFCREATE):\n%s\n" ERR_COLOR_END "\n", diag);
            free(diag);
        }
    }

    return -1;

#else
    (void)vap_name;
    log_warn("[create_vap_clone] SIOCIFCREATE not available on this system");
    return -1;
#endif
}

/* destroy_vap_clone */
static int destroy_vap_clone(const char *vap_name) {
#ifdef SIOCIFDESTROY
    if (!iface_exists(vap_name)) {
        log_info("[destroy_vap_clone] %s does not exist", vap_name);
        return 0;
    }
    int s = socket(AF_INET, SOCK_DGRAM, 0);
    if (s < 0) { log_warn("[destroy_vap_clone] socket failed: %s", strerror(errno)); return -1; }
    struct ifreq ifr;
    memset(&ifr,0,sizeof(ifr));
    strncpy(ifr.ifr_name, vap_name, IFNAMSIZ-1);
    if (ioctl(s, SIOCIFDESTROY, &ifr) != 0) {
        int e = errno; close(s);
        log_warn("[destroy_vap_clone] SIOCIFDESTROY failed for %s: errno=%d (%s)", vap_name, e, strerror(e));
        analyze_error_generic(__FILE__, __LINE__, __func__, vap_name, e);
        return -1;
    }
    close(s);
    for (int tries=0; tries<5; ++tries) {
        if (!iface_exists(vap_name)) { log_info("[destroy_vap_clone] %s destroyed", vap_name); return 0; }
        sleep(1);
    }
    log_warn("[destroy_vap_clone] %s still present after destroy", vap_name);
    return -1;
#else
    (void)vap_name;
    log_warn("[destroy_vap_clone] SIOCIFDESTROY not available on this system");
    return -1;
#endif
}

/* create_bridge_clone with automatic IFF_UP attempt and diagnostics */
static int create_bridge_clone(const char *bridge) {
    log_info("[create_bridge_clone] starting for %s", bridge);
#ifdef SIOCIFCREATE
    if (iface_exists(bridge)) {
        log_info("[create_bridge_clone] %s already exists", bridge);

        if (!iface_exists_and_up(bridge)) {
            log_warn("[create_bridge_clone] %s exists but is not UP; attempting to set IFF_UP", bridge);

            int s = socket(AF_INET, SOCK_DGRAM, 0);
            if (s < 0) {
                log_warn("[create_bridge_clone] socket failed: %s", strerror(errno));
            } else {
                struct ifreq ifr;
                memset(&ifr, 0, sizeof(ifr));
                strncpy(ifr.ifr_name, bridge, IFNAMSIZ-1);

                if (ioctl(s, SIOCGIFFLAGS, &ifr) == 0) {
                    short flags = ifr.ifr_flags;
                    if (!(flags & IFF_UP)) {
                        ifr.ifr_flags = flags | IFF_UP;
                        if (ioctl(s, SIOCSIFFLAGS, &ifr) == 0) {
                            log_info("[create_bridge_clone] %s set to UP via SIOCSIFFLAGS", bridge);
                        } else {
                            log_warn("[create_bridge_clone] failed to set IFF_UP on %s: %s", bridge, strerror(errno));
                        }
                    } else {
                        log_info("[create_bridge_clone] %s already UP", bridge);
                    }
                } else {
                    log_warn("[create_bridge_clone] SIOCGIFFLAGS failed for %s: %s", bridge, strerror(errno));
                }
                close(s);
            }

            if (iface_exists_and_up(bridge)) {
                log_info("[create_bridge_clone] %s is now UP", bridge);
                test_iface_present(bridge);
                return 0;
            } else {
                char *diag = collect_system_diagnostics("bridge exists but not UP");
                if (diag) {
                    fprintf(stderr, ERR_COLOR_START "BRIDGE DIAGNOSTIC DUMP:\n%s\n" ERR_COLOR_END "\n", diag);
                    free(diag);
                }
                log_warn("[create_bridge_clone] %s still not UP after attempted fix", bridge);
                return -1;
            }
        }

        test_iface_present(bridge);
        return 0;
    }

    int s = socket(AF_INET, SOCK_DGRAM, 0);
    if (s < 0) { log_warn("[create_bridge_clone] socket failed: %s", strerror(errno)); return -1; }
    struct ifreq ifr;
    memset(&ifr,0,sizeof(ifr));
    strncpy(ifr.ifr_name, bridge, IFNAMSIZ-1);
    if (ioctl(s, SIOCIFCREATE, &ifr) != 0) {
        int e = errno; close(s);
        log_warn("[create_bridge_clone] SIOCIFCREATE failed: errno=%d (%s)", e, strerror(e));
        analyze_error_generic(__FILE__, __LINE__, __func__, bridge, e);
        return -1;
    }
    close(s);
    for (int tries=0; tries<5; ++tries) {
        if (iface_exists(bridge)) {
            int s2 = socket(AF_INET, SOCK_DGRAM, 0);
            if (s2 >= 0) {
                struct ifreq ifr2;
                memset(&ifr2,0,sizeof(ifr2));
                strncpy(ifr2.ifr_name, bridge, IFNAMSIZ-1);
                if (ioctl(s2, SIOCGIFFLAGS, &ifr2) == 0) {
                    if (!(ifr2.ifr_flags & IFF_UP)) {
                        ifr2.ifr_flags |= IFF_UP;
                        ioctl(s2, SIOCSIFFLAGS, &ifr2);
                    }
                }
                close(s2);
            }
            log_info("[create_bridge_clone] %s created", bridge);
            test_iface_present(bridge);
            return 0;
        }
        sleep(1);
    }
    log_warn("[create_bridge_clone] %s not visible after create", bridge);
    return -1;
#else
    (void)bridge;
    log_warn("[create_bridge_clone] SIOCIFCREATE not available on this system");
    return -1;
#endif
}

/* bridge_add_member_ioctl with enhanced diagnostics */
static int bridge_add_member_ioctl(const char *bridge, const char *member) {
#ifdef SIOCBRDGADD
    int s = socket(AF_INET, SOCK_DGRAM, 0);
    if (s < 0) { log_warn("[bridge_add_member_ioctl] socket failed: %s", strerror(errno)); return -1; }
    struct ifreq ifr;
    memset(&ifr,0,sizeof(ifr));
    strncpy(ifr.ifr_name, bridge, IFNAMSIZ-1);
#if defined(IFNAMSIZ) && (IFNAMSIZ <= sizeof(ifr.ifr_data))
    strncpy((char *)ifr.ifr_data, member, IFNAMSIZ-1);
#endif
    if (ioctl(s, SIOCBRDGADD, &ifr) != 0) {
        int e = errno; close(s);
        log_warn("[bridge_add_member_ioctl] SIOCBRDGADD failed: errno=%d (%s)", e, strerror(e));

        char *diag = collect_system_diagnostics("SIOCBRDGADD failure");
        if (diag) {
            fprintf(stderr, ERR_COLOR_START "BRIDGE ADD DIAGNOSTIC DUMP:\n%s\n" ERR_COLOR_END "\n", diag);
            free(diag);
        }

        char *buf = NULL;
        size_t buflen = 0;
        append_line(&buf, &buflen, "Bridge: %s attempted add member: %s", bridge, member);
        collect_bridge_members(bridge, &buf, &buflen);
        if (buf) {
            fprintf(stderr, ERR_COLOR_START "BRIDGE MEMBERS (best-effort):\n%s\n" ERR_COLOR_END "\n", buf);
            free(buf);
        }

        analyze_error_generic(__FILE__, __LINE__, __func__, member, e);
        return -1;
    }
    close(s);
    sleep(1);
    log_info("[bridge_add_member_ioctl] success: %s -> %s", member, bridge);
    test_iface_present(member);
    return 0;
#elif defined(BRDGADD)
    int s = socket(AF_INET, SOCK_DGRAM, 0);
    if (s < 0) { log_warn("[bridge_add_member_ioctl] socket failed: %s", strerror(errno)); return -1; }
    struct ifbreq breq;
    memset(&breq,0,sizeof(breq));
    strncpy(breq.ifbr_ifsname, member, IFNAMSIZ-1);
    strncpy(breq.ifbr_name, bridge, IFNAMSIZ-1);
    if (ioctl(s, BRDGADD, &breq) != 0) {
        int e = errno; close(s);
        log_warn("[bridge_add_member_ioctl] BRDGADD failed: errno=%d (%s)", e, strerror(e));

        char *diag = collect_system_diagnostics("BRDGADD failure");
        if (diag) {
            fprintf(stderr, ERR_COLOR_START "BRIDGE ADD DIAGNOSTIC DUMP:\n%s\n" ERR_COLOR_END "\n", diag);
            free(diag);
        }

        char *buf = NULL;
        size_t buflen = 0;
        append_line(&buf, &buflen, "Bridge: %s attempted add member: %s", bridge, member);
        collect_bridge_members(bridge, &buf, &buflen);
        if (buf) {
            fprintf(stderr, ERR_COLOR_START "BRIDGE MEMBERS (best-effort):\n%s\n" ERR_COLOR_END "\n", buf);
            free(buf);
        }

        analyze_error_generic(__FILE__, __LINE__, __func__, member, e);
        return -1;
    }
    close(s);
    sleep(1);
    log_info("[bridge_add_member_ioctl] success: %s -> %s", member, bridge);
    test_iface_present(member);
    return 0;
#else
    (void)bridge; (void)member;
    log_warn("[bridge_add_member_ioctl] no bridge-add ioctl available on this system");
    return -1;
#endif
}

/* PF detection (best-effort) */
static int configure_pf_nat_inprocess(const char *ext_if, const char *bridge_net_cidr) {
    (void)ext_if; (void)bridge_net_cidr;
#ifdef HAVE_PFVAR_H
    int fd = open("/dev/pf", O_RDWR);
    if (fd < 0) {
        log_warn("[configure_pf_nat_inprocess] /dev/pf open failed: %s", strerror(errno));
        return -1;
    }
#ifdef DIOCGETSTATUS
    struct pfioc_status status;
    memset(&status, 0, sizeof(status));
    if (ioctl(fd, DIOCGETSTATUS, &status) == 0) {
        log_info("[configure_pf_nat_inprocess] PF running=%d", status.running);
    } else {
        log_warn("[configure_pf_nat_inprocess] DIOCGETSTATUS ioctl failed: %s", strerror(errno));
    }
#else
    log_info("[configure_pf_nat_inprocess] PF headers present but no DIOCGETSTATUS macro");
#endif
    close(fd);
    return -1;
#else
    log_info("[configure_pf_nat_inprocess] PF headers not available at compile time; skipping");
    return -1;
#endif
}

/* DHCP server thread (minimal) */
static void *dhcp_server_thread(void *arg) {
    (void)arg;
    log_info("[dhcp_server_thread] starting");
    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) { log_warn("[dhcp] socket failed: %s", strerror(errno)); return NULL; }
    int on = 1;
    setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &on, sizeof(on));
    setsockopt(sock, SOL_SOCKET, SO_BROADCAST, &on, sizeof(on));
    struct sockaddr_in addr;
    memset(&addr,0,sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(67);
    addr.sin_addr.s_addr = INADDR_ANY;
    if (bind(sock, (struct sockaddr *)&addr, sizeof(addr)) != 0) {
        log_warn("[dhcp] bind failed: %s", strerror(errno));
        close(sock); return NULL;
    }
    log_info("[dhcp_server_thread] DHCP server listening on port 67 (in-process)");
    while (1) {
        struct dhcp_packet req;
        struct sockaddr_in cli;
        socklen_t clilen = sizeof(cli);
        ssize_t n = recvfrom(sock, &req, sizeof(req), 0, (struct sockaddr *)&cli, &clilen);
        if (n <= 0) { if (errno==EINTR) continue; break; }
        uint8_t msgtype = 0;
        if (n >= (ssize_t)(offsetof(struct dhcp_packet, options) + 4)) {
            int i = 4;
            while (i < (int)sizeof(req.options)) {
                uint8_t code = req.options[i++];
                if (code == 255) break;
                if (code == 0) continue;
                if (i >= (int)sizeof(req.options)) break;
                uint8_t len = req.options[i++];
                if (i + len > (int)sizeof(req.options)) break;
                if (code == 53 && len >= 1) { msgtype = req.options[i]; break; }
                i += len;
            }
        }
        if (msgtype == 1) { /* DISCOVER */
            struct dhcp_packet offer;
            memset(&offer,0,sizeof(offer));
            offer.op = 2; offer.htype = req.htype; offer.hlen = req.hlen; offer.xid = req.xid;
            memcpy(offer.chaddr, req.chaddr, 16);
            struct in_addr tmp;
            inet_pton(AF_INET, DHCP_POOL, &tmp);
            memcpy(&offer.yiaddr, &tmp.s_addr, sizeof(offer.yiaddr));
            inet_pton(AF_INET, BRIDGE_GW, &tmp);
            memcpy(&offer.siaddr, &tmp.s_addr, sizeof(offer.siaddr));
            offer.options[0]=99; offer.options[1]=130; offer.options[2]=83; offer.options[3]=99;
            int opt=4;
            offer.options[opt++]=53; offer.options[opt++]=1; offer.options[opt++]=2;
            offer.options[opt++]=54; offer.options[opt++]=4;
            inet_pton(AF_INET, BRIDGE_GW, &tmp); memcpy(offer.options+opt, &tmp.s_addr, 4); opt+=4;
            offer.options[opt++]=51; offer.options[opt++]=4; uint32_t lease = htonl(DHCP_LEASE); memcpy(offer.options+opt,&lease,4); opt+=4;
            offer.options[opt++]=1; offer.options[opt++]=4; inet_pton(AF_INET, BRIDGE_NETMASK, &tmp); memcpy(offer.options+opt, &tmp.s_addr, 4); opt+=4;
            offer.options[opt++]=3; offer.options[opt++]=4; inet_pton(AF_INET, BRIDGE_GW, &tmp); memcpy(offer.options+opt, &tmp.s_addr, 4); opt+=4;
            offer.options[opt++]=6; offer.options[opt++]=4; inet_pton(AF_INET, "8.8.8.8", &tmp); memcpy(offer.options+opt, &tmp.s_addr, 4); opt+=4;
            offer.options[opt++]=255;
            struct sockaddr_in dest; memset(&dest,0,sizeof(dest)); dest.sin_family=AF_INET; dest.sin_port=htons(68); dest.sin_addr.s_addr=INADDR_BROADCAST;
            setsockopt(sock, SOL_SOCKET, SO_BROADCAST, &on, sizeof(on));
            sendto(sock, &offer, sizeof(offer), 0, (struct sockaddr *)&dest, sizeof(dest));
        } else if (msgtype == 3) { /* REQUEST */
            struct dhcp_packet ack;
            memset(&ack,0,sizeof(ack));
            ack.op = 2; ack.htype = req.htype; ack.hlen = req.hlen; ack.xid = req.xid;
            memcpy(ack.chaddr, req.chaddr, 16);
            struct in_addr tmp;
            inet_pton(AF_INET, DHCP_POOL, &tmp); memcpy(&ack.yiaddr, &tmp.s_addr, sizeof(ack.yiaddr));
            inet_pton(AF_INET, BRIDGE_GW, &tmp); memcpy(&ack.siaddr, &tmp.s_addr, sizeof(ack.siaddr));
            ack.options[0]=99; ack.options[1]=130; ack.options[2]=83; ack.options[3]=99;
            int opt=4;
            ack.options[opt++]=53; ack.options[opt++]=1; ack.options[opt++]=5;
            ack.options[opt++]=54; ack.options[opt++]=4; inet_pton(AF_INET, BRIDGE_GW, &tmp); memcpy(ack.options+opt, &tmp.s_addr, 4); opt+=4;
            ack.options[opt++]=51; ack.options[opt++]=4; uint32_t lease = htonl(DHCP_LEASE); memcpy(ack.options+opt,&lease,4); opt+=4;
            ack.options[opt++]=1; ack.options[opt++]=4; inet_pton(AF_INET, BRIDGE_NETMASK, &tmp); memcpy(ack.options+opt, &tmp.s_addr, 4); opt+=4;
            ack.options[opt++]=3; ack.options[opt++]=4; inet_pton(AF_INET, BRIDGE_GW, &tmp); memcpy(ack.options+opt, &tmp.s_addr, 4); opt+=4;
            ack.options[opt++]=6; ack.options[opt++]=4; inet_pton(AF_INET, "8.8.8.8", &tmp); memcpy(ack.options+opt, &tmp.s_addr, 4); opt+=4;
            ack.options[opt++]=255;
            struct sockaddr_in dest; memset(&dest,0,sizeof(dest)); dest.sin_family=AF_INET; dest.sin_port=htons(68); dest.sin_addr.s_addr=INADDR_BROADCAST;
            setsockopt(sock, SOL_SOCKET, SO_BROADCAST, &on, sizeof(on));
            sendto(sock, &ack, sizeof(ack), 0, (struct sockaddr *)&dest, sizeof(dest));
        }
    }
    close(sock);
    log_info("[dhcp_server_thread] exiting");
    return NULL;
}

/* route monitor thread */
static void *monitor_route_events_thread(void *arg) {
    (void)arg;
    log_info("[monitor_route_events_thread] starting");
    int rtsock = socket(PF_ROUTE, SOCK_RAW, 0);
    ASSERT_FATAL(rtsock >= 0);
    int kq = kqueue();
    ASSERT_FATAL(kq >= 0);
    struct kevent kev;
    EV_SET(&kev, rtsock, EVFILT_READ, EV_ADD, 0, 0, NULL);
    int rc = kevent(kq, &kev, 1, NULL, 0, NULL);
    ASSERT_OK_DIAG(rc, analyze_error_generic);
    log_info("[monitor_route_events_thread] route event monitor started");

    while (1) {
        struct kevent ev;
        int nev = kevent(kq, NULL, 0, &ev, 1, NULL);
        if (nev > 0) {
            if (ev.filter == EVFILT_READ) {
                char buf[2048];
                ssize_t n = read(rtsock, buf, sizeof(buf));
                if (n > 0) {
                    struct rt_msghdr *rtm = (struct rt_msghdr *)buf;
                    log_info("[monitor_route_events_thread] routing message type=%d len=%d", rtm->rtm_type, rtm->rtm_msglen);
                }
            }
        } else if (nev < 0 && errno != EINTR) {
            log_warn("[monitor_route_events_thread] kevent error: %s", strerror(errno));
            break;
        }
    }
    close(rtsock); close(kq);
    log_info("[monitor_route_events_thread] exiting");
    return NULL;
}

/* enable ip forwarding */
static int enable_ip_forwarding(void) {
    log_info("[enable_ip_forwarding] starting");
    int on = 1;
    int rc = sysctlbyname("net.inet.ip.forwarding", NULL, NULL, &on, sizeof(on));
    ASSERT_OK_DIAG(rc, analyze_error_generic);
    log_info("[enable_ip_forwarding] success");
    return 0;
}

/* detect_phy */
static char *detect_phy(void) {
    log_info("[detect_phy] starting");
    const char *prefixes[] = { "iwm", "iwn", "ath", "run", "urtw", "rum", "wlan" };
    const size_t pc = sizeof(prefixes)/sizeof(prefixes[0]);
    struct ifaddrs *ifa = NULL, *it;
    int rc = getifaddrs(&ifa);
    ASSERT_OK_DIAG(rc, analyze_error_generic);
    char *found = NULL;
    for (it = ifa; it; it = it->ifa_next) {
        if (!it->ifa_name) continue;
        if (strcmp(it->ifa_name, "lo0") == 0) continue;
        for (size_t i=0;i<pc;i++) {
            if (strncmp(it->ifa_name, prefixes[i], strlen(prefixes[i]))==0) {
                found = xstrdup(it->ifa_name);
                break;
            }
        }
        if (found) break;
    }
    if (!found) {
        for (it = ifa; it; it = it->ifa_next) {
            if (!it->ifa_name) continue;
            if (strstr(it->ifa_name, "wlan") || strstr(it->ifa_name, "wifi")) {
                found = xstrdup(it->ifa_name);
                break;
            }
        }
    }
    freeifaddrs(ifa);
    ASSERT_PTR_NOT_NULL_FATAL(found);
    log_info("[detect_phy] success: %s", found);
    test_iface_present(found);
    return found;
}

/* main */
int main(void) {
    log_info("[main] starting wifibridge (deep adapter analysis integrated at startup)");
    if (geteuid() != 0) {
        _assert_fail_common(__FILE__, __LINE__, __func__, "root privileges", "must be run as root", 0, analyze_error_generic, errno);
    }
    signal(SIGINT, SIG_IGN);
    signal(SIGTERM, SIG_IGN);

    /* detect physical wlan interface */
    char *phy = detect_phy();
    ASSERT_PTR_NOT_NULL_FATAL(phy);

    /* Run deep adapter capability analysis immediately at startup */
    bool capable = analyze_wifi_adapter_capabilities(phy);
    if (!capable) {
        log_warn("[main] Aborting: WIFI adapter cannot realize WiFi-to-WiFi bridge (see diagnostics above).");
        free(phy);
        return 1;
    }

    /* If capable, proceed with normal startup (create VAPs, bridge, DHCP, etc.) */
    log_info("[main] Adapter capable — proceeding with startup");

    char ext_if[128] = {0};
    if (detect_default_iface_sysctl(ext_if, sizeof(ext_if)) != 0) {
        log_warn("[main] default interface detection failed; using fallback 'em0'");
        strncpy(ext_if, "em0", sizeof(ext_if)-1);
    }
    log_info("[main] external interface: %s", ext_if);

    int rc = create_vap_clone(AP_VAP);
    if (rc != 0) {
        log_warn("[main] create_vap_clone(%s) failed (rc=%d).", AP_VAP, rc);
    } else {
        log_info("[main] AP VAP %s ready", AP_VAP);
    }

    rc = create_vap_clone(STA_VAP);
    if (rc != 0) {
        log_warn("[main] create_vap_clone(%s) failed (rc=%d).", STA_VAP, rc);
        log_warn("[main] Please create STA VAP manually and re-run.");
        free(phy);
        return 1;
    }
    log_info("[main] STA VAP %s ready", STA_VAP);

    rc = create_bridge_clone(BRIDGE_IF);
    if (rc != 0) {
        log_warn("[main] create_bridge_clone(%s) failed (rc=%d). Aborting.", BRIDGE_IF, rc);
        destroy_vap_clone(AP_VAP);
        destroy_vap_clone(STA_VAP);
        free(phy);
        return 1;
    }
    log_info("[main] bridge %s created", BRIDGE_IF);

    rc = bridge_add_member_ioctl(BRIDGE_IF, AP_VAP);
    if (rc != 0) log_warn("[main] failed to add %s to %s", AP_VAP, BRIDGE_IF);
    else log_info("[main] added %s to %s", AP_VAP, BRIDGE_IF);

    rc = bridge_add_member_ioctl(BRIDGE_IF, STA_VAP);
    if (rc != 0) log_warn("[main] failed to add %s to %s", STA_VAP, BRIDGE_IF);
    else log_info("[main] added %s to %s", STA_VAP, BRIDGE_IF);

    rc = add_ipv4_addr_rt(BRIDGE_IF, BRIDGE_GW, BRIDGE_NETMASK);
    if (rc != 0) {
        log_warn("[main] failed to set IP on %s (rc=%d). Aborting.", BRIDGE_IF, rc);
        free(phy);
        return 1;
    }
    log_info("[main] set IP %s on %s", BRIDGE_GW, BRIDGE_IF);

    rc = enable_ip_forwarding();
    if (rc != 0) log_warn("[main] failed to enable IP forwarding (rc=%d).", rc);

    pthread_t dhcp_thread;
    if (pthread_create(&dhcp_thread, NULL, dhcp_server_thread, (void *)BRIDGE_IF) != 0) {
        _assert_fail_common(__FILE__, __LINE__, __func__, "pthread_create(dhcp)", "failed to start DHCP thread", 1, analyze_error_generic, errno);
    }
    log_info("[main] DHCP thread started");

    char bridge_net_cidr[64] = "192.168.50.0/24";
    if (configure_pf_nat_inprocess(ext_if, bridge_net_cidr) == 0) {
        log_info("[main] PF NAT configured in-process");
    } else {
        log_info("[main] PF NAT not configured in-process (skipped)");
    }

    pthread_t mon_thread;
    if (pthread_create(&mon_thread, NULL, monitor_route_events_thread, NULL) != 0) {
        _assert_fail_common(__FILE__, __LINE__, __func__, "pthread_create(monitor)", "failed to start route monitor thread", 1, analyze_error_generic, errno);
    }
    log_info("[main] route monitor thread started");

    free(phy);

    while (1) sleep(60);

    return 0;
}