// overlay_forward_input.c
// Compile: gcc -O2 -o overlay_forward_input overlay_forward_input.c -lX11 -lXext -lXrender -lm
// Run: ./overlay_forward_input
#define _GNU_SOURCE
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#include <X11/extensions/shape.h>
#include <X11/extensions/XShm.h>
#include <X11/extensions/Xext.h>
#include <X11/extensions/Xrender.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <signal.h>
#include <time.h>

static volatile int running = 1;
static void handle_sigint(int _) { (void)_; running = 0; }

/* Deterministic pattern generator using 0b01010101 (0x55).
   Iterative XOR (durchiterieren) is implemented as a running state
   that is updated for each pixel in scanline order. That state is used
   to XOR channels and to produce alpha. No randomness used. */

static uint8_t xor_state = 0x00; /* running XOR state across pixels */

/* Called once per pixel in scanline order */
static inline void pattern_rgba_iter(unsigned x, unsigned y, uint8_t *r, uint8_t *g, uint8_t *b, uint8_t *a) {
    (void)x; (void)y;
    const uint8_t base = 0x55;        /* 0b01010101 */
    uint8_t rr = base;                 /* red = base */
    uint8_t gg = (uint8_t)((base << 1) | (base >> 7)); /* green = rotate-left 1 */
    uint8_t bb = (uint8_t)((base << 2) | (base >> 6)); /* blue = rotate-left 2 */

    /* Update running XOR state: fold channels into state */
    xor_state ^= rr;
    xor_state ^= gg;
    xor_state ^= bb;

    /* Apply iterative XOR to channels so pattern evolves across pixels */
    rr ^= xor_state;
    gg ^= xor_state;
    bb ^= xor_state;

    /* Alpha is base OR the running XOR state (as requested earlier) */
    uint8_t alpha = (uint8_t)(xor_state | base);

    *r = rr; *g = gg; *b = bb; *a = alpha;
}

/* Find 32-bit ARGB visual */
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

/* Compute root coordinates of a window by walking parents (best-effort) */
static int get_window_root_geometry(Display *dpy, Window w, int *out_x, int *out_y, unsigned *out_w, unsigned *out_h) {
    if (!dpy || w == None) return 0;
    XWindowAttributes wa;
    if (!XGetWindowAttributes(dpy, w, &wa)) return 0;
    int tx = wa.x, ty = wa.y;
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
    *out_x = tx; *out_y = ty; *out_w = wa.width; *out_h = wa.height;
    return 1;
}

/* Forward a Button or Motion event to target window */
static void forward_pointer_event(Display *dpy, XEvent *evt, Window target, int root_x, int root_y) {
    if (!dpy || !evt) return;
    XEvent ne = *evt;
    if (ne.type == ButtonPress || ne.type == ButtonRelease || ne.type == MotionNotify) {
        XButtonEvent *be = (XButtonEvent*)&ne;
        Window child;
        int tx=0, ty=0;
        XTranslateCoordinates(dpy, RootWindow(dpy, DefaultScreen(dpy)), target, root_x, root_y, &tx, &ty, &child);
        be->window = target;
        be->x = tx; be->y = ty;
        be->x_root = root_x; be->y_root = root_y;
        be->send_event = True;
        XSendEvent(dpy, target, True, ButtonPressMask|ButtonReleaseMask|PointerMotionMask, &ne);
        XFlush(dpy);
    }
}

/* Forward a Key event to the window with input focus */
static void forward_key_event(Display *dpy, XEvent *evt) {
    if (!dpy || !evt) return;
    XKeyEvent *ke = (XKeyEvent*)evt;
    Window focus; int revert;
    XGetInputFocus(dpy, &focus, &revert);
    if (focus == None || focus == PointerRoot) return;
    XEvent ne = *evt;
    ne.xkey.window = focus;
    ne.xkey.send_event = True;
    XSendEvent(dpy, focus, True, KeyPressMask|KeyReleaseMask, &ne);
    XFlush(dpy);
}

int main(void) {
    signal(SIGINT, handle_sigint);

    Display *dpy = XOpenDisplay(NULL);
    if (!dpy) { fprintf(stderr, "XOpenDisplay failed\n"); return 1; }

    int shape_ev = 0, shape_err = 0;
    int have_shape = XShapeQueryExtension(dpy, &shape_ev, &shape_err);

    int shm_maj=0, shm_min=0; Bool shm_pix = 0;
    if (!XShmQueryVersion(dpy, &shm_maj, &shm_min, &shm_pix)) {
        fprintf(stderr, "XShm not available\n"); XCloseDisplay(dpy); return 1;
    }

    XVisualInfo vinfo;
    if (!find_argb_visual(dpy, &vinfo)) {
        fprintf(stderr, "No 32-bit ARGB visual\n"); XCloseDisplay(dpy); return 1;
    }

    int scr = DefaultScreen(dpy);
    Window root = RootWindow(dpy, scr);
    int scr_w = DisplayWidth(dpy, scr), scr_h = DisplayHeight(dpy, scr);

    Colormap col = XCreateColormap(dpy, root, vinfo.visual, AllocNone);
    XSetWindowAttributes swa;
    swa.colormap = col; swa.background_pixel = 0; swa.border_pixel = 0;
    swa.override_redirect = True;

    int want_forwarding = 1;
    Window overlay = XCreateWindow(dpy, root, 0, 0, scr_w, scr_h, 0,
                                   vinfo.depth, InputOutput, vinfo.visual,
                                   CWColormap | CWBackPixel | CWBorderPixel | CWOverrideRedirect,
                                   &swa);
    if (!overlay) { fprintf(stderr,"XCreateWindow failed\n"); XCloseDisplay(dpy); return 1; }

    if (have_shape) {
        XShapeCombineMask(dpy, overlay, ShapeInput, 0, 0, None, ShapeSet);
        want_forwarding = 0;
    } else {
        XSelectInput(dpy, overlay, ButtonPressMask | ButtonReleaseMask | PointerMotionMask | KeyPressMask | KeyReleaseMask | ExposureMask);
        want_forwarding = 1;
    }

    XMapWindow(dpy, overlay);
    XRaiseWindow(dpy, overlay);
    XFlush(dpy);

    XShmSegmentInfo shminfo;
    XImage *xim = XShmCreateImage(dpy, vinfo.visual, vinfo.depth, ZPixmap, NULL, &shminfo, scr_w, scr_h);
    if (!xim) { fprintf(stderr,"XShmCreateImage failed\n"); XDestroyWindow(dpy, overlay); XCloseDisplay(dpy); return 1; }
    size_t shmsize = xim->bytes_per_line * xim->height;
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

    if (want_forwarding) {
        XSelectInput(dpy, root, SubstructureNotifyMask);
    }

    /* Main loop */
    while (running) {
        Window focus; int revert;
        XGetInputFocus(dpy, &focus, &revert);
        int have_focus_geo = 0;
        int fx=0, fy=0; unsigned fw=0, fh=0;
        if (focus != None && focus != PointerRoot) {
            if (get_window_root_geometry(dpy, focus, &fx, &fy, &fw, &fh)) have_focus_geo = 1;
        }

        uint8_t *dst = (uint8_t*)xim->data;

        /* Reset xor_state at start of each frame so iteration is per-frame.
           Remove reset if you want continuous state across frames. */
        xor_state = 0x00;

        for (int y = 0; y < scr_h; ++y) {
            for (int x = 0; x < scr_w; ++x) {
                int in_focus = 0;
                if (have_focus_geo) {
                    if ((unsigned)x >= (unsigned)fx && (unsigned)x < (unsigned)(fx + fw) &&
                        (unsigned)y >= (unsigned)fy && (unsigned)y < (unsigned)(fy + fh)) in_focus = 1;
                }
                uint8_t r=0,g=0,b=0,a=0;
                if (!in_focus) {
                    pattern_rgba_iter((unsigned)x, (unsigned)y, &r, &g, &b, &a);
                }
                if (bytespp >= 4) {
                    if (big_end) { dst[0]=a; dst[1]=r; dst[2]=g; dst[3]=b; }
                    else         { dst[0]=b; dst[1]=g; dst[2]=r; dst[3]=a; }
                } else if (bytespp == 3) { dst[0]=r; dst[1]=g; dst[2]=b; }
                else { for (int i=0;i<bytespp;++i) dst[i]=0; }
                dst += bytespp;
            }
        }

        XShmPutImage(dpy, overlay, gc, xim, 0,0,0,0, scr_w, scr_h, False);
        XFlush(dpy);

        while (XPending(dpy)) {
            XEvent ev;
            XNextEvent(dpy, &ev);
            if (!want_forwarding) {
                if (ev.type == Expose) { }
                continue;
            }
            switch (ev.type) {
                case ButtonPress:
                case ButtonRelease:
                case MotionNotify: {
                    int rx=0, ry=0;
                    Window root_ret, child;
                    int winx, winy;
                    unsigned mask;
                    if (XQueryPointer(dpy, overlay, &root_ret, &child, &rx, &ry, &winx, &winy, &mask)) {
                        Window target = None;
                        if (child != None) target = child; else target = root;
                        if (target == None) target = root;
                        forward_pointer_event(dpy, &ev, target, rx, ry);
                    }
                    break;
                }
                case KeyPress:
                case KeyRelease:
                    forward_key_event(dpy, &ev);
                    break;
                default:
                    break;
            }
        }

        /* optional throttle */
        // usleep(20000);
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

