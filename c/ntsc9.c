// overlay_sin_rgb_scanline.c
// Compile: gcc -O2 -o overlay_sin_rgb_scanline overlay_sin_rgb_scanline.c -lX11 -lXext -lXrender -lm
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

/* Best-effort get root geometry (kept for parity with other examples) */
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

static inline double clampd(double v, double a, double b) { if (v < a) return a; if (v > b) return b; return v; }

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
    const double freq = 3.0;          /* spatial frequency across row */
    const double k_strength = 1.0;    /* optional multiplier for angle (affects sin argument) */

    while (running) {
        time += dt;

        /* Render full image but only the current scan_row has non-zero RGB/alpha; others transparent */
        uint8_t *dst = (uint8_t*)xim->data;

        for (int y = 0; y < scr_h; ++y) {
            for (int x = 0; x < scr_w; ++x) {
                uint8_t r = 0, g = 0, b = 0, a = 0;

                if (y == scan_row) {
                    /* compute angle A for this pixel (can include time to animate) */
                    double nx = (double)x / (double)scr_w; /* 0..1 */
                    double A = 2.0 * M_PI * freq * nx + time * k_strength; /* angle */
                    /* compute value = sin(A) * 255.0 + 128.0, clamp to [0,255] */
                    double val = sin(A) * 255.0 + 128.0;
                    val = clampd(val, 0.0, 255.0);
                    uint8_t v = (uint8_t)(val + 0.5);

                    /* full 24-bit RGB set to v for this example (R=G=B=v) */
                    r = v; g = v; b = v;

                    /* alpha derived from normalized sin: map sin(A) (-1..1) -> (0..1) then scale to 0..255 */
                    double sn = sin(A); /* -1..1 */
                    double an = 0.5 * (sn + 1.0); /* 0..1 */
                    double af = an; /* can apply further shaping if desired */
                    af = clampd(af, 0.0, 1.0);
                    a = (uint8_t)round(af * 255.0);
                } else {
                    r = 0; g = 0; b = 0; a = 0;
                }

                if (bytespp >= 4) {
                    if (big_end) { dst[0] = a; dst[1] = r; dst[2] = g; dst[3] = b; }
                    else         { dst[0] = b; dst[1] = g; dst[2] = r; dst[3] = a; }
                } else if (bytespp == 3) {
                    dst[0] = r; dst[1] = g; dst[2] = b;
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

        /* handle events: Q quits, Space advances one row immediately */
        while (XPending(dpy)) {
            XEvent ev; XNextEvent(dpy, &ev);
            if (ev.type == KeyPress) {
                KeySym ks = XLookupKeysym(&ev.xkey, 0);
                if (ks == XK_q || ks == XK_Q) running = 0;
                if (ks == XK_space) { scan_row++; if (scan_row >= scr_h) scan_row = 0; }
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

