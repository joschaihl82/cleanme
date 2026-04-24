// overlay_ringbuffer_hsv.c
// Compile: gcc -O2 -o overlay_ringbuffer_hsv overlay_ringbuffer_hsv.c -lX11 -lXext -lXrender -lm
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
#include <unistd.h>
#include <signal.h>
#include <string.h>
#include <math.h>

static volatile int running = 1;
static void handle_sigint(int _) { (void)_; running = 0; }

static int find_argb_visual(Display *dpy, XVisualInfo *out) {
    XVisualInfo tmpl; tmpl.screen = DefaultScreen(dpy);
    int n = 0;
    XVisualInfo *vis = XGetVisualInfo(dpy, VisualScreenMask, &tmpl, &n);
    if (!vis || n <= 0) { if (vis) XFree(vis); return 0; }
    for (int i = 0; i < n; ++i) {
        if (vis[i].depth == 32 &&
            (vis[i].visual->class == TrueColor || vis[i].visual->class == DirectColor)) {
            *out = vis[i];
            XFree(vis);
            return 1;
        }
    }
    XFree(vis);
    return 0;
}

static inline double clampd(double v, double a, double b) { if (v < a) return a; if (v > b) return b; return v; }

/* HSV (h in [0..1], s in [0..1], v in [0..1]) to RGB (each 0..1) */
static void hsv_to_rgb(double h, double s, double v, double *out_r, double *out_g, double *out_b) {
    if (s <= 0.0) {
        *out_r = *out_g = *out_b = v;
        return;
    }
    double hh = h * 6.0;
    if (hh >= 6.0) hh = fmod(hh, 6.0);
    int i = (int)hh;
    double f = hh - (double)i;
    double p = v * (1.0 - s);
    double q = v * (1.0 - s * f);
    double t = v * (1.0 - s * (1.0 - f));
    switch (i) {
        case 0: *out_r = v; *out_g = t; *out_b = p; break;
        case 1: *out_r = q; *out_g = v; *out_b = p; break;
        case 2: *out_r = p; *out_g = v; *out_b = t; break;
        case 3: *out_r = p; *out_g = q; *out_b = v; break;
        case 4: *out_r = t; *out_g = p; *out_b = v; break;
        default: *out_r = v; *out_g = p; *out_b = q; break;
    }
}

int main(void) {
    signal(SIGINT, handle_sigint);

    Display *dpy = XOpenDisplay(NULL);
    if (!dpy) { fprintf(stderr,"XOpenDisplay failed\n"); return 1; }

    XVisualInfo vinfo;
    if (!find_argb_visual(dpy, &vinfo)) { fprintf(stderr,"No 32-bit ARGB visual\n"); XCloseDisplay(dpy); return 1; }

    int scr = DefaultScreen(dpy);
    Window root = RootWindow(dpy, scr);
    int scr_w = DisplayWidth(dpy, scr), scr_h = DisplayHeight(dpy, scr);

    Colormap col = XCreateColormap(dpy, root, vinfo.visual, AllocNone);
    XSetWindowAttributes swa; swa.colormap = col; swa.background_pixel = 0; swa.border_pixel = 0; swa.override_redirect = True;

    Window overlay = XCreateWindow(dpy, root, 0, 0, scr_w, scr_h, 0,
                                   vinfo.depth, InputOutput, vinfo.visual,
                                   CWColormap|CWBackPixel|CWBorderPixel|CWOverrideRedirect, &swa);
    if (!overlay) { fprintf(stderr,"XCreateWindow failed\n"); XCloseDisplay(dpy); return 1; }

    int shape_ev=0, shape_err=0;
    if (XShapeQueryExtension(dpy, &shape_ev, &shape_err)) {
        XShapeCombineMask(dpy, overlay, ShapeInput, 0, 0, None, ShapeSet);
    } else {
        XSelectInput(dpy, overlay, ExposureMask | KeyPressMask | ButtonPressMask | PointerMotionMask);
    }

    XMapWindow(dpy, overlay);
    XRaiseWindow(dpy, overlay);
    XFlush(dpy);

    /* XShm setup */
    XShmSegmentInfo shminfo;
    XImage *xim = XShmCreateImage(dpy, vinfo.visual, vinfo.depth, ZPixmap, NULL, &shminfo, scr_w, scr_h);
    if (!xim) { fprintf(stderr,"XShmCreateImage failed\n"); XDestroyWindow(dpy, overlay); XCloseDisplay(dpy); return 1; }
    size_t shmsize = (size_t)xim->bytes_per_line * (size_t)xim->height;
    shminfo.shmid = shmget(IPC_PRIVATE, shmsize, IPC_CREAT | 0600);
    if (shminfo.shmid < 0) { perror("shmget"); XDestroyImage(xim); XDestroyWindow(dpy, overlay); XCloseDisplay(dpy); return 1; }
    shminfo.shmaddr = xim->data = shmat(shminfo.shmid, 0, 0);
    if (xim->data == (char*)-1) { perror("shmat"); shmctl(shminfo.shmid, IPC_RMID, 0); XDestroyImage(xim); XDestroyWindow(dpy, overlay); XCloseDisplay(dpy); return 1; }
    shminfo.readOnly = False;
    if (!XShmAttach(dpy, &shminfo)) { fprintf(stderr,"XShmAttach failed\n"); shmdt(shminfo.shmaddr); shmctl(shminfo.shmid, IPC_RMID, 0); XDestroyImage(xim); XDestroyWindow(dpy,overlay); XCloseDisplay(dpy); return 1; }
    shmctl(shminfo.shmid, IPC_RMID, 0);

    GC gc = XCreateGC(dpy, overlay, 0, NULL);
    int bytespp = xim->bits_per_pixel / 8;
    int big_end = (ImageByteOrder(dpy) == MSBFirst);

    /* ringbuffer: one row per entry */
    const int row_pixels = scr_w;
    const int bytes_per_pixel = bytespp;
    const size_t bytes_per_row = (size_t)row_pixels * (size_t)bytes_per_pixel;
    uint8_t *ring = malloc((size_t)scr_h * bytes_per_row);
    if (!ring) { fprintf(stderr,"malloc failed\n"); return 1; }
    memset(ring, 0, (size_t)scr_h * bytes_per_row);

    int head = 0; /* next write index (0..scr_h-1) */
    double time = 0.0;
    const double dt = 1.0/60.0;
    const double freq = 2.5;       /* controls spatial variation */
    const double hue_speed = 0.08; /* how quickly hue drifts over time */
    const double sat = 0.95;       /* saturation fixed */
    const double val_base = 0.9;   /* base value, can be modulated */

    while (running) {
        time += dt;

        /* pointer to new row in ring at position head */
        uint8_t *new_row = ring + (size_t)head * bytes_per_row;

        /* generate HSV-based scanline */
        for (int x = 0; x < scr_w; ++x) {
            double nx = (double)x / (double)scr_w; /* 0..1 across scanline */

            /* hue varies along x and drifts over time */
            double hue = fmod(nx + time * hue_speed, 1.0);
            if (hue < 0.0) hue += 1.0;

            /* optional V modulation from sinus to add brightness ripple */
            double A = 2.0 * M_PI * freq * nx + time * 1.5;
            double v_mod = 0.5 * (sin(A) + 1.0); /* 0..1 */
            double value = val_base * (0.6 + 0.4 * v_mod); /* keep value in [0.36..0.9] */

            /* convert HSV to RGB (0..1) then to 0..255 */
            double rr, gg, bb;
            hsv_to_rgb(hue, sat, value, &rr, &gg, &bb);
            uint8_t r = (uint8_t)round(clampd(rr * 255.0, 0.0, 255.0));
            uint8_t g = (uint8_t)round(clampd(gg * 255.0, 0.0, 255.0));
            uint8_t b = (uint8_t)round(clampd(bb * 255.0, 0.0, 255.0));

            /* alpha derived from v_mod (stronger brightness -> stronger alpha) */
            uint8_t alpha = (uint8_t)round(clampd(v_mod, 0.0, 1.0) * 255.0);

            uint8_t *p = new_row + (size_t)x * bytes_per_pixel;
            if (bytes_per_pixel >= 4) {
                if (big_end) { p[0] = alpha; p[1] = r; p[2] = g; p[3] = b; }
                else         { p[0] = b; p[1] = g; p[2] = r; p[3] = alpha; }
            } else if (bytes_per_pixel == 3) {
                p[0] = r; p[1] = g; p[2] = b;
            } else {
                for (int bidx=0;bidx<bytes_per_pixel;++bidx) p[bidx]=0;
            }
        }

        /* advance ring head so newest appears at top (y=0) and others shift down */
        head = (head + 1) % scr_h;

        /* copy ring into XImage with newest at y=0 */
        uint8_t *dst_base = (uint8_t*)xim->data;
        for (int y = 0; y < scr_h; ++y) {
            int idx = head - 1 - y;
            if (idx < 0) idx += scr_h;
            uint8_t *src_row = ring + (size_t)idx * bytes_per_row;
            uint8_t *dst_row = dst_base + (size_t)y * (size_t)xim->bytes_per_line;
            memcpy(dst_row, src_row, bytes_per_row);
            size_t rest = (size_t)xim->bytes_per_line - bytes_per_row;
            if (rest > 0) memset(dst_row + bytes_per_row, 0, rest);
        }

        XShmPutImage(dpy, overlay, gc, xim, 0,0,0,0, scr_w, scr_h, False);
        XFlush(dpy);

        /* event handling */
        while (XPending(dpy)) {
            XEvent ev; XNextEvent(dpy, &ev);
            if (ev.type == KeyPress) {
                KeySym ks = XLookupKeysym(&ev.xkey, 0);
                if (ks == XK_q || ks == XK_Q) running = 0;
                if (ks == XK_space) head = (head + 1) % scr_h;
            }
        }

        usleep((useconds_t)(dt * 1e6));
    }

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

