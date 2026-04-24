/*
 x11_pcap_visual.c
 Visualize packet-derived timestamps in an X11 window (libpcap + libX11).
 Lawful, benign visualization: maps timestamps to X,Y and renders 8x8 glyphs.

 Build: gcc -O2 -std=c11 -o x11_pcap_visual x11_pcap_visual.c -lpcap -lX11 -lm
 Usage: ./x11_pcap_visual capture.pcap [width height htotal vtotal refresh]
*/

#include <pcap.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <signal.h>
#include <math.h>
#include <unistd.h>
#include <time.h>

#define GLW 8
#define GLH 8

static volatile int running = 1;
static void on_sigint(int sig) { (void)sig; running = 0; }

static void usage(const char *p) {
    fprintf(stderr, "Usage: %s capture.pcap [width height htotal vtotal refresh]\n", p);
    exit(1);
}

static inline uint64_t le64(const uint8_t *b) {
    return (uint64_t)b[0] | ((uint64_t)b[1]<<8) | ((uint64_t)b[2]<<16) | ((uint64_t)b[3]<<24)
         | ((uint64_t)b[4]<<32)
| ((uint64_t)b[5]<<40) | ((uint64_t)b[6]<<48) | ((uint64_t)b[7]<<56);
}

/* Minimal Radiotap TSFT extractor: supports single present-word and TSFT at start. */
static int extract_radiotap_tsft(const uint8_t *buf, int len, uint64_t *tsft_out, int *rt_len_out) {
    if (len < 8) return 0;
    uint16_t it_len = buf[2] | (buf[3]<<8);
    if (it_len > len || it_len < 8) return 0;
    uint32_t present = buf[4] | (buf[5]<<8) | (buf[6]<<16) | (buf[7]<<24);
    const uint8_t *cur = buf + 8;
    int off = 8;

    /* Only handle single present-word (no extended flags) */
    if (present & 0x1) {
        if (it_len < off + 8) return 0;
        *tsft_out = le64(cur);
        *rt_len_out = it_len;
        return 1;
    }
    *rt_len_out = it_len;
    return 0;
}

/* Extract 802.11 Beacon/ProbeResponse timestamp (body fixed field, 8 bytes) */
static int extract_beacon_timestamp(const uint8_t *frame, int len, uint64_t *ts_out) {
    if (len < 24 + 8) return 0;
    uint16_t fc = frame[0] | (frame[1]<<8);
    uint16_t type = (fc >> 2) & 0x3;
    uint16_t subtype = (fc >> 4) & 0xF;
    if (type != 0) return 0; /* not management */
    if (!(subtype == 8 || subtype == 5)) return 0; /* Beacon or Probe Response */
    const uint8_t *body = frame + 24;
    *ts_out = le64(body);
    return 1;
}

static void draw_glyph(uint8_t *acc, int W, int H, int cx, int cy, uint64_t bits) {
    int gx = cx - GLW/2;
    int gy = cy - GLH/2;
    for (int y = 0; y < GLH; ++y) {
        for (int x = 0; x < GLW; ++x) {
            int bx = x + y*GLW;
            int on = (bits >> bx) & 1ULL;
            if (!on) continue;
            int px = gx + x;
            int py = gy + y;
            if (px < 0 || px >= W || py < 0 || py >= H) continue;
            int idx = py * W + px;
            int v = acc[idx] + 32;
            acc[idx] = (uint8_t)(v > 255 ? 255 : v);
        }
    }
}

/* Map microsecond timestamp to X,Y using modeline (active vs total approximated) */
static void map_time_to_xy(uint64_t ts_us, double refresh, int Hdisp, int Vdisp, int Htotal, int Vtotal, int *outx, int *outy) {
    double t_s = (double)ts_us * 1e-6;
    double frame_period = 1.0 / refresh;
    double t_mod = fmod(t_s, frame_period);
    if (t_mod < 0) t_mod += frame_period;
    double s = t_mod / frame_period;          /* 0..1 within a frame */
    double scan_y_total = s * (double)Vtotal; /* vertical phase */
    double scan_line = floor(scan_y_total);
    double frac_h = scan_y_total - scan_line;

    int Ytotal = (int)scan_line;
    double y_norm = (double)Ytotal / (double)Vtotal;
    int y_active = (int)round(y_norm * Vdisp);
    int x_active = (int)round(frac_h * (double)Hdisp);

    if (x_active < 0) x_active = 0; if (x_active >= Hdisp) x_active = Hdisp - 1;
    if (y_active < 0) y_active = 0; if (y_active >= Vdisp) y_active = Vdisp - 1;
    *outx = x_active; *outy = y_active;
}

static void blit_to_x11(Display *dpy, Window win, GC gc, uint8_t *acc, int W, int H) {
    /* Create 24-bit RGB image from acc (grayscale) */
    XImage *img = XCreateImage(dpy, DefaultVisual(dpy, DefaultScreen(dpy)),
                               24, ZPixmap, 0, NULL, W, H, 32, 0);
    if (!img) return;
    size_t bytes = (size_t)W * H * 4;
    img->data = (char*)malloc(bytes);
    if (!img->data) { XDestroyImage(img); return; }

    /* Pack as BGRA or native; for simplicity, write same channel to R,G,B */
    for (int y = 0; y < H; ++y) {
        for (int x = 0; x < W; ++x) {
            uint8_t v = acc[y*W + x];
            unsigned long pixel = (v << 16) | (v << 8) | v; /* 0x00RRGGBB */
            /* Write pixel into XImage */
            XPutPixel(img, x, y, pixel);
        }
    }

    XPutImage(dpy, win, gc, img, 0, 0, 0, 0, W, H);
    XFlush(dpy);
    XDestroyImage(img);
}

int main(int argc, char **argv) {
    if (argc < 2) usage(argv[0]);

    const char *pcap_file = argv[1];
    int W = 1920, H = 1080, Htotal = 2200, Vtotal = 1125;
    double refresh = 60.0;
    if (argc >= 6) {
        W = atoi(argv[2]);
        H = atoi(argv[3]);
        Htotal = atoi(argv[4]);
        Vtotal = atoi(argv[5]);
        if (argc >= 7) refresh = atof(argv[6]);
    }

    /* Open X11 window */
    Display *dpy = XOpenDisplay(NULL);
    if (!dpy) { fprintf(stderr, "XOpenDisplay failed\n"); return 1; }
    int screen = DefaultScreen(dpy);
    Window root = RootWindow(dpy, screen);
    Window win = XCreateSimpleWindow(dpy, root, 50, 50, W, H, 1, BlackPixel(dpy, screen), WhitePixel(dpy, screen));
    XStoreName(dpy, win, "Packet Timestamp Visualization");
    XSelectInput(dpy, win, ExposureMask | KeyPressMask | StructureNotifyMask);
    XMapWindow(dpy, win);
    GC gc = XCreateGC(dpy, win, 0, NULL);

    /* pcap offline open */
    char errbuf[PCAP_ERRBUF_SIZE];
    pcap_t *pc = pcap_open_offline(pcap_file, errbuf);
    if (!pc) {
        fprintf(stderr, "pcap_open_offline failed: %s\n", errbuf);
        XDestroyWindow(dpy, win); XCloseDisplay(dpy);
        return 1;
    }

    /* accumulator image */
    uint8_t *acc = (uint8_t*)calloc((size_t)W * H, 1);
    if (!acc) {
        fprintf(stderr, "alloc failed\n");
        pcap_close(pc);
        XDestroyWindow(dpy, win); XCloseDisplay(dpy);
        return 1;
    }

    signal(SIGINT, on_sigint);

    /* Event loop with periodic batch read from pcap */
    struct pcap_pkthdr *hdr;
    const uint8_t *pkt;
    int res;
    time_t last_blit = 0;

    while (running) {
        /* Handle X11 events (close on Escape or window close) */
        while (XPending(dpy)) {
            XEvent ev;
            XNextEvent(dpy, &ev);
            if (ev.type == KeyPress) {
                running = 0;
            } else if (ev.type == ClientMessage) {
                running = 0;
            }
        }

        /* Read a batch of packets */
        for (int i = 0; i < 1000 && (res = pcap_next_ex(pc, &hdr, &pkt)) >= 0; ++i) {
            if (res == 0) break; /* shouldn't happen for offline much */
            int caplen = hdr->caplen;
            uint64_t tsft = 0;
            int got_ts = 0;
            int rt_len = 0;

            /* Radiotap first */
            if (caplen >= 8) {
                got_ts = extract_radiotap_tsft(pkt, caplen, &tsft, &rt_len);
            }

            /* Beacon timestamp fallback */
            if (!got_ts) {
                const uint8_t *frame = pkt;
                int flen = caplen;
                if (caplen >= 4) {
                    uint16_t rtlen_guess = pkt[2] | (pkt[3] << 8);
                    if (rtlen_guess > 0 && rtlen_guess < caplen) {
                        frame = pkt + rtlen_guess;
                        flen = caplen - rtlen_guess;
                    }
                }
                if (extract_beacon_timestamp(frame, flen, &tsft)) {
                    got_ts = 1;
                }
            }

            if (!got_ts) continue;

            /* Assume microseconds; map to XY */
            int x, y;
            map_time_to_xy(tsft, refresh, W, H, Htotal, Vtotal, &x, &y);
            draw_glyph(acc, W, H, x, y, tsft);
        }

        /* Periodically blit to window */
        time_t now = time(NULL);
        if (now != last_blit) {
            blit_to_x11(dpy, win, gc, acc, W, H);
            last_blit = now;
        }

        /* Sleep a bit to avoid maxing CPU */
        usleep(10000);
        /* Stop if end of file */
        if (res == -2) break; /* EOF */
    }

    /* Final blit and cleanup */
    blit_to_x11(dpy, win, gc, acc, W, H);

    free(acc);
    pcap_close(pc);
    XFreeGC(dpy, gc);
    XDestroyWindow(dpy, win);
    XCloseDisplay(dpy);
    return 0;
}

