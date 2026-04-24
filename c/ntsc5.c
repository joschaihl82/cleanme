// overlay_crt_spot_y50.c
// Compile: gcc -O2 -o overlay_crt_spot_y50 overlay_crt_spot_y50.c -lX11 -lXext -lXrender -lm
#define _GNU_SOURCE
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/extensions/shape.h>
#include <X11/extensions/XShm.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <signal.h>
#include <string.h>
#include <math.h>
#include <sys/ipc.h>
#include <sys/shm.h>

static volatile int running = 1;
static void handle_sigint(int _) { (void)_; running = 0; }

/* find 32-bit ARGB visual (best-effort) */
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

/* best-effort: accumulate parent offsets to root coordinates */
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

/* compute smooth radial falloff for a disk of diameter d (centered) */
static inline double radial_profile(double dx, double dy, double radius) {
    double r = sqrt(dx*dx + dy*dy);
    double t = r / radius;
    if (t >= 1.0) return 0.0;
    double x = 1.0 - t * t;
    return x * x;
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
    XSetWindowAttributes swa;
    swa.colormap = col; swa.background_pixel = 0; swa.border_pixel = 0;
    swa.override_redirect = True;

    Window overlay = XCreateWindow(dpy, root, 0, 0, scr_w, scr_h, 0,
                                   vinfo.depth, InputOutput, vinfo.visual,
                                   CWColormap | CWBackPixel | CWBorderPixel | CWOverrideRedirect, &swa);
    if (!overlay) { fprintf(stderr,"XCreateWindow failed\n"); XCloseDisplay(dpy); return 1; }

    int shape_ev=0, shape_err=0;
    if (XShapeQueryExtension(dpy, &shape_ev, &shape_err)) {
        XShapeCombineMask(dpy, overlay, ShapeInput, 0, 0, None, ShapeSet);
    } else {
        XSelectInput(dpy, overlay, ExposureMask | KeyPressMask | KeyReleaseMask | ButtonPressMask | ButtonReleaseMask | PointerMotionMask);
    }

    XMapWindow(dpy, overlay);
    XRaiseWindow(dpy, overlay);
    XFlush(dpy);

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

    /* CRT spot parameters */
    const int spot_d = 25; /* diameter in pixels */
    const double radius = (double)spot_d * 0.5;
    const int step_x = 25; /* x increment */
    const int step_y = 50; /* y increment changed to +50 */
    int spot_x = 0, spot_y = 0;

    /* motion timing */
    int frame = 0;
    const useconds_t frame_us = 20000; /* ~50 Hz */

    /* spot brightness/color */
    const uint8_t spot_bw = 255; /* white spot */
    const uint8_t bg_bw = 0;     /* black background */

    while (running) {
        /* update spot position: +25 x each frame, wrap x -> y +50 */
        spot_x += step_x;
        if (spot_x >= scr_w) {
            spot_x = 0;
            spot_y += step_y; /* now +50 */
            if (spot_y >= scr_h) spot_y = 0;
        }

        /* render frame into shared XImage */
        uint8_t *dst = (uint8_t*)xim->data;
        for (int y = 0; y < scr_h; ++y) {
            for (int x = 0; x < scr_w; ++x) {
                double cx = (double)spot_x + radius;
                double cy = (double)spot_y + radius;
                double dx = (double)x - cx;
                double dy = (double)y - cy;
                double prof = radial_profile(dx, dy, radius);

                uint8_t bw = bg_bw;
                uint8_t alpha = 0x00;

                if (prof > 0.0) {
                    bw = spot_bw;
                    double a = prof;
                    a = pow(a, 0.7);
                    int ai = (int)floor(a * 255.0 + 0.5);
                    if (ai < 0) ai = 0; if (ai > 255) ai = 255;
                    alpha = (uint8_t)ai;
                } else {
                    bw = bg_bw;
                    alpha = 0x00;
                }

                if (bytespp >= 4) {
                    if (big_end) { dst[0] = alpha; dst[1] = bw; dst[2] = bw; dst[3] = bw; }
                    else         { dst[0] = bw; dst[1] = bw; dst[2] = bw; dst[3] = alpha; }
                } else if (bytespp == 3) { dst[0] = bw; dst[1] = bw; dst[2] = bw; }
                else { for (int i=0;i<bytespp;++i) dst[i]=0; }
                dst += bytespp;
            }
        }

        XShmPutImage(dpy, overlay, gc, xim, 0,0,0,0, scr_w, scr_h, False);
        XFlush(dpy);

        /* basic event handling: Space to advance pattern manually, Q to quit */
        while (XPending(dpy)) {
            XEvent ev; XNextEvent(dpy, &ev);
            if (ev.type == KeyPress) {
                KeySym ks = XLookupKeysym(&ev.xkey, 0);
                if (ks == XK_q || ks == XK_Q) running = 0;
                if (ks == XK_space) {
                    spot_x += step_x;
                    if (spot_x >= scr_w) { spot_x = 0; spot_y += step_y; if (spot_y >= scr_h) spot_y = 0; }
                }
            }
        }

        usleep(frame_us);
        frame++;
    }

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

