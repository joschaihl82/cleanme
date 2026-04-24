// rad.c — direkte Messung aus Ethernet-Frames (kein UDP/TCP), Ausgabe nur µSv/h
// Linux AF_PACKET / RAW; nutzt netinet/if_ether und linux/if_packet
// Kompilieren: gcc rad.c -o rad
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <signal.h>
#include <math.h>

#include <sys/socket.h>
#include <sys/ioctl.h>
#include <sys/time.h>
#include <net/if.h>
#include <netinet/in.h>
#include <netinet/ether.h>
#include <linux/if_packet.h>
#include <netinet/if_ether.h>   // ETH_P_* und struct ether_header
#include <arpa/inet.h>

/* ======================= KONFIGURATION ======================= */
// Interface und EtherType deines Geräts
static const char *IFACE_NAME    = "eth0";
static const uint16_t ETYPE_BE   = 0x88B5;  // Beispiel: eigener EtherType (Big-Endian im Frame)
// Ausgabe-Takt (auch ohne neue Frames)
static const int   TICK_MS       = 200;
// Umrechnung CPM -> µSv/h (geräteabhängig, hier Beispielwert)
static const double CPM_TO_USVH  = 0.0057;
// Start-/Format-Parameter
static const double DEFAULT_USVH = 0.0;
static const int   DECIMALS      = 6;

/*
Erwartete Payload-Formate hinter dem Ethernet-Header (ohne VLAN):
- Plaintext: "USVH=0.23" oder "CPM=123.4"
- CSV: "123.4,0.23" => cpm,usv_h
- JSON-ähnlich: {"cpm":123.4,"usv_h":0.23}
Passe bei Bedarf die Parser unten an das echte Geräteformat an.
*/
/* ===================== ENDE KONFIGURATION ==================== */

static volatile sig_atomic_t g_stop = 0;
static void on_sigint(int sig) { (void)sig; g_stop = 1; }

static void print_value(double v) {
    char fmt[16];
    snprintf(fmt, sizeof(fmt), "%%.%df\n", DECIMALS);
    printf(fmt, v);
    fflush(stdout);
}

/* Parser */
static int parse_plain(const char *s, size_t len, double *usvh, double *cpm) {
    int found = 0;
    // sichere Suche in begrenztem Buffer
    char *buf = (char*)malloc(len + 1);
    if (!buf) return 0;
    memcpy(buf, s, len); buf[len] = '\0';
    char *p_usv = strstr(buf, "USVH=");
    char *p_cpm = strstr(buf, "CPM=");
    if (p_usv) { *usvh = strtod(p_usv + 5, NULL); found = 1; }
    if (p_cpm) { *cpm  = strtod(p_cpm + 4, NULL); found = 1; }
    free(buf);
    return found;
}
static int parse_csv(const char *s, size_t len, double *usvh, double *cpm) {
    char *buf = (char*)malloc(len + 1);
    if (!buf) return 0;
    memcpy(buf, s, len); buf[len] = '\0';
    char *comma = strchr(buf, ',');
    if (!comma) { free(buf); return 0; }
    *comma = '\0';
    *cpm  = strtod(buf, NULL);
    *usvh = strtod(comma + 1, NULL);
    free(buf);
    return 1;
}
static double extract_json_number(const char *s, size_t len, const char *key) {
    char *buf = (char*)malloc(len + 1);
    if (!buf) return NAN;
    memcpy(buf, s, len); buf[len] = '\0';
    char pattern[64];
    snprintf(pattern, sizeof(pattern), "\"%s\":", key);
    char *p = strstr(buf, pattern);
    double v = NAN;
    if (p) {
        p += strlen(pattern);
        while (*p == ' ' || *p == '\t') p++;
        v = strtod(p, NULL);
    }
    free(buf);
    return v;
}
static int parse_json(const char *s, size_t len, double *usvh, double *cpm) {
    int found = 0;
    double v_usv = extract_json_number(s, len, "usv_h");
    double v_cpm = extract_json_number(s, len, "cpm");
    if (!isnan(v_usv)) { *usvh = v_usv; found = 1; }
    if (!isnan(v_cpm)) { *cpm  = v_cpm; found = 1; }
    return found;
}

/* Hilfsfunktion: Interface-Index holen */
static int get_ifindex(int sock, const char *ifname) {
    struct ifreq ifr;
    memset(&ifr, 0, sizeof(ifr));
    strncpy(ifr.ifr_name, ifname, IFNAMSIZ - 1);
    if (ioctl(sock, SIOCGIFINDEX, &ifr) < 0) return -1;
    return ifr.ifr_ifindex;
}

/* Optional: BPF-ähnlicher Filter via sockaddr_ll/etype + select-Loop */
int main(void) {
    signal(SIGINT, on_sigint);

    int sock = socket(AF_PACKET, SOCK_RAW, htons(ETH_P_ALL));
    if (sock < 0) { perror("socket(AF_PACKET)"); return 1; }

    // Interface binden
    int ifindex = get_ifindex(sock, IFACE_NAME);
    if (ifindex < 0) { perror("SIOCGIFINDEX"); close(sock); return 1; }

    struct sockaddr_ll sll;
    memset(&sll, 0, sizeof(sll));
    sll.sll_family   = AF_PACKET;
    sll.sll_protocol = htons(ETH_P_ALL);
    sll.sll_ifindex  = ifindex;

    if (bind(sock, (struct sockaddr*)&sll, sizeof(sll)) < 0) {
        perror("bind(AF_PACKET)"); close(sock); return 1;
    }

    // Promisc ist optional — hier nicht gesetzt, wenn nötig:
    // struct packet_mreq mreq = { .mr_ifindex = ifindex, .mr_type = PACKET_MR_PROMISC };
    // setsockopt(sock, SOL_PACKET, PACKET_ADD_MEMBERSHIP, &mreq, sizeof(mreq));

    double last_usvh = DEFAULT_USVH;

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
            unsigned char frame[65536];
            ssize_t n = recv(sock, frame, sizeof(frame), 0);
            if (n < 0) {
                if (errno == EINTR) continue;
                perror("recv"); break;
            }
            if ((size_t)n < sizeof(struct ether_header)) goto tick;

            struct ether_header *eth = (struct ether_header*)frame;
            uint16_t etype = ntohs(eth->ether_type);

            // Nur konfigurierten EtherType annehmen (kein VLAN-Parsing hier)
            if (etype != ETYPE_BE) goto tick;

            const unsigned char *payload = frame + sizeof(struct ether_header);
            size_t payload_len = (size_t)n - sizeof(struct ether_header);
            if (payload_len == 0) goto tick;

            // Parser-Kaskade: Plain -> CSV -> JSON
            double usvh = NAN, cpm = NAN;
            int parsed = 0;

            parsed = parse_plain((const char*)payload, payload_len, &usvh, &cpm);
            if (!parsed) parsed = parse_csv((const char*)payload, payload_len, &usvh, &cpm);
            if (!parsed) parsed = parse_json((const char*)payload, payload_len, &usvh, &cpm);

            if (!isnan(usvh)) {
                last_usvh = usvh;
            } else if (!isnan(cpm)) {
                last_usvh = cpm * CPM_TO_USVH;
            }
        }

    tick:
        print_value(last_usvh);
    }

    close(sock);
    return 0;
}

