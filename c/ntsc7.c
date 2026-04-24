// overlay_lines_scan.c
// Compile: gcc -O2 -o overlay_lines_scan overlay_lines_scan.c -lX11 -lXext -lXrender -lm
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
#include <time.h>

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

/* best-effort root geometry (used if needed) */
static int get_window_root_geometry(Display *dpy, Window w, int *out_x, int *out_y, unsigned *out_w, unsigned *out_h) {
    if (!dpy || w == None || !out_x || !out_y || !out_w || !out_h) return 0;
    XWindowAttributes wa;
    if (!XGetWindowAttributes(dpy, w, &wa)) return 0;
    long tx = wa.x, ty = wa.y; unsigned width = wa.width, height = wa.height;
    Window cur = w;
    while (1) {
        Window root_ret, parent, *children; unsigned nchildren;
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

/* smoothstep */
static inline double smoothstep(double a, double b, double v) {
    if (v <= a) return 0.0;
    if (v >= b) return 1.0;
    double t = (v - a) / (b - a);
    return t * t * (3.0 - 2.0 * t);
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

    /* scanning parameters */
    int offset_y = 0;               /* vertical offset that moves down by +1 each frame and wraps */
    double time = 0.0;
    const double dt = 1.0/60.0;     /* timestep */
    double speed = 80.0;            /* horizontal scan speed (pixels per second) */
    double phase_per_line = 0.12;   /* per-line phase offset to create diagonal wave */
    double scan_width = 120.0;      /* width of bright scan region in pixels (soft) */

    /* simple visual rotation/bases retained for variety */
    const uint8_t base_values[] = {0x55,0xAA,0x33};
    const int rotations[] = {0,1,2};
    size_t idx_base = 0, idx_rot = 0;

    while (running) {
        /* update time and vertical offset */
        time += dt;
        offset_y += 1;
        if (offset_y >= scr_h) offset_y = 0;

        /* compute horizontal scan head (moves right, wraps) */
        double head = fmod(time * speed, (double)scr_w);

        /* render */
        uint8_t *dst = (uint8_t*)xim->data;
        uint8_t cur_base = base_values[idx_base % (sizeof(base_values)/sizeof(base_values[0]))];
        int rot_r = rotations[idx_rot % (sizeof(rotations)/sizeof(rotations[0]))];
        int rot_g = rotations[(idx_rot+1) % (sizeof(rotations)/sizeof(rotations[0]))];
        int rot_b = rotations[(idx_rot+2) % (sizeof(rotations)/sizeof(rotations[0]))];

        for (int y = 0; y < scr_h; ++y) {
            /* determine whether this row is considered a scan-line (spacing=1 -> every row) */
            int line_index = y; /* with spacing 1 it's simply y */
            /* per-line phase */
            double line_phase = line_index * phase_per_line;
            for (int x = 0; x < scr_w; ++x) {
                /* compute deterministic BW color for visual consistency (optional) */
                uint8_t rr = (uint8_t)cur_base, gg = (uint8_t)cur_base, bb = (uint8_t)cur_base;
                uint8_t bw = 0xFF; /* keep white lines; background also white but alpha controls visibility */

                /* compute horizontal distance from moving head with per-line phase */
                double hx = (double)x - (head + line_phase);
                /* wrap hx so scanning wraps horizontally smoothly */
                if (hx < -(double)scr_w*0.5) hx += (double)scr_w;
                if (hx >  (double)scr_w*0.5) hx -= (double)scr_w;

                /* alpha profile: a bell around hx==0 of width scan_width */
                double d = fabs(hx) / (scan_width * 0.5); /* 0 at center, 1 at half-width edge */
                double a = 0.0;
                if (d < 1.0) {
                    /* use smooth falloff (cosine) */
                    a = 0.5 * (1.0 + cos(M_PI * d)); /* 1..0 */
                    /* soften center */
                    a = smoothstep(0.0, 1.0, a);
                } else {
                    a = 0.0;
                }

                /* vertical position relative to offset_y produces moving band:
                   only lines whose (y + scr_h - offset_y) % scr_h are considered 'active' blending rows,
                   but with spacing 1 every row is active; we optionally reduce alpha for rows not aligned
                   to current offset to create downward movement effect.
                */
                int delta = y - offset_y;
                if (delta < 0) delta += scr_h;
                /* compute a vertical envelope: rows near offset_y have full alpha, others attenuated */
                double venv = 1.0 - (double)delta / (double)scr_h; /* 1 at offset_y, ->0 to bottom */
                if (venv < 0.0) venv = 0.0;

                /* final alpha = a * venv scaled to 0..255 */
                double final_a = a * venv;
                if (final_a < 0.0) final_a = 0.0; if (final_a > 1.0) final_a = 1.0;
                uint8_t alpha = (uint8_t)round(final_a * 255.0);

                /* keep BW color white where alpha > 0, else transparent */
                uint8_t out_bw = (alpha > 0) ? 255 : 0;

                if (bytespp >= 4) {
                    if (big_end) { dst[0] = alpha; dst[1] = out_bw; dst[2] = out_bw; dst[3] = out_bw; }
                    else         { dst[0] = out_bw; dst[1] = out_bw; dst[2] = out_bw; dst[3] = alpha; }
                } else if (bytespp == 3) {
                    dst[0] = out_bw; dst[1] = out_bw; dst[2] = out_bw;
                } else {
                    for (int i=0;i<bytespp;++i) dst[i] = 0;
                }
                dst += bytespp;
            }
        }

        XShmPutImage(dpy, overlay, gc, xim, 0,0,0,0, scr_w, scr_h, False);
        XFlush(dpy);

        /* handle events */
        while (XPending(dpy)) {
            XEvent ev; XNextEvent(dpy, &ev);
            if (ev.type == KeyPress) {
                KeySym ks = XLookupKeysym(&ev.xkey, 0);
                if (ks == XK_q || ks == XK_Q) running = 0;
                if (ks == XK_space) { idx_rot++; if (idx_rot >= (sizeof(rotations)/sizeof(rotations[0]))) { idx_rot = 0; idx_base++; if (idx_base >= (sizeof(base_values)/sizeof(base_values[0]))) idx_base = 0; } }
            }
        }

        usleep((useconds_t)(dt * 1e6));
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

