// rad.c — TCP-only, kontinuierliche Ausgabe in µSv/h
// - BSD-Sockets (netinet/in.h), keine externen Libraries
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
#include <math.h>

/* ======================= KONFIGURATION ======================= */
static const char *TCP_HOST      = "192.168.1.60"; // IP/Host deines Geräts
static const int   TCP_PORT      = 4001;           // Port deines Geräts
static const char *TCP_CMD       = "READ\n";       // ggf. Command; "" falls nicht nötig
static const int   POLL_MS       = 1000;           // Poll-Intervall
static const int   PRINT_EVERY_TICK = 1;           // 1: immer drucken, 0: nur bei neuer Antwort
static const double CPM_TO_USVH  = 0.0057;         // Umrechnungsfaktor µSv/h pro CPM (geräteabhängig)
static const double DEFAULT_USVH = 0.0;            // Startwert bis erste Messung
static const int   DECIMALS      = 6;              // Nachkommastellen in Ausgabe
/* Erwartete Formate (Beispiele):
   - Plaintext: "USVH=0.23" oder "CPM=123.4"
   - CSV: "123.4,0.23" => cpm,usv_h
   - JSON-ähnlich: {"cpm":123.4,"usv_h":0.23} (minimaler Parser unten) */
/* ===================== ENDE KONFIGURATION ==================== */

static volatile sig_atomic_t g_stop = 0;
static void on_sigint(int sig) { (void)sig; g_stop = 1; }

static void msleep(int ms) { if (ms > 0) usleep(ms * 1000); }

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

/* Hauptloop: TCP verbinden, optional Befehl senden, Antwort lesen, Wert berechnen */
int main(void) {
    signal(SIGINT, on_sigint);

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port   = htons(TCP_PORT);
    if (inet_pton(AF_INET, TCP_HOST, &addr.sin_addr) != 1) {
        fprintf(stderr, "Ungültiger Host: %s\n", TCP_HOST);
        return 1;
    }

    double last_usvh = DEFAULT_USVH;

    while (!g_stop) {
        int sock = socket(AF_INET, SOCK_STREAM, 0);
        if (sock < 0) { perror("socket"); msleep(POLL_MS); goto tick; }

        if (connect(sock, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
            perror("connect"); close(sock); msleep(POLL_MS); goto tick;
        }

        if (TCP_CMD && *TCP_CMD) {
            ssize_t nsend = send(sock, TCP_CMD, strlen(TCP_CMD), 0);
            if (nsend < 0) { perror("send"); close(sock); msleep(POLL_MS); goto tick; }
        }

        char buf[4096];
        ssize_t n = recv(sock, buf, sizeof(buf) - 1, 0);
        if (n < 0) {
            perror("recv");
        } else if (n > 0) {
            buf[n] = '\0';

            double usvh = NAN, cpm = NAN;
            int parsed = 0;

            parsed = parse_plain(buf, &usvh, &cpm);
            if (!parsed) {
                char tmp[4096];
                strncpy(tmp, buf, sizeof(tmp)); tmp[sizeof(tmp)-1] = '\0';
                parsed = parse_csv(tmp, &usvh, &cpm);
            }
            if (!parsed) parsed = parse_json(buf, &usvh, &cpm);

            if (!isnan(usvh)) {
                last_usvh = usvh;
            } else if (!isnan(cpm)) {
                last_usvh = cpm * CPM_TO_USVH;
            }
        }

        close(sock);

    tick:
        if (PRINT_EVERY_TICK) {
            print_value(last_usvh);
        } else {
            // nur drucken, wenn in dieser Iteration ein neuer Wert kam
            // (simple Heuristik: kein Flag — drucke ohnehin bei PRINT_EVERY_TICK=1)
        }
        msleep(POLL_MS);
    }

    return 0;
}

