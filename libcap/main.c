/*
 * capwatch.c – Live packet observer with ncurses
 * Single-file, auditable, hands-free UI
 *
 * Build:
 *   gcc -O2 -Wall -Wextra -pedantic capwatch.c -o capwatch -lncurses
 * Run:
 *   sudo ./capwatch wlan0
 *
 * Notes:
 *   - Requires root to open AF_PACKET raw socket.
 *   - ncurses is used only for UI; network path is direct.
 */

#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <ctype.h>
#include <time.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <sys/select.h>
#include <net/if.h>
#include <netinet/in.h>
#include <netpacket/packet.h>
#include <net/ethernet.h>   /* ETH_P_* */
#include <arpa/inet.h>
#include <sys/time.h>
#include <ncurses.h>

/* --- Minimal capture API --- */
struct cap_pkthdr {
    struct timeval ts;
    uint32_t caplen;
    uint32_t len;
};

typedef struct {
    int fd;
    char ifname[IFNAMSIZ];
    int breakloop;
} cap_t;

static cap_t *cap_open(const char *iface) {
    cap_t *h = calloc(1, sizeof(cap_t));
    if (!h) return NULL;

    int fd = socket(AF_PACKET, SOCK_RAW, htons(ETH_P_ALL));
    if (fd < 0) { free(h); return NULL; }

    struct ifreq ifr;
    memset(&ifr, 0, sizeof(ifr));
    strncpy(ifr.ifr_name, iface, IFNAMSIZ - 1);
    if (ioctl(fd, SIOCGIFINDEX, &ifr) < 0) { close(fd); free(h); return NULL; }

    struct sockaddr_ll sll = {0};
    sll.sll_family   = AF_PACKET;
    sll.sll_protocol = htons(ETH_P_ALL);
    sll.sll_ifindex  = ifr.ifr_ifindex;

    if (bind(fd, (struct sockaddr*)&sll, sizeof(sll)) < 0) { close(fd); free(h); return NULL; }

    h->fd = fd;
    strncpy(h->ifname, iface, IFNAMSIZ - 1);
    return h;
}

static int cap_next(cap_t *h, struct cap_pkthdr *hdr, uint8_t *buf, size_t buflen) {
    if (!h || h->breakloop) return -1;
    ssize_t n = recv(h->fd, buf, buflen, 0);
    if (n < 0) return -1;
    gettimeofday(&hdr->ts, NULL);
    hdr->caplen = (uint32_t)n;
    hdr->len    = (uint32_t)n;
    return (int)n;
}

static int cap_fd(cap_t *h) { return h ? h->fd : -1; }
static void cap_close(cap_t *h) { if (!h) return; if (h->fd >= 0) close(h->fd); free(h); }

/* --- Packet parsing --- */
typedef struct {
    uint64_t seq;
    struct timeval ts;
    uint32_t len;
    char eth_src[18], eth_dst[18];
    char net_src[46], net_dst[46]; /* IPv4 or IPv6 string */
    char proto[8];                 /* "ARP", "IP4", "IP6" */
    char l4[8];                    /* "TCP", "UDP" or "" */
    uint16_t sport, dport;         /* TCP/UDP ports */
    int fade;                      /* UI fading age counter */
} row_t;

/* IPv4: ip header fields */
static void parse_packet(const uint8_t *buf, int len, row_t *r) {
    memset(r, 0, sizeof(*r));
    r->len = (uint32_t)len;

    if (len < (int)sizeof(struct ether_header)) {
        snprintf(r->proto, sizeof(r->proto), "ETH");
        return;
    }
    const struct ether_header *eth = (const struct ether_header*)buf;
    snprintf(r->eth_src, sizeof(r->eth_src), "%02x:%02x:%02x:%02x:%02x:%02x",
             eth->ether_shost[0], eth->ether_shost[1], eth->ether_shost[2],
             eth->ether_shost[3], eth->ether_shost[4], eth->ether_shost[5]);
    snprintf(r->eth_dst, sizeof(r->eth_dst), "%02x:%02x:%02x:%02x:%02x:%02x",
             eth->ether_dhost[0], eth->ether_dhost[1], eth->ether_dhost[2],
             eth->ether_dhost[3], eth->ether_dhost[4], eth->ether_dhost[5]);
    uint16_t type = ntohs(eth->ether_type);

    if (type == ETH_P_ARP) {
        snprintf(r->proto, sizeof(r->proto), "ARP");
        return;
    }
    const uint8_t *p = buf + sizeof(struct ether_header);
    int plen = len - (int)sizeof(struct ether_header);

    if (type == ETH_P_IP && plen >= 20) {
        snprintf(r->proto, sizeof(r->proto), "IP4");
        char saddr[INET_ADDRSTRLEN], daddr[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, p + 12, saddr, sizeof(saddr));
        inet_ntop(AF_INET, p + 16, daddr, sizeof(daddr));
        snprintf(r->net_src, sizeof(r->net_src), "%s", saddr);
        snprintf(r->net_dst, sizeof(r->net_dst), "%s", daddr);
        uint8_t ihl = (p[0] & 0x0F) * 4;
        if (plen < ihl) return;
        uint8_t proto = p[9];
        const uint8_t *l4p = p + ihl;
        int l4len = plen - ihl;

        if (proto == IPPROTO_TCP && l4len >= 20) {
            snprintf(r->l4, sizeof(r->l4), "TCP");
            r->sport = ntohs(*(const uint16_t*)(l4p));
            r->dport = ntohs(*(const uint16_t*)(l4p + 2));
        } else if (proto == IPPROTO_UDP && l4len >= 8) {
            snprintf(r->l4, sizeof(r->l4), "UDP");
            r->sport = ntohs(*(const uint16_t*)(l4p));
            r->dport = ntohs(*(const uint16_t*)(l4p + 2));
        }
    } else if (type == ETH_P_IPV6 && plen >= 40) {
        snprintf(r->proto, sizeof(r->proto), "IP6");
        char saddr[INET6_ADDRSTRLEN], daddr[INET6_ADDRSTRLEN];
        inet_ntop(AF_INET6, p + 8, saddr, sizeof(saddr));   /* src starts at byte 8 */
        inet_ntop(AF_INET6, p + 24, daddr, sizeof(daddr));  /* dst starts at byte 24 */
        snprintf(r->net_src, sizeof(r->net_src), "%s", saddr);
        snprintf(r->net_dst, sizeof(r->net_dst), "%s", daddr);
        uint8_t next = p[6];
        const uint8_t *l4p = p + 40;
        int l4len = plen - 40;

        if (next == IPPROTO_TCP && l4len >= 20) {
            snprintf(r->l4, sizeof(r->l4), "TCP");
            r->sport = ntohs(*(const uint16_t*)(l4p));
            r->dport = ntohs(*(const uint16_t*)(l4p + 2));
        } else if (next == IPPROTO_UDP && l4len >= 8) {
            snprintf(r->l4, sizeof(r->l4), "UDP");
            r->sport = ntohs(*(const uint16_t*)(l4p));
            r->dport = ntohs(*(const uint16_t*)(l4p + 2));
        }
    } else {
        snprintf(r->proto, sizeof(r->proto), "ETH");
    }
}

/* --- UI helpers --- */
static void ui_init() {
    initscr();
    cbreak();
    noecho();
    nodelay(stdscr, TRUE);  /* non-blocking getch */
    curs_set(0);
    start_color();
    use_default_colors();
    init_pair(1, COLOR_WHITE,  -1);  /* normal */
    init_pair(2, COLOR_CYAN,   -1);  /* headers */
    init_pair(3, COLOR_GREEN,  -1);  /* proto */
    init_pair(4, COLOR_YELLOW, -1);  /* sizes */
    init_pair(5, COLOR_MAGENTA,-1);  /* src/dst */
    init_pair(6, COLOR_RED,    -1);  /* alerts */
    init_pair(7, COLOR_BLUE,   -1);  /* ports */
    init_pair(8, COLOR_BLACK,  -1);  /* fade baseline (if supported) */
}

static void draw_header(const char *ifname, double pps, double bps, int width) {
    attron(COLOR_PAIR(2));
    mvhline(0, 0, ' ', width);
    mvprintw(0, 2, "capwatch  •  iface=%s  •  rate: %.0f pps  %.1f kbps", ifname, pps, bps / 1000.0);
    attroff(COLOR_PAIR(2));

    /* animated pulse bar */
    static int t = 0; t = (t + 1) % width;
    int barY = 1;
    mvhline(barY, 0, ' ', width);
    for (int i = 0; i < width; i++) {
        int c = (i == t) ? '*' : '-';
        attron(COLOR_PAIR(3));
        mvaddch(barY, i, c);
        attroff(COLOR_PAIR(3));
    }
}

static void draw_columns() {
    int y = 2;
    attron(COLOR_PAIR(2));
    mvprintw(y, 0,  "SEQ   TIME            LEN  PROTO L4   SRC -> DST (MAC)");
    mvprintw(y+1,0, "           NET SRC:PORT -> NET DST:PORT");
    attroff(COLOR_PAIR(2));
}

/* sparkline for sizes */
static void draw_sparkline(int rowY, int colX, const uint32_t *vals, int n, uint32_t maxv) {
    static const char bars[] = "▁▂▃▄▅▆▇█";
    int levels = (int)strlen(bars) - 1;
    for (int i = 0; i < n; i++) {
        double r = maxv ? (double)vals[i] / (double)maxv : 0.0;
        int idx = (int)(r * levels + 0.5);
        if (idx < 0) idx = 0; if (idx > levels) idx = levels;
        attron(COLOR_PAIR(4));
        mvaddch(rowY, colX + i, bars[idx]);
        attroff(COLOR_PAIR(4));
    }
}

/* --- Main --- */
int main(int argc, char **argv) {
    const char *iface = (argc >= 2 ? argv[1] : "wlan0");
    cap_t *h = cap_open(iface);
    if (!h) { perror("cap_open"); return 1; }

    ui_init();

    const int MAX_ROWS = 64;           /* ring buffer of recent packets */
    row_t rows[MAX_ROWS];
    memset(rows, 0, sizeof(rows));
    uint32_t sizes[MAX_ROWS]; memset(sizes, 0, sizeof(sizes));
    uint64_t seq = 0;
    uint64_t byte_accum = 0;
    uint64_t pkt_accum  = 0;
    struct timeval rate_last = {0};

    gettimeofday(&rate_last, NULL);

    uint8_t buf[4096];
    struct cap_pkthdr hdr;

    while (1) {
        /* wait with select to avoid blocking UI */
        fd_set rfds; FD_ZERO(&rfds); FD_SET(cap_fd(h), &rfds);
        struct timeval tv = {0, 100000}; /* 100 ms */
        int rdy = select(cap_fd(h) + 1, &rfds, NULL, NULL, &tv);

        int got = 0;
        if (rdy > 0 && FD_ISSET(cap_fd(h), &rfds)) {
            int n = cap_next(h, &hdr, buf, sizeof(buf));
            if (n > 0) {
                row_t r;
                parse_packet(buf, n, &r);
                r.seq = ++seq;
                r.ts = hdr.ts;
                r.fade = 0;

                /* push into ring (front) */
                memmove(rows + 1, rows, sizeof(rows[0]) * (MAX_ROWS - 1));
                rows[0] = r;

                memmove(sizes + 1, sizes, sizeof(sizes[0]) * (MAX_ROWS - 1));
                sizes[0] = r.len;

                byte_accum += r.len;
                pkt_accum++;
                got = 1;
            }
        }

        /* compute rate every second */
        struct timeval now; gettimeofday(&now, NULL);
        double elapsed = (now.tv_sec - rate_last.tv_sec) + (now.tv_usec - rate_last.tv_usec) / 1e6;
        double pps = 0.0, bps = 0.0;
        if (elapsed >= 1.0) {
            pps = pkt_accum / elapsed;
            bps = (byte_accum * 8.0) / elapsed;
            pkt_accum = 0; byte_accum = 0;
            rate_last = now;
        }

        /* UI redraw */
        int width, height; getmaxyx(stdscr, height, width);
        erase();

        draw_header(h->ifname, pps, bps, width);
        draw_columns();

        int baseY = 4;
        int rows_to_show = height - baseY - 3;
        if (rows_to_show > MAX_ROWS) rows_to_show = MAX_ROWS;

        uint32_t maxv = 1500; /* typical MTU; aids sparkline scaling */
        int sparkY = height - 2;
        int sparkW = (width < MAX_ROWS ? width : MAX_ROWS);

        /* table content */
        for (int i = 0; i < rows_to_show; i++) {
            row_t *r = &rows[i];
            if (r->seq == 0) continue;

            int y = baseY + i;
            /* fade effect: older rows are dimmer */
            int fade_color = (i < 8) ? 1 : ((i < 24) ? 8 : 8);
#ifdef NCURSES_VERSION
            attron(COLOR_PAIR(fade_color));
#endif
            /* seq/time/len/proto/l4 */
            mvprintw(y, 0, "%5llu  %02ld:%02ld:%02ld.%03ld  %5u  ",
                     (unsigned long long)r->seq,
                     r->ts.tv_sec % 86400 / 3600,
                     r->ts.tv_sec % 3600 / 60,
                     r->ts.tv_sec % 60,
                     (long)(r->ts.tv_usec / 1000),
                     r->len);

            attron(COLOR_PAIR(3));
            mvprintw(y, 31, "%-4s", r->proto[0] ? r->proto : "-");
            attroff(COLOR_PAIR(3));

            attron(COLOR_PAIR(7));
            mvprintw(y, 36, "%-4s", r->l4[0] ? r->l4 : "-");
            attroff(COLOR_PAIR(7));

            /* MAC src -> dst */
            attron(COLOR_PAIR(5));
            mvprintw(y, 42, "%s -> %s", r->eth_src[0] ? r->eth_src : "--:--:--:--:--:--",
                                           r->eth_dst[0] ? r->eth_dst : "--:--:--:--:--:--");
            attroff(COLOR_PAIR(5));

            /* Net src/dst with ports on next line if space allows */
            if (y + 1 < height - 3) {
                attron(COLOR_PAIR(2));
                mvprintw(y + 1, 10, "%s%s%s -> %s%s%s",
                         r->net_src[0] ? r->net_src : "",
                         (r->l4[0] && r->sport) ? ":" : "",
                         (r->l4[0] && r->sport) ? (char[8]){0} : "",
                         r->net_dst[0] ? r->net_dst : "",
                         (r->l4[0] && r->dport) ? ":" : "",
                         (r->l4[0] && r->dport) ? (char[8]){0} : "");
                /* print ports separately to avoid temp buffer tricks */
                if (r->l4[0] && r->sport) mvprintw(y + 1, 10 + (int)strlen(r->net_src), ":%u", r->sport);
                if (r->l4[0] && r->dport) {
                    int x = 10 + (int)strlen(r->net_src);
                    if (r->l4[0] && r->sport) x += (int)snprintf(NULL, 0, ":%u", r->sport);
                    x += 5 + (int)strlen(r->net_dst); /* " -> " + dst */
                    mvprintw(y + 1, x, ":%u", r->dport);
                }
                attroff(COLOR_PAIR(2));
            }

#ifdef NCURSES_VERSION
            attroff(COLOR_PAIR(fade_color));
#endif
        }

        /* sparkline of recent sizes */
        attron(COLOR_PAIR(4));
        mvprintw(sparkY - 1, 2, "size sparkline");
        attroff(COLOR_PAIR(4));

        int sparkX = 2;
        int nvals = (sparkW - sparkX - 2);
        if (nvals > MAX_ROWS) nvals = MAX_ROWS;
        draw_sparkline(sparkY, sparkX, sizes, nvals, maxv);

        /* footer hint */
        attron(COLOR_PAIR(2));
        mvprintw(height - 1, 2, "live • no keys • ctrl+c to quit");
        attroff(COLOR_PAIR(2));

        /* gentle UI cadence */
        refresh();

        /* age fading */
        for (int i = 0; i < MAX_ROWS; i++) if (rows[i].seq) rows[i].fade++;

        /* small sleep if nothing arrived to keep animation smooth */
        if (!got) {
            struct timespec ts = {0, 50 * 1000 * 1000}; /* 50ms */
            nanosleep(&ts, NULL);
        }
    }

    cap_close(h);
    endwin();
    return 0;
}

