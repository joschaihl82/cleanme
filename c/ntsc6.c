// overlay_rect_blend.c
// Compile: gcc -O2 -o overlay_rect_blend overlay_rect_blend.c -lX11 -lXext -lXrender -lm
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
#include <math.h>
#include <sys/ipc.h>
#include <sys/shm.h>

static volatile int running = 1;
static void handle_sigint(int _) { (void)_; running = 0; }

/* find 32-bit ARGB visual */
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

/* best-effort: get window geometry in root coords */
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

/* linear falloff from center toward rectangle edges for soft blending
   returns alpha in [0..1] for a point (px,py) inside the rectangle defined by (rx,ry,rw,rh)
   edge_blur is the width in pixels over which alpha falls to zero at edges.
*/
static double rect_alpha_profile(int px,int py,int rx,int ry,int rw,int rh,double edge_blur) {
    if (px < rx - edge_blur || px >= rx + rw + edge_blur ||
        py < ry - edge_blur || py >= ry + rh + edge_blur) return 0.0;
    double ax = 1.0;
    double ay = 1.0;
    /* horizontal component */
    if (px < rx) ax = (double)(px - (rx - edge_blur)) / edge_blur;
    else if (px >= rx + rw) ax = (double)((rx + rw + edge_blur - 1) - px) / edge_blur;
    else ax = 1.0;
    /* vertical component */
    if (py < ry) ay = (double)(py - (ry - edge_blur)) / edge_blur;
    else if (py >= ry + rh) ay = (double)((ry + rh + edge_blur - 1) - py) / edge_blur;
    else ay = 1.0;
    if (ax < 0.0) ax = 0.0; if (ax > 1.0) ax = 1.0;
    if (ay < 0.0) ay = 0.0; if (ay > 1.0) ay = 1.0;
    double a = ax * ay;
    /* optional ease curve for smoother center */
    a = pow(a, 0.9);
    return a;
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
                                   CWColormap | CWBackPixel | CWBorderPixel | CWOverrideRedirect, &swa);
    if (!overlay) { fprintf(stderr,"XCreateWindow failed\n"); XCloseDisplay(dpy); return 1; }

    int shape_ev=0, shape_err=0;
    if (XShapeQueryExtension(dpy, &shape_ev, &shape_err)) {
        XShapeCombineMask(dpy, overlay, ShapeInput, 0, 0, None, ShapeSet);
    } else {
        XSelectInput(dpy, overlay, ExposureMask | KeyPressMask | KeyReleaseMask | ButtonPressMask | ButtonReleaseMask | PointerMotionMask);
    }

    XMapWindow(dpy, overlay); XRaiseWindow(dpy, overlay); XFlush(dpy);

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

    /* rectangle parameters */
    const int rect_w = 25;
    const int rect_h = 25;
    const int step_x = 25;
    const int step_y = 50;
    const double edge_blur = 4.0; /* pixels for soft edge */
    int rect_x = 0, rect_y = 0;

    const useconds_t frame_us = 20000;
    int frame = 0;

    while (running) {
        /* advance position raster-style: +step_x then wrap and +step_y */
        rect_x += step_x;
        if (rect_x >= scr_w) {
            rect_x = 0;
            rect_y += step_y;
            if (rect_y >= scr_h) rect_y = 0;
        }

        /* render frame: white rectangle with alpha blending mask */
        uint8_t *dst = (uint8_t*)xim->data;
        for (int y = 0; y < scr_h; ++y) {
            for (int x = 0; x < scr_w; ++x) {
                /* compute alpha factor for rectangle soft edges */
                double a_fac = rect_alpha_profile(x, y, rect_x, rect_y, rect_w, rect_h, edge_blur); /* 0..1 */

                uint8_t alpha = (uint8_t)round(a_fac * 255.0);
                uint8_t bw = 255; /* white rectangle color; outside rectangle alpha==0 so invisible */

                /* if completely transparent set bw to 0 for clarity (optional) */
                if (alpha == 0) bw = 0;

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

        XShmPutImage(dpy, overlay, gc, xim, 0,0,0,0, scr_w, scr_h, False);
        XFlush(dpy);

        /* events: space to step manually, q to quit */
        while (XPending(dpy)) {
            XEvent ev; XNextEvent(dpy, &ev);
            if (ev.type == KeyPress) {
                KeySym ks = XLookupKeysym(&ev.xkey, 0);
                if (ks == XK_q || ks == XK_Q) running = 0;
                if (ks == XK_space) {
                    rect_x += step_x;
                    if (rect_x >= scr_w) { rect_x = 0; rect_y += step_y; if (rect_y >= scr_h) rect_y = 0; }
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

