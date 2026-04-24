// overlay_tanh_scanline.c
// Compile: gcc -O2 -o overlay_tanh_scanline overlay_tanh_scanline.c -lX11 -lXext -lXrender -lm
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

/* Best-effort get root geometry of a window (kept for compatibility) */
static int get_window_root_geometry(Display *dpy, Window w, int *out_x, int *out_y, unsigned *out_w, unsigned *out_h) {
    if (!dpy || w == None || !out_x || !out_y || !out_w || !out_h) return 0;
    XWindowAttributes wa;
    if (!XGetWindowAttributes(dpy, w, &wa)) return 0;
    long tx = wa.x, ty = wa.y;
    unsigned width = (unsigned)wa.width, height = (unsigned)wa.height;
    Window cur = w;
    while (1) {
        Window root_ret, parent, *children;
        unsigned nchildren;
        if (!XQueryTree(dpy, cur, &root_ret, &parent, &children, &nchildren)) break;
        if (children) XFree(children);
        if (parent == None || parent == root_ret) break;
        XWindowAttributes pa;
        if (!XGetWindowAttributes(dpy, parent, &pa)) break;
        tx += pa.x; ty += pa.y;
        cur = parent;
    }
    *out_x = (int)tx; *out_y = (int)ty; *out_w = width; *out_h = height;
    return 1;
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

    /* scanning state */
    int scan_row = 0;                 /* current row being sampled (0..scr_h-1) */
    double time = 0.0;
    const double dt = 1.0/60.0;       /* timestep ~60Hz */
    const double speed_increase = 0.0; /* keep constant speed per-frame; can be >0 to accelerate */
    const double freq = 3.0;          /* spatial frequency of modulation across row */
    const double k_strength = 2.8;    /* tanh strength factor */

    /* white B/W color */
    const uint8_t white = 255;
    const uint8_t black = 0;

    while (running) {
        time += dt;

        /* For each frame we process exactly one row: scan_row. After drawing frame, increment row by +1 (wrap). */
        /* Render full image but only the current scan_row has non-zero alpha modulation; other rows alpha=0. */
        uint8_t *dst = (uint8_t*)xim->data;

        for (int y = 0; y < scr_h; ++y) {
            for (int x = 0; x < scr_w; ++x) {
                uint8_t bw = black;
                uint8_t alpha = 0x00;

                if (y == scan_row) {
                    /* sample pattern across the row deterministically: use sin wave across x */
                    double nx = (double)x / (double)scr_w;           /* 0..1 */
                    double spatial = sin(2.0 * M_PI * freq * nx + time * 2.0); /* -1..1 with time phase */
                    /* apply tanh-based amplification: map spatial in [-1,1] -> tanh(k * spatial) in [-1,1] */
                    double t = tanh(k_strength * spatial);           /* -1..1 */
                    /* normalize to 0..1 and scale to 0..255 */
                    double v = 0.5 * (t + 1.0);
                    /* optional offset to raise baseline: use tanh(k*spatial)+o mapping (o=0.0 here) */
                    double o = 0.0;
                    double alphaf = v + o;
                    if (alphaf < 0.0) alphaf = 0.0; if (alphaf > 1.0) alphaf = 1.0;
                    alpha = (uint8_t)round(alphaf * 255.0);
                    bw = white;
                } else {
                    /* other rows: fully transparent (alpha 0) and black RGB (so invisible) */
                    bw = black;
                    alpha = 0x00;
                }

                if (bytespp >= 4) {
                    if (big_end) { dst[0] = alpha; dst[1] = bw; dst[2] = bw; dst[3] = bw; }
                    else         { dst[0] = bw; dst[1] = bw; dst[2] = bw; dst[3] = alpha; }
                } else if (bytespp == 3) {
                    dst[0] = bw; dst[1] = bw; dst[2] = bw;
                } else {
                    for (int i=0;i<bytespp;++i) dst[i] = 0;
                }
                dst += bytespp;
            }
        }

        /* push to screen */
        XShmPutImage(dpy, overlay, gc, xim, 0,0,0,0, scr_w, scr_h, False);
        XFlush(dpy);

        /* advance the scan_row by +1 pixel (wrap at bottom to top) */
        scan_row++;
        if (scan_row >= scr_h) scan_row = 0;

        /* basic event handling: Q quits, Space steps to next row immediately */
        while (XPending(dpy)) {
            XEvent ev; XNextEvent(dpy, &ev);
            if (ev.type == KeyPress) {
                KeySym ks = XLookupKeysym(&ev.xkey, 0);
                if (ks == XK_q || ks == XK_Q) running = 0;
                if (ks == XK_space) { scan_row++; if (scan_row >= scr_h) scan_row = 0; }
            } else if (ev.type == ButtonPress || ev.type == MotionNotify) {
                /* ignore input or optionally forward if desired */
            }
        }

        usleep((useconds_t)(dt * 1e6));
    }

    /* cleanup */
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

