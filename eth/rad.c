// rad.c — UDP-only, kontinuierliche Ausgabe nur µSv/h
// - netinet/in.h (BSD-Sockets), keine externen Libraries
// - Gibt bei jedem Tick aus: neue Messung oder zuletzt bekannte (Fallback)
// Kompilieren: gcc rad.c -o rad
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <signal.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <math.h>

/* ======================= KONFIGURATION ======================= */
static const int   UDP_PORT        = 5000;     // Port, an dem das Gerät sendet
static const int   TICK_MS         = 200;      // Ausgabeintervall (auch ohne neue Pakete)
static const double CPM_TO_USVH    = 0.0057;   // µSv/h pro CPM (gerätespezifisch)
static const double DEFAULT_USVH   = 0.0;      // Fallback, wenn noch kein Wert vorliegt
static const int   DECIMALS        = 6;        // Nachkommastellen
/* Erwartete Formate:
   - Plaintext: "USVH=0.23" oder "CPM=123.4"
   - CSV: "123.4,0.23" => cpm,usv_h
   - JSON: {"cpm":123.4,"usv_h":0.23} */
/* ===================== ENDE KONFIGURATION ==================== */

static volatile sig_atomic_t g_stop = 0;
static void on_sigint(int sig) { (void)sig; g_stop = 1; }

/* Parser */
static int parse_plain(const char *s, double *usvh, double *cpm) {
    int found = 0;
    const char *p_usv = strstr(s, "USVH=");
    const char *p_cpm = strstr(s, "CPM=");
    if (p_usv) { *usvh = strtod(p_usv + 5, NULL); found = 1; }
    if (p_cpm) { *cpm  = strtod(p_cpm + 4, NULL); found = 1; }
    return found;
}
static int parse_csv(char *s, double *usvh, double *cpm) {
    char *comma = strchr(s, ',');
    if (!comma) return 0;
    *comma = '\0';
    *cpm  = strtod(s, NULL);
    *usvh = strtod(comma + 1, NULL);
    return 1;
}
static double extract_json_number(const char *json, const char *key) {
    char pattern[64];
    snprintf(pattern, sizeof(pattern), "\"%s\":", key);
    const char *p = strstr(json, pattern);
    if (!p) return NAN;
    p += strlen(pattern);
    while (*p == ' ' || *p == '\t') p++;
    return strtod(p, NULL);
}
static int parse_json(const char *s, double *usvh, double *cpm) {
    int found = 0;
    double v_usv = extract_json_number(s, "usv_h");
    double v_cpm = extract_json_number(s, "cpm");
    if (!isnan(v_usv)) { *usvh = v_usv; found = 1; }
    if (!isnan(v_cpm)) { *cpm  = v_cpm; found = 1; }
    return found;
}

static void print_value(double v) {
    char fmt[16];
    snprintf(fmt, sizeof(fmt), "%%.%df\n", DECIMALS);
    printf(fmt, v);
    fflush(stdout);
}

int main(void) {
    signal(SIGINT, on_sigint);

    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) { perror("socket"); return 1; }

    int yes = 1;
    setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family      = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port        = htons(UDP_PORT);

    if (bind(sock, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        perror("bind"); close(sock); return 1;
    }

    double last_usvh = NAN;  // letzter bekannter Wert
    while (!g_stop) {
        fd_set rfds;
        FD_ZERO(&rfds);
        FD_SET(sock, &rfds);
        struct timeval tv;
        tv.tv_sec  = TICK_MS / 1000;
        tv.tv_usec = (TICK_MS % 1000) * 1000;

        int rv = select(sock + 1, &rfds, NULL, NULL, &tv);
        if (rv < 0) {
            if (errno == EINTR) continue;
            perror("select"); break;
        }

        if (rv > 0 && FD_ISSET(sock, &rfds)) {
            char buf[4096];
            struct sockaddr_in src;
            socklen_t slen = sizeof(src);
            ssize_t n = recvfrom(sock, buf, sizeof(buf) - 1, 0,
                                 (struct sockaddr*)&src, &slen);
            if (n < 0) {
                if (errno == EINTR) continue;
                perror("recvfrom");
            } else {
                buf[n] = '\0';
                double usvh = NAN, cpm = NAN;
                int parsed = 0;

                parsed = parse_plain(buf, &usvh, &cpm);
                if (!parsed) {
                    char tmp[4096]; strncpy(tmp, buf, sizeof(tmp)); tmp[sizeof(tmp)-1] = '\0';
                    parsed = parse_csv(tmp, &usvh, &cpm);
                }
                if (!parsed) parsed = parse_json(buf, &usvh, &cpm);

                if (!isnan(usvh)) {
                    last_usvh = usvh;
                } else if (!isnan(cpm)) {
                    last_usvh = cpm * CPM_TO_USVH;
                }
            }
        }

        // Kontinuierliche Ausgabe: immer drucken
        double out = isnan(last_usvh) ? DEFAULT_USVH : last_usvh;
        print_value(out);
    }

    close(sock);
    return 0;
}

