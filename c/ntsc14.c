// overlay_ring_fast_step_opt.c
// Compile: gcc -O3 -march=native -funroll-loops -pipe -o overlay_ring_fast_step_opt overlay_ring_fast_step_opt.c -lX11 -lXext -lXrender -lm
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
static void onint(int) { running = 0; }

static int find_argb_visual(Display *dpy, XVisualInfo *out) {
    XVisualInfo tmpl; tmpl.screen = DefaultScreen(dpy);
    int n=0;
    XVisualInfo *vis = XGetVisualInfo(dpy, VisualScreenMask, &tmpl, &n);
    if (!vis || n<=0) { if (vis) XFree(vis); return 0; }
    for (int i=0;i<n;++i) {
        if (vis[i].depth==32 &&
           (vis[i].visual->class==TrueColor || vis[i].visual->class==DirectColor)) { *out = vis[i]; XFree(vis); return 1; }
    }
    XFree(vis); return 0;
}

/* integer HSV->RGB 0..255 (fast approximate) */
static inline void hsv8_to_rgb8(uint8_t h, uint8_t s, uint8_t v, uint8_t *r, uint8_t *g, uint8_t *b) {
    if (s == 0) { *r = *g = *b = v; return; }
    uint8_t region = h / 43;               /* 0..5 */
    uint8_t rem = (h - region * 43) * 6;   /* 0..255 */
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
static inline double clampd(double v, double a, double b) { if (v<a) return a; if (v>b) return b; return v; }
static inline int clampi(int v, int a, int b) { if (v<a) return a; if (v>b) return b; return v; }

int main(void) {
    signal(SIGINT, onint);
    Display *dpy = XOpenDisplay(NULL);
    if (!dpy) { fprintf(stderr,"XOpenDisplay failed\n"); return 1; }

    XVisualInfo vinfo;
    if (!find_argb_visual(dpy,&vinfo)) { fprintf(stderr,"no 32-bit visual\n"); XCloseDisplay(dpy); return 1; }

    int scr = DefaultScreen(dpy);
    Window root = RootWindow(dpy,scr);
    int W = DisplayWidth(dpy,scr), H = DisplayHeight(dpy,scr);

    Colormap col = XCreateColormap(dpy, root, vinfo.visual, AllocNone);
    XSetWindowAttributes swa; swa.colormap = col; swa.background_pixel = 0; swa.border_pixel = 0; swa.override_redirect = True;

    Window overlay = XCreateWindow(dpy, root, 0,0, W, H, 0, vinfo.depth, InputOutput, vinfo.visual,
                                   CWColormap|CWBackPixel|CWBorderPixel|CWOverrideRedirect, &swa);
    if (!overlay) { fprintf(stderr,"XCreateWindow failed\n"); XCloseDisplay(dpy); return 1; }

    int shape_ev=0, shape_err=0;
    if (XShapeQueryExtension(dpy,&shape_ev,&shape_err)) XShapeCombineMask(dpy, overlay, ShapeInput, 0,0, None, ShapeSet);
    else XSelectInput(dpy, overlay, ExposureMask|KeyPressMask);

    XMapWindow(dpy, overlay); XRaiseWindow(dpy, overlay); XFlush(dpy);

    XShmSegmentInfo shminfo;
    XImage *xim = XShmCreateImage(dpy, vinfo.visual, vinfo.depth, ZPixmap, NULL, &shminfo, W, H);
    if (!xim) { fprintf(stderr,"XShmCreateImage failed\n"); XDestroyWindow(dpy,overlay); XCloseDisplay(dpy); return 1; }
    size_t xim_stride = (size_t)xim->bytes_per_line;
    size_t xim_size = xim_stride * (size_t)xim->height;
    shminfo.shmid = shmget(IPC_PRIVATE, xim_size, IPC_CREAT | 0600);
    if (shminfo.shmid < 0) { perror("shmget"); XDestroyImage(xim); XDestroyWindow(dpy,overlay); XCloseDisplay(dpy); return 1; }
    shminfo.shmaddr = xim->data = shmat(shminfo.shmid, 0, 0);
    if (xim->data == (char*)-1) { perror("shmat"); shmctl(shminfo.shmid, IPC_RMID,0); XDestroyImage(xim); XDestroyWindow(dpy,overlay); XCloseDisplay(dpy); return 1; }
    shminfo.readOnly = False;
    if (!XShmAttach(dpy,&shminfo)) { fprintf(stderr,"XShmAttach failed\n"); shmdt(shminfo.shmaddr); shmctl(shminfo.shmid, IPC_RMID,0); XDestroyImage(xim); XDestroyWindow(dpy,overlay); XCloseDisplay(dpy); return 1; }
    shmctl(shminfo.shmid, IPC_RMID, 0);

    GC gc = XCreateGC(dpy, overlay, 0, NULL);
    int bytespp = xim->bits_per_pixel / 8;
    int big_end = (ImageByteOrder(dpy) == MSBFirst);

    const size_t row_bytes = (size_t)W * (size_t)bytespp;
    uint8_t *ring = NULL;
    if (posix_memalign((void**)&ring, 64, (size_t)H * row_bytes) != 0) { fprintf(stderr,"posix_memalign failed\n"); return 1; }
    memset(ring, 0, (size_t)H * row_bytes);

    uint8_t *palette_row = NULL;
    if (posix_memalign((void**)&palette_row, 64, row_bytes) != 0) { free(ring); fprintf(stderr,"alloc failed\n"); return 1; }

    uint8_t *transparent_row = NULL;
    if (posix_memalign((void**)&transparent_row, 64, row_bytes) != 0) { free(ring); free(palette_row); fprintf(stderr,"alloc failed\n"); return 1; }
    memset(transparent_row, 0, row_bytes);

    /* Tunable continuous parameters (state variables) */
    double band_thickness_d = 2.0;    /* continuous, will be rounded when writing rows */
    double alpha_d = 0.90;            /* 0..1 */
    double hue_speed_d = 0.0009;
    double val_bias_d = 1.0;          /* brightness multiplier */
    double sat_d = 1.0;               /* saturation multiplier (0..1) */
    double step_d = 1.0;              /* vertical step (1..100) expressed as continuous */

    /* differential-equation control gains (fixed meta-params) */
    const double tau_band = 4.0;      /* time constant for band thickness */
    const double tau_alpha = 6.0;     /* time constant for alpha */
    const double tau_hue = 8.0;       /* time constant for hue_speed */
    const double tau_step = 3.0;      /* time constant for step */
    const double tau_sat = 5.0;
    const double tau_val = 5.0;

    /* objective running statistics (we'll drive optimization by simple metrics) */
    double avg_brightness = 0.0;
    double avg_contrast = 0.0;

    int head = 0;
    double t = 0.0;
    const double dt = 1.0/240.0; /* simulation timestep for ODEs and frame pacing */

    while (running) {
        /* Build palette row using current continuous parameters */
        /* Precompute quick metrics while building palette */
        uint64_t sum_lum = 0;
        uint64_t sum_lum_sq = 0;
        for (int x=0;x<W;++x) {
            double huef = fmod((double)x / (double)W + t * hue_speed_d, 1.0);
            if (huef < 0.0) huef += 1.0;
            uint8_t hue = (uint8_t)floor(huef * 255.0);
            uint8_t sat = (uint8_t)clampi((int)round(sat_d * 255.0), 0, 255);
            uint8_t val = (uint8_t)clampi((int)round(clampd(val_bias_d, 0.1, 2.0) * 255.0), 0, 255);
            uint8_t r,g,b;
            hsv8_to_rgb8(hue, sat, val, &r, &g, &b);
            /* compute perceived luminance (approx) */
            uint32_t lum = (uint32_t)r * 2126 + (uint32_t)g * 7152 + (uint32_t)b * 722;
            lum /= 10000; /* 0..255 */
            sum_lum += lum;
            sum_lum_sq += (uint64_t)lum * (uint64_t)lum;

            uint8_t *p = palette_row + (size_t)x * bytespp;
            uint8_t aval = (uint8_t)clampi((int)round(alpha_d * 255.0), 0, 255);
            if (bytespp >= 4) {
                if (big_end) { p[0] = aval; p[1] = r; p[2] = g; p[3] = b; }
                else         { p[0] = b; p[1] = g; p[2] = r; p[3] = aval; }
            } else if (bytespp == 3) {
                p[0] = r; p[1] = g; p[2] = b;
            } else {
                for (int i=0;i<bytespp;++i) p[i]=0;
            }
        }

        /* compute metrics for this row */
        double mean_lum = (double)sum_lum / (double)W;
        double mean_sq = (double)sum_lum_sq / (double)W;
        double variance = mean_sq - mean_lum * mean_lum;
        if (variance < 0.0) variance = 0.0;
        double stddev = sqrt(variance);

        /* update running metrics (exponential moving averages) */
        const double metric_alpha = 0.02;
        avg_brightness = avg_brightness * (1.0 - metric_alpha) + mean_lum * metric_alpha;
        avg_contrast = avg_contrast * (1.0 - metric_alpha) + stddev * metric_alpha;

        /* Simple control objectives and differential-equation updates:
           We aim for:
             - avg_brightness near 128 (mid) scaled by desired target depending on val_bias_d
             - avg_contrast moderate (encourage vividness)
           Use simple first-order ODE: dx/dt = - (x - target) / tau  + gain * (metric deviation)
        */
        /* targets (can be adapted) */
        double target_brightness = 120.0 + 40.0 * (val_bias_d - 1.0); /* bias shift */
        double target_contrast = 30.0; /* desired stddev */

        /* Compute deviations */
        double db = (mean_lum - target_brightness);
        double dc = (stddev - target_contrast);

        /* Update continuous parameters by Euler integration of simple ODEs */
        /* band_thickness: increase if contrast low, decrease if contrast high */
        double d_band = (- (band_thickness_d - 2.0) / tau_band) - 0.01 * dc;
        band_thickness_d += d_band * dt;
        band_thickness_d = clampd(band_thickness_d, 1.0, 12.0);

        /* alpha: increase if brightness low, decrease if too bright */
        double d_alpha = (- (alpha_d - 0.9) / tau_alpha) - 0.001 * db / 255.0;
        alpha_d += d_alpha * dt;
        alpha_d = clampd(alpha_d, 0.05, 0.99);

        /* hue speed: adjust slowly to increase perceived motion when contrast low */
        double d_hue = (- (hue_speed_d - 0.0009) / tau_hue) + 1e-6 * (target_contrast - stddev);
        hue_speed_d += d_hue * dt;
        hue_speed_d = clampd(hue_speed_d, 1e-5, 0.01);

        /* val_bias: increase if brightness below target, decrease otherwise */
        double d_val = (- (val_bias_d - 1.0) / tau_val) - 0.0005 * db;
        val_bias_d += d_val * dt;
        val_bias_d = clampd(val_bias_d, 0.25, 1.8);

        /* saturation adjust to favor vivid colors if contrast low */
        double d_sat = (- (sat_d - 1.0) / tau_sat) + 0.002 * (target_contrast - stddev);
        sat_d += d_sat * dt;
        sat_d = clampd(sat_d, 0.2, 1.0);

        /* step: increase step when contrast high to create faster downward motion; else decrease */
        double desired_step = 1.0 + (stddev / 50.0) * 20.0; /* maps stddev -> up to ~20 */
        double d_step = (- (step_d - desired_step) / tau_step);
        step_d += d_step * dt;
        step_d = clampd(step_d, 1.0, 100.0);

        /* round continuous params for integer operations */
        int band_thickness_i = clampi((int)round(band_thickness_d), 1, 16);
        int step_i = clampi((int)round(step_d), 1, 100);
        uint8_t alpha_val = (uint8_t)clampi((int)round(alpha_d * 255.0), 1, 255);
        double sat_effect = clampd(sat_d, 0.2, 1.0);
        double val_effect = clampd(val_bias_d, 0.25, 1.8);

        /* write 'step_i' newest groups into ring */
        for (int s = 0; s < step_i; ++s) {
            for (int b = 0; b < band_thickness_i; ++b) {
                uint8_t *dest = ring + (size_t)head * row_bytes;
                /* copy palette_row but we need to rebuild palette_row so that sat/val/alpha changes applied */
                /* Instead of rebuilding fully, we apply alpha override and keep RGB — acceptable fast approximation */
                /* For correctness, recalc row with current sat/val/alpha for the few written rows */
                uint8_t *p = dest;
                for (int x=0;x<W;++x) {
                    double huef = fmod((double)x / (double)W + t * hue_speed_d, 1.0);
                    if (huef < 0.0) huef += 1.0;
                    uint8_t hue = (uint8_t)floor(huef * 255.0);
                    uint8_t sat = (uint8_t)clampi((int)round(sat_effect * 255.0), 0, 255);
                    uint8_t val = (uint8_t)clampi((int)round(val_effect * 255.0), 0, 255);
                    uint8_t r,g,b;
                    hsv8_to_rgb8(hue, sat, val, &r, &g, &b);
                    if (bytespp >= 4) {
                        if (big_end) { p[0] = alpha_val; p[1] = r; p[2] = g; p[3] = b; p += 4; }
                        else         { p[0] = b; p[1] = g; p[2] = r; p[3] = alpha_val; p += 4; }
                    } else if (bytespp == 3) {
                        p[0] = r; p[1] = g; p[2] = b; p += 3;
                    } else {
                        for (int i=0;i<bytespp;++i) *p++ = 0;
                    }
                }
                head = (head + 1) % H;
            }
            /* insert one transparent separator row */
            uint8_t *destt = ring + (size_t)head * row_bytes;
            memcpy(destt, transparent_row, row_bytes);
            head = (head + 1) % H;
        }

        /* copy ring into XImage in two memcpy ops */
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

        /* input handling: q to quit, +/- to nudge step manually */
        while (XPending(dpy)) {
            XEvent ev; XNextEvent(dpy, &ev);
            if (ev.type == KeyPress) {
                KeySym ks = XLookupKeysym(&ev.xkey, 0);
                if (ks == XK_q || ks == XK_Q) { running = 0; break; }
                if (ks == XK_plus || ks == XK_equal) { step_d += 1.0; if (step_d > 100.0) step_d = 100.0; }
                if (ks == XK_minus || ks == XK_underscore) { step_d -= 1.0; if (step_d < 1.0) step_d = 1.0; }
            }
        }

        t += dt;
        usleep((useconds_t)(dt * 1e6));
    }

    free(transparent_row);
    free(palette_row);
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

