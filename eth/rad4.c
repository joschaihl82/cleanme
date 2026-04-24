// rad.c — direkte Messung aus Ethernet-Frames (AF_PACKET), automatische Interface-Wahl
// - Wählt erste aktive NIC (UP, nicht Loopback) via getifaddrs
// - Filtert nach konfiguriertem EtherType und parst Text-Payload
// - Ausgabe nur µSv/h, kontinuierlich bei jedem Tick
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
#include <ifaddrs.h>
#include <netinet/in.h>
#include <netinet/ether.h>
#include <linux/if_packet.h>
#include <netinet/if_ether.h>
#include <arpa/inet.h>

/* ======================= KONFIGURATION ======================= */
// EtherType des Geräts (Big-Endian im Frame). Beispiel: eigener Typ 0x88B5
static const uint16_t ETYPE_BE      = 0x88B5;
// Ausgabe-Takt (auch ohne neue Frames)
static const int      TICK_MS       = 200;
// Umrechnung CPM -> µSv/h (geräteabhängig)
static const double   CPM_TO_USVH   = 0.0057;
// Start-/Format-Parameter
static const double   DEFAULT_USVH  = 0.0;
static const int      DECIMALS      = 6;
/*
Erwartete Payload-Formate hinter dem Ethernet-Header (ohne VLAN):
- "USVH=0.23" oder "CPM=123.4"
- CSV "123.4,0.23" => cpm,usv_h
- JSON-ähnlich {"cpm":123.4,"usv_h":0.23}
Für binäre Payloads bitte Struktur/Offsets liefern und Parser anpassen.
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

/* Erste aktive (UP/RUNNING), nicht-Loopback NIC mit AF_PACKET finden */
static int find_first_interface(char *out_name, size_t out_len, int *out_ifindex) {
    struct ifaddrs *ifas = NULL;
    if (getifaddrs(&ifas) != 0) return -1;

    int result = -1;
    for (struct ifaddrs *ifa = ifas; ifa; ifa = ifa->ifa_next) {
        if (!ifa->ifa_name || !ifa->ifa_addr) continue;
        if (!(ifa->ifa_flags & IFF_UP)) continue;
        if (ifa->ifa_flags & IFF_LOOPBACK) continue;
        if (ifa->ifa_addr->sa_family != AF_PACKET) continue;

        // Name übernehmen
        strncpy(out_name, ifa->ifa_name, out_len - 1);
        out_name[out_len - 1] = '\0';

        // ifindex via ioctl holen
        int sock_tmp = socket(AF_INET, SOCK_DGRAM, 0);
        if (sock_tmp < 0) break;
        struct ifreq ifr;
        memset(&ifr, 0, sizeof(ifr));
        strncpy(ifr.ifr_name, out_name, IFNAMSIZ - 1);
        if (ioctl(sock_tmp, SIOCGIFINDEX, &ifr) == 0) {
            *out_ifindex = ifr.ifr_ifindex;
            result = 0;
            close(sock_tmp);
            break;
        }
        close(sock_tmp);
    }

    freeifaddrs(ifas);
    return result;
}

int main(void) {
    signal(SIGINT, on_sigint);

    char ifname[IFNAMSIZ] = {0};
    int ifindex = -1;
    if (find_first_interface(ifname, sizeof(ifname), &ifindex) != 0) {
        fprintf(stderr, "Keine geeignete Netzwerkschnittstelle gefunden (UP, nicht Loopback).\n");
        return 1;
    }

    int sock = socket(AF_PACKET, SOCK_RAW, htons(ETH_P_ALL));
    if (sock < 0) { perror("socket(AF_PACKET)"); return 1; }

    struct sockaddr_ll sll;
    memset(&sll, 0, sizeof(sll));
    sll.sll_family   = AF_PACKET;
    sll.sll_protocol = htons(ETH_P_ALL);
    sll.sll_ifindex  = ifindex;

    if (bind(sock, (struct sockaddr*)&sll, sizeof(sll)) < 0) {
        perror("bind(AF_PACKET)"); close(sock); return 1;
    }

    // Optional Promisc:
    // struct packet_mreq mreq = {0};
    // mreq.mr_ifindex = ifindex; mreq.mr_type = PACKET_MR_PROMISC;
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

            // Nur konfigurierten EtherType akzeptieren
            if (etype != ETYPE_BE) goto tick;

            const unsigned char *payload = frame + sizeof(struct ether_header);
            size_t payload_len = (size_t)n - sizeof(struct ether_header);
            if (payload_len == 0) goto tick;

            double usvh = NAN, cpm = NAN;
            int parsed = 0;
            parsed = parse_plain((const char*)payload, payload_len, &usvh, &cpm);
            if (!parsed) parsed = parse_csv((const char*)payload, payload_len, &usvh, &cpm);
            if (!parsed) parsed = parse_json((const char*)payload, payload_len, &usvh, &cpm);

            if (!isnan(usvh))      last_usvh = usvh;
            else if (!isnan(cpm))  last_usvh = cpm * CPM_TO_USVH;
        }

    tick:
        print_value(last_usvh);
    }

    close(sock);
    return 0;
}

