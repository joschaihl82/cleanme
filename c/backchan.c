/*
 x11_pcap_live.c
 Live libpcap capture + libX11 visualization with defaults:
   - interface: wlan0
   - width=1920, height=1080
   - htotal=2200, vtotal=1125
   - refresh=60.0 Hz

 Build: gcc -O2 -std=c11 -o x11_pcap_live x11_pcap_live.c -lpcap -lX11 -lm
 Usage: sudo ./x11_pcap_live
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

static inline uint64_t le64(const uint8_t *b) {
    return (uint64_t)b[0] | ((uint64_t)b[1]<<8) | ((uint64_t)b[2]<<16) | ((uint64_t)b[3]<<24)
         | ((uint64_t)b[4]<<32) | ((uint64_t)b[5]<<40) | ((uint64_t)b[6]<<48) | ((uint64_t)b[7]<<56);
}

static int extract_radiotap_tsft(const uint8_t *buf, int len, uint64_t *tsft_out, int *rt_len_out) {
    if (len < 8) return 0;
    uint16_t it_len = buf[2] | (buf[3]<<8);
    if (it_len > len || it_len < 8) return 0;
    uint32_t present = buf[4] | (buf[5]<<8) | (buf[6]<<16) | (buf[7]<<24);
    const uint8_t *cur = buf + 8;
    *rt_len_out = it_len;
    if (present & 0x1) {
        if (it_len < 16) return 0;
        *tsft_out = le64(cur);
        return 1;
    }
    return 0;
}

static int extract_beacon_timestamp(const uint8_t *frame, int len, uint64_t *ts_out) {
    if (len < 32) return 0;
    uint16_t fc = frame[0] | (frame[1]<<8);
    uint16_t type = (fc >> 2) & 0x3;
    uint16_t subtype = (fc >> 4) & 0xF;
    if (type != 0) return 0;
    if (!(subtype == 8 || subtype == 5)) return 0;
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
            if (!((bits >> bx) & 1ULL)) continue;
            int px = gx + x, py = gy + y;
            if (px < 0 || px >= W || py < 0 || py >= H) continue;
            int idx = py * W + px;
            int v = acc[idx] + 32;
            acc[idx] = (uint8_t)(v > 255 ? 255 : v);
        }
    }
}

static void map_time_to_xy(uint64_t ts_us, double refresh,
                           int Hdisp, int Vdisp, int Htotal, int Vtotal,
                           int *outx, int *outy) {
    double t_s = (double)ts_us * 1e-6;
    double frame_period = 1.0 / refresh;
    double t_mod = fmod(t_s, frame_period);
    double s = t_mod / frame_period;
    double scan_y_total = s * (double)Vtotal;
    double scan_line = floor(scan_y_total);
    double frac_h = scan_y_total - scan_line;
    int Ytotal = (int)scan_line;
    double y_norm = (double)Ytotal / (double)Vtotal;
    int y_active = (int)round(y_norm * Vdisp);
    int x_active = (int)round(frac_h * (double)Hdisp);
    if (x_active < 0) x_active = 0; if (x_active >= Hdisp) x_active = Hdisp-1;
    if (y_active < 0) y_active = 0; if (y_active >= Vdisp) y_active = Vdisp-1;
    *outx = x_active; *outy = y_active;
}

static void blit_to_x11(Display *dpy, Window win, GC gc, uint8_t *acc, int W, int H) {
    XImage *img = XCreateImage(dpy, DefaultVisual(dpy, DefaultScreen(dpy)),
                               24, ZPixmap, 0, NULL, W, H, 32, 0);
    if (!img) return;
    size_t bytes = (size_t)W * H * 4;
    img->data = (char*)malloc(bytes);
    if (!img->data) { XDestroyImage(img); return; }
    for (int y = 0; y < H; ++y) {
        for (int x = 0; x < W; ++x) {
            uint8_t v = acc[y*W + x];
            unsigned long pixel = (v<<16)|(v<<8)|v;
            XPutPixel(img, x, y, pixel);
        }
    }
    XPutImage(dpy, win, gc, img, 0, 0, 0, 0, W, H);
    XFlush(dpy);
    XDestroyImage(img);
}

int main(void) {
    const char *iface = "wlan0";
    int W=1920,H=1080,Htotal=2200,Vtotal=1125; double refresh=60.0;

    Display *dpy = XOpenDisplay(NULL);
    if (!dpy) { fprintf(stderr,"XOpenDisplay failed\n"); return 1; }
    int screen = DefaultScreen(dpy);
    Window root = RootWindow(dpy, screen);
    Window win = XCreateSimpleWindow(dpy, root, 50,50,W,H,1,BlackPixel(dpy,screen),WhitePixel(dpy,screen));
    XStoreName(dpy, win, "Live Packet Timestamp Visualization");
    XSelectInput(dpy, win, ExposureMask|KeyPressMask|StructureNotifyMask);
    XMapWindow(dpy, win);
    GC gc = XCreateGC(dpy, win, 0, NULL);

    char errbuf[PCAP_ERRBUF_SIZE];
    pcap_t *pc = pcap_open_live(iface, 65535, 1, 10, errbuf);
    if (!pc) { fprintf(stderr,"pcap_open_live failed: %s\n", errbuf); return 1; }

    uint8_t *acc = calloc((size_t)W*H,1);
    if (!acc) { fprintf(stderr,"alloc failed\n"); pcap_close(pc); return 1; }

    signal(SIGINT,on_sigint);

    while (running) {
        while (XPending(dpy)) {
            XEvent ev; XNextEvent(dpy,&ev);
            if (ev.type==KeyPress) running=0;
        }
        struct pcap_pkthdr hdr; const u_char *pkt=pcap_next(pc,&hdr);
        if (pkt) {
            int caplen=hdr.caplen; uint64_t tsft=0; int got_ts=0,rt_len=0;
            if (caplen>=8) got_ts=extract_radiotap_tsft(pkt,caplen,&tsft,&rt_len);
            if (!got_ts) {
                const uint8_t *frame=pkt; int flen=caplen;
                if (caplen>=4) {
                    uint16_t rtlen_guess=pkt[2]|(pkt[3]<<8);
                    if (rtlen_guess>0 && rtlen_guess<caplen) {
                        frame=pkt+rtlen_guess; flen=caplen-rtlen_guess;
                    }
                    if (extract_beacon_timestamp(frame, flen, &tsft)) {
                        got_ts = 1;
                    }
                }
            }
            /* If still no timestamp, fall back to capture time */
            if (!got_ts) {
                tsft = (uint64_t)hdr.ts.tv_sec * 1000000ULL +
                       (uint64_t)hdr.ts.tv_usec;
            }

            /* Map timestamp to screen coordinates and draw glyph */
            int x, y;
            map_time_to_xy(tsft, refresh, W, H, Htotal, Vtotal, &x, &y);
            draw_glyph(acc, W, H, x, y, tsft);

            /* Periodically update the window */
            static time_t last = 0;
            time_t now = time(NULL);
            if (now != last) {
                blit_to_x11(dpy, win, gc, acc, W, H);
                last = now;
            }
        } else {
            /* No packet available right now, sleep briefly */
            usleep(2000);
        }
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

