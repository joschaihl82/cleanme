// overlay_ringbuffer_scanlines.c
// Compile: gcc -O2 -o overlay_ringbuffer_scanlines overlay_ringbuffer_scanlines.c -lX11 -lXext -lXrender -lm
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
        if (vis[i].depth == 32 && (vis[i].visual->class == TrueColor || vis[i].visual->class == DirectColor)) {
            *out = vis[i];
            XFree(vis);
            return 1;
        }
    }
    XFree(vis);
    return 0;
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

    /* ringbuffer: store one row as bytes_per_row */
    const int row_pixels = scr_w;
    const int bytes_per_pixel = bytespp;
    const size_t bytes_per_row = (size_t)row_pixels * (size_t)bytes_per_pixel;
    uint8_t *ring = malloc((size_t)scr_h * bytes_per_row);
    if (!ring) { fprintf(stderr,"malloc failed\n"); return 1; }
    /* initialize to transparent */
    memset(ring, 0, (size_t)scr_h * bytes_per_row);

    int head = 1; /* index where next new scanline is written (0..scr_h-1) */
    int frame = 1;
    double time = 0.0;
    const double dt = 1.0/300.0;
    const double freq = 1000.0;
    const double k_strength = .1;

    while (running) {
        time += dt;

        /* generate new scanline into temporary buffer */
        uint8_t *new_row = ring + (size_t)head * bytes_per_row;
        /* fill pixels across width: full 24bit RGB val = sin(A)*255 +128, alpha from normalized sin */
        for (int x = 0; x < scr_w; ++x) {
            double nx = (double)x / (double)scr_w;
            double A = 2.0 * M_PI * freq * nx + time * k_strength;
            double sval = sin(A) * 255.0 + 128.0;
            sval = clampd(sval, 0.0, 255.0);
            uint8_t v = (uint8_t)(sval + 0.5);
            double an = 0.5 * (sin(A) + 1.0);
            uint8_t alpha = (uint8_t)round(clampd(an, 0.0, 1.0) * 255.0);

            /* write into new_row according to byte order and bytespp */
            uint8_t *p = new_row + (size_t)x * bytes_per_pixel;
            if (bytes_per_pixel >= 4) {
                if (big_end) { p[0] = alpha; p[1] = v; p[2] = v; p[3] = v; }
                else         { p[0] = v; p[1] = v; p[2] = v; p[3] = alpha; }
            } else if (bytes_per_pixel == 3) {
                p[0] = v; p[1] = v; p[2] = v;
            } else {
                for (int b=0;b<bytes_per_pixel;++b) p[b]=0;
            }
        }

        /* advance head (new row becomes top), visualize ring by mapping ring rows to screen rows 0..scr_h-1
           mapping rule: row at index head is y=0 (top), head-1 -> y=1, ..., wrapping.
        */
        head = (head + 1) % scr_h;

        /* copy ring content into XImage line-by-line in correct order */
        uint8_t *dst_base = (uint8_t*)xim->data;
        for (int y = 0; y < scr_h; ++y) {
            /* ring index for y: (head - 1 - y) mod scr_h  so newest (just written at head-1) is y=0 */
            int idx = head - 1 - y;
            if (idx < 0) idx += scr_h;
            uint8_t *src_row = ring + (size_t)idx * bytes_per_row;
            uint8_t *dst_row = dst_base + (size_t)y * (size_t)xim->bytes_per_line;
            /* copy row data (bytes_per_row may be less than xim->bytes_per_line) */
            memcpy(dst_row, src_row, bytes_per_row);
            /* if XImage stride > row bytes, zero remaining bytes in that scanline */
            size_t rest = (size_t)xim->bytes_per_line - bytes_per_row;
            if (rest > 0) memset(dst_row + bytes_per_row, 0, rest);
        }

        /* push to screen */
        XShmPutImage(dpy, overlay, gc, xim, 0,0,0,0, scr_w, scr_h, False);
        XFlush(dpy);

        /* basic event handling */
        while (XPending(dpy)) {
            XEvent ev; XNextEvent(dpy, &ev);
            if (ev.type == KeyPress) {
                KeySym ks = XLookupKeysym(&ev.xkey, 0);
                if (ks == XK_q || ks == XK_Q) running = 0;
                if (ks == XK_space) {
                    /* immediate advance an extra line */
                    head = (head + 1) % scr_h;
                }
            }
        }

        frame++;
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

