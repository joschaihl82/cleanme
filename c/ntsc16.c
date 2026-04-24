// overlay_amalgamated.c
// Amalgamated, safe, high-performance ringbuffer scanlines with optimizer and guards
// Compile: gcc -O3 -march=native -funroll-loops -pipe -o overlay_amalgamated overlay_amalgamated.c -lX11 -lXext -lXrender -lm
#define _GNU_SOURCE
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/extensions/XShm.h>
#include <X11/extensions/shape.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <math.h>
#include <signal.h>
#include <errno.h>

static volatile int running = 1;
static void onint(int) { (void)0; running = 0; }

/* find ARGB visual */
static int find_argb_visual(Display *dpy, XVisualInfo *out) {
    XVisualInfo tmpl; tmpl.screen = DefaultScreen(dpy);
    int n = 0;
    XVisualInfo *vis = XGetVisualInfo(dpy, VisualScreenMask, &tmpl, &n);
    if (!vis || n <= 0) { if (vis) XFree(vis); return 0; }
    for (int i = 0; i < n; ++i) {
        if (vis[i].depth == 32 &&
           (vis[i].visual->class == TrueColor || vis[i].visual->class == DirectColor)) {
            *out = vis[i]; XFree(vis); return 1;
        }
    }
    XFree(vis);
    return 0;
}

/* fast integer-ish HSV->RGB (0..255) */
static inline void hsv8_to_rgb8(uint8_t h, uint8_t s, uint8_t v, uint8_t *r, uint8_t *g, uint8_t *b) {
    if (s == 0) { *r = *g = *b = v; return; }
    uint8_t region = h / 43;
    uint8_t rem = (h - region * 43) * 6;
    uint16_t p = (uint16_t)((uint32_t)v * (255 - s) / 255);
    uint16_t q = (uint16_t)((uint32_t)v * (255 - ((uint32_t)s * rem / 255)) / 255);
    uint16_t t = (uint16_t)((uint32_t)v * (255 - ((uint32_t)s * (255 - rem) / 255)) / 255);
    switch (region) {
        case 0: *r = v; *g = t; *b = p; break;
        case 1: *r = q; *g = v; *b = p; break;
        case 2: *r = p; *g = v; *b = t; break;
        case 3: *r = p; *g = q; *b = v; break;
        case 4: *r = t; *g = p; *b = v; break;
        default: *r = v; *g = p; *b = q; break;
    }
}

/* clamp helpers */
static inline double clampd(double v, double a, double b) { if (v < a) return a; if (v > b) return b; return v; }
static inline int clampi(int v, int a, int b) { if (v < a) return a; if (v > b) return b; return v; }

/* Objective: numerical integral of perceived luminance across one scanline */
static double scanline_objective_sample(int W, double t, const double *P, int sample_count) {
    double hue_speed_d = clampd(P[0], 1e-8, 0.02);
    double sat_d      = clampd(P[1], 0.2, 1.0);
    double val_bias_d = clampd(P[2], 0.25, 1.8);
    double alpha_d    = clampd(P[3], 0.05, 0.99);

    double sum = 0.0;
    double dx = 1.0 / (double)(sample_count - 1);
    for (int i = 0; i < sample_count; ++i) {
        double nx = (double)i / (double)(sample_count - 1);
        double raw = nx + t * hue_speed_d;
        double huef = raw - floor(raw);
        uint8_t hue = (uint8_t)floor(huef * 255.0);
        uint8_t sat = (uint8_t)clampi((int)round(sat_d * 255.0), 0, 255);
        uint8_t val = (uint8_t)clampi((int)round(val_bias_d * 255.0), 0, 255);
        uint8_t r,g,b;
        hsv8_to_rgb8(hue, sat, val, &r, &g, &b);
        double lum = 0.2126 * r + 0.7152 * g + 0.0722 * b;
        lum *= (0.6 + 0.4 * alpha_d);
        if (i == 0 || i == sample_count-1) sum += 0.5 * lum; else sum += lum;
    }
    return sum * dx;
}

/* finite-difference gradient ascent on parameter vector P (4 dims) */
static void optimize_params(int W, double t, double *P, int max_iters) {
    const int dims = 4;
    double base_step[] = { 1e-4, 1e-3, 1e-3, 1e-3 };
    double lr[] = { 1e-2, 1e-2, 1e-2, 5e-3 };
    double minv[] = { 1e-5, 0.2, 0.25, 0.05 };
    double maxv[] = { 0.02, 1.0, 1.8, 0.99 };
    int sample_count = clampi(W/16, 64, 512);
    double base_score = scanline_objective_sample(W, t, P, sample_count);

    for (int it = 0; it < max_iters; ++it) {
        double grad[4] = {0};
        for (int d = 0; d < dims; ++d) {
            double old = P[d];
            double h = base_step[d];
            P[d] = clampd(old + h, minv[d], maxv[d]);
            double f1 = scanline_objective_sample(W, t, P, sample_count);
            P[d] = clampd(old - h, minv[d], maxv[d]);
            double f2 = scanline_objective_sample(W, t, P, sample_count);
            grad[d] = (f1 - f2) / (2.0 * h);
            P[d] = old;
        }
        double gnorm = 0.0;
        for (int d = 0; d < dims; ++d) gnorm += grad[d] * grad[d];
        gnorm = sqrt(gnorm) + 1e-12;
        int improved = 0;
        for (int d = 0; d < dims; ++d) {
            double step = lr[d] * grad[d] / gnorm;
            P[d] = clampd(P[d] + step, minv[d], maxv[d]);
        }
        double new_score = scanline_objective_sample(W, t, P, sample_count);
        if (new_score > base_score) {
            base_score = new_score; improved = 1;
            for (int d = 0; d < dims; ++d) lr[d] *= 1.02;
        } else {
            for (int d = 0; d < dims; ++d) lr[d] *= 0.85;
        }
        if (!improved && lr[0] < 1e-6 && lr[1] < 1e-6 && lr[2] < 1e-6 && lr[3] < 1e-6) break;
    }
}

int main(void) {
    signal(SIGINT, onint);

    Display *dpy = XOpenDisplay(NULL);
    if (!dpy) { fprintf(stderr, "XOpenDisplay failed\n"); return 1; }

    XVisualInfo vinfo;
    if (!find_argb_visual(dpy, &vinfo)) { fprintf(stderr, "no 32-bit visual\n"); XCloseDisplay(dpy); return 1; }

    int scr = DefaultScreen(dpy);
    Window root = RootWindow(dpy, scr);
    int W = DisplayWidth(dpy, scr), H = DisplayHeight(dpy, scr);
    if (W <= 0 || H <= 0) { fprintf(stderr, "invalid screen size W=%d H=%d\n", W, H); return 1; }

    Colormap col = XCreateColormap(dpy, root, vinfo.visual, AllocNone);
    XSetWindowAttributes swa; swa.colormap = col; swa.background_pixel = 0; swa.border_pixel = 0; swa.override_redirect = True;

    Window overlay = XCreateWindow(dpy, root, 0, 0, W, H, 0, vinfo.depth, InputOutput, vinfo.visual,
                                   CWColormap|CWBackPixel|CWBorderPixel|CWOverrideRedirect, &swa);
    if (!overlay) { fprintf(stderr,"XCreateWindow failed\n"); XCloseDisplay(dpy); return 1; }

    int shape_ev=0, shape_err=0;
    if (XShapeQueryExtension(dpy, &shape_ev, &shape_err)) XShapeCombineMask(dpy, overlay, ShapeInput, 0,0, None, ShapeSet);
    else XSelectInput(dpy, overlay, ExposureMask|KeyPressMask);

    XMapWindow(dpy, overlay); XRaiseWindow(dpy, overlay); XFlush(dpy);

    XShmSegmentInfo shminfo;
    XImage *xim = XShmCreateImage(dpy, vinfo.visual, vinfo.depth, ZPixmap, NULL, &shminfo, W, H);
    if (!xim) { fprintf(stderr,"XShmCreateImage failed\n"); XDestroyWindow(dpy, overlay); XCloseDisplay(dpy); return 1; }
    size_t xim_stride = (size_t)xim->bytes_per_line;
    size_t xim_size = xim_stride * (size_t)xim->height;
    shminfo.shmid = shmget(IPC_PRIVATE, xim_size, IPC_CREAT | 0600);
    if (shminfo.shmid < 0) { perror("shmget"); XDestroyImage(xim); XDestroyWindow(dpy, overlay); XCloseDisplay(dpy); return 1; }
    shminfo.shmaddr = xim->data = shmat(shminfo.shmid, 0, 0);
    if (xim->data == (char*)-1) { perror("shmat"); shmctl(shminfo.shmid, IPC_RMID,0); XDestroyImage(xim); XDestroyWindow(dpy, overlay); XCloseDisplay(dpy); return 1; }
    shminfo.readOnly = False;
    if (!XShmAttach(dpy, &shminfo)) { fprintf(stderr,"XShmAttach failed\n"); shmdt(shminfo.shmaddr); shmctl(shminfo.shmid, IPC_RMID,0); XDestroyImage(xim); XDestroyWindow(dpy, overlay); XCloseDisplay(dpy); return 1; }
    shmctl(shminfo.shmid, IPC_RMID, 0);

    GC gc = XCreateGC(dpy, overlay, 0, NULL);
    int bytespp = xim->bits_per_pixel / 8;
    int big_end = (ImageByteOrder(dpy) == MSBFirst);

    const size_t row_bytes = (size_t)W * (size_t)bytespp;
    uint8_t *ring = NULL;
    if (posix_memalign((void**)&ring, 64, (size_t)H * row_bytes) != 0) { fprintf(stderr,"posix_memalign failed\n"); return 1; }
    memset(ring, 0, (size_t)H * row_bytes);

    uint8_t *transparent_row = NULL;
    if (posix_memalign((void**)&transparent_row, 64, row_bytes) != 0) { free(ring); fprintf(stderr,"alloc failed\n"); return 1; }
    memset(transparent_row, 0, row_bytes);

    /* initial parameter vector: hue_speed, sat, val_bias, alpha */
    double P[4] = { 0.0009, 1.0, 1.0, 0.90 };
    for (int i=0;i<4;++i) if (!isfinite(P[i])) P[i] = (i==0?0.0009:(i==1?1.0:(i==2?1.0:0.90)));

    int head = 0;
    double t = 0.0;
    const double frame_dt = 1.0/240.0;
    int frame = 0;

    /* working buffer for one generated row (stack allocate if small enough) */
    uint8_t *palette_row = NULL;
    if (posix_memalign((void**)&palette_row, 64, row_bytes) != 0) { free(ring); free(transparent_row); fprintf(stderr,"alloc failed\n"); return 1; }

    while (running) {
        /* periodic optimization (cheap) */
        if ((frame & 0x3F) == 0) {
            optimize_params(W, t, P, 10);
            for (int i=0;i<4;++i) if (!isfinite(P[i])) P[i] = (i==0?0.0009:(i==1?1.0:(i==2?1.0:0.90)));
        }

        /* compute safe derived params */
        double hue_speed = clampd(P[0], 1e-8, 0.02);
        double sat_effect = clampd(P[1], 0.2, 1.0);
        double val_effect = clampd(P[2], 0.25, 1.8);
        uint8_t alpha_val = (uint8_t)clampi((int)round(clampd(P[3], 0.05, 0.99) * 255.0), 1, 255);

        /* build palette row safely */
        uint8_t *p = palette_row;
        for (int x = 0; x < W; ++x) {
            double nx = (double)x / (double)W;
            double raw = nx + t * hue_speed;
            double huef = raw - floor(raw);
            if (!isfinite(huef)) huef = fmod(raw, 1.0);
            if (!isfinite(huef)) huef = 0.0;
            uint8_t hue = (uint8_t)floor(huef * 255.0);
            uint8_t sat = (uint8_t)clampi((int)round(sat_effect * 255.0), 0, 255);
            uint8_t val = (uint8_t)clampi((int)round(val_effect * 255.0), 0, 255);
            uint8_t r,g,b;
            hsv8_to_rgb8(hue, sat, val, &r, &g, &b);
            if (bytespp >= 4) {
                if (big_end) { *p++ = alpha_val; *p++ = r; *p++ = g; *p++ = b; }
                else         { *p++ = b; *p++ = g; *p++ = r; *p++ = alpha_val; }
            } else if (bytespp == 3) {
                *p++ = r; *p++ = g; *p++ = b;
            } else {
                for (int i=0;i<bytespp;++i) *p++ = 0;
            }
        }

        /* write one band row then one transparent separator to ring */
        memcpy(ring + (size_t)head * row_bytes, palette_row, row_bytes);
        head = (head + 1) % H;
        memcpy(ring + (size_t)head * row_bytes, transparent_row, row_bytes);
        head = (head + 1) % H;

        /* copy ring into XImage (newest at y=0) in two memcpy calls for contiguity */
        uint8_t *dst_base = (uint8_t*)xim->data;
        int newest = head - 1; if (newest < 0) newest += H;
        int start_idx = (newest + 1) % H;
        int first_block_rows = H - start_idx;
        size_t first_bytes = (size_t)first_block_rows * row_bytes;
        if (first_block_rows > 0) memcpy(dst_base, ring + (size_t)start_idx * row_bytes, first_bytes);
        size_t second_bytes = (size_t)(H - first_block_rows) * row_bytes;
        if (second_bytes > 0) memcpy(dst_base + first_bytes, ring + 0, second_bytes);

        XShmPutImage(dpy, overlay, gc, xim, 0,0,0,0, W, H, False);
        XFlush(dpy);

        /* input handling */
        while (XPending(dpy)) {
            XEvent ev; XNextEvent(dpy, &ev);
            if (ev.type == KeyPress) {
                KeySym ks = XLookupKeysym(&ev.xkey, 0);
                if (ks == XK_q || ks == XK_Q) { running = 0; break; }
                if (ks == XK_plus || ks == XK_equal) { P[3] = clampd(P[3] + 0.02, 0.05, 0.99); }
                if (ks == XK_minus || ks == XK_underscore) { P[3] = clampd(P[3] - 0.02, 0.05, 0.99); }
            }
        }

        t += frame_dt;
        frame++;
        usleep((useconds_t)(frame_dt * 1e6));
    }

    free(palette_row);
    free(transparent_row);
    free(ring);

    XFreeGC(dpy, gc);
    if (xim) {
        XShmDetach(dpy, &shminfo);
        XDestroyImage(xim);
        shmdt(shminfo.shmaddr);
    }
    XUnmapWindow(dpy, overlay);
    XDestroyWindow(dpy, overlay);
    XCloseDisplay(dpy);
    return 0;
}

