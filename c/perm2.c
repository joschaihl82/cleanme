// overlay_permutations.c
// Compile: gcc -O2 -o overlay_permutations overlay_permutations.c -lX11 -lXext -lXrender -lm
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
#include <string.h>

static volatile int running = 1;
static void handle_sigint(int _) { (void)_; running = 0; }

static uint8_t xor_state = 0x00;

/* Configuration spaces to permute */
static const uint8_t base_values[] = {0x55, 0xAA, 0x33, 0xCC, 0xF0, 0x0F, 0xFF, 0x00};
static const int rotations[] = {1,2,3,4,5,6,7,0}; /* 0 means no rotation */
enum xor_strategy { XSTR_ALL_CHANNELS, XSTR_R_ONLY, XSTR_G_ONLY, XSTR_B_ONLY, XSTR_COORDS, XSTR_PREVPIXEL };
static const enum xor_strategy xor_strategies[] = { XSTR_ALL_CHANNELS, XSTR_R_ONLY, XSTR_G_ONLY, XSTR_B_ONLY, XSTR_COORDS, XSTR_PREVPIXEL };
enum alpha_mode { AM_OR_BASE, AM_AND_BASE, AM_XOR_BASE, AM_CONST_255, AM_INVERT_XOR };
static const enum alpha_mode alpha_modes[] = { AM_OR_BASE, AM_AND_BASE, AM_XOR_BASE, AM_CONST_255, AM_INVERT_XOR };

/* Helpers */
static inline uint8_t rol(uint8_t v, int r) { if (!r) return v; return (uint8_t)((v << r) | (v >> (8 - r))); }

/* Pattern generator that accepts permutation indices */
static inline void pattern_rgba_perm(unsigned x, unsigned y,
                                     uint8_t base,
                                     int rot_r, int rot_g, int rot_b,
                                     enum xor_strategy xstrat,
                                     enum alpha_mode amode,
                                     uint8_t prev_pixel,
                                     uint8_t *r, uint8_t *g, uint8_t *b, uint8_t *a) {
    uint8_t rr = rol(base, rot_r);
    uint8_t gg = rol(base, rot_g);
    uint8_t bb = rol(base, rot_b);

    /* local running state derived from global xor_state and coordinates for determinism per-frame */
    uint8_t local = xor_state;

    switch (xstrat) {
        case XSTR_ALL_CHANNELS:
            local ^= rr; local ^= gg; local ^= bb;
            break;
        case XSTR_R_ONLY:
            local ^= rr;
            break;
        case XSTR_G_ONLY:
            local ^= gg;
            break;
        case XSTR_B_ONLY:
            local ^= bb;
            break;
        case XSTR_COORDS:
            local ^= (uint8_t)(x & 0xFF); local ^= (uint8_t)(y & 0xFF);
            break;
        case XSTR_PREVPIXEL:
            local ^= prev_pixel;
            break;
    }

    rr ^= local; gg ^= local; bb ^= local;

    uint8_t alpha = 0;
    switch (amode) {
        case AM_OR_BASE: alpha = (uint8_t)(local | base); break;
        case AM_AND_BASE: alpha = (uint8_t)(local & base); break;
        case AM_XOR_BASE: alpha = (uint8_t)(local ^ base); break;
        case AM_CONST_255: alpha = 0xFF; break;
        case AM_INVERT_XOR: alpha = (uint8_t)(~local); break;
    }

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

/* geometry helper */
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

/* Forward pointer and key events as in original program */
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

int main(int argc, char **argv) {
    signal(SIGINT, handle_sigint);
    int auto_mode = 0;
    for (int i=1;i<argc;++i) if (!strcmp(argv[i], "-a")) auto_mode = 1;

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

    /* Permutation state indices */
    size_t nbases = sizeof(base_values)/sizeof(base_values[0]);
    size_t nrots = sizeof(rotations)/sizeof(rotations[0]);
    size_t nxstr = sizeof(xor_strategies)/sizeof(xor_strategies[0]);
    size_t nam = sizeof(alpha_modes)/sizeof(alpha_modes[0]);

    size_t idx_base = 0, idx_rot_r = 0, idx_rot_g = 1, idx_rot_b = 2, idx_xstr = 0, idx_am = 0;

    /* previous pixel byte to allow PREVPIXEL strategy */
    uint8_t prev_pixel_byte = 0x00;

    while (running) {
        /* derive current permutation from indices */
        uint8_t cur_base = base_values[idx_base];
        int rot_r = rotations[idx_rot_r % nrots];
        int rot_g = rotations[idx_rot_g % nrots];
        int rot_b = rotations[idx_rot_b % nrots];
        enum xor_strategy cur_xstr = xor_strategies[idx_xstr % nxstr];
        enum alpha_mode cur_am = alpha_modes[idx_am % nam];

        /* Reset per-frame running state for determinism */
        xor_state = 0x00;
        prev_pixel_byte = 0x00;

        uint8_t *dst = (uint8_t*)xim->data;
        for (int y = 0; y < scr_h; ++y) {
            for (int x = 0; x < scr_w; ++x) {
                uint8_t r=0,g=0,b=0,a=0;
                pattern_rgba_perm((unsigned)x, (unsigned)y,
                                  cur_base, rot_r, rot_g, rot_b,
                                  cur_xstr, cur_am, prev_pixel_byte,
                                  &r,&g,&b,&a);

                /* store prev_pixel_byte as simple mix of channels for PREVPIXEL usage */
                prev_pixel_byte = (uint8_t)((r ^ g ^ b) & 0xFF);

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

        /* input handling and forwarding */
        while (XPending(dpy)) {
            XEvent ev;
            XNextEvent(dpy, &ev);
            if (!want_forwarding) {
                if (ev.type == Expose) { }
                /* allow local controls via key events even if input shape used */
            }
            switch (ev.type) {
                case ButtonPress:
                case ButtonRelease:
                case MotionNotify: {
                    if (!have_shape && want_forwarding) {
                        int rx=0, ry=0;
                        Window root_ret, child;
                        int winx, winy;
                        unsigned mask;
                        if (XQueryPointer(dpy, overlay, &root_ret, &child, &rx, &ry, &winx, &winy, &mask)) {
                            Window target = (child != None) ? child : root;
                            if (target == None) target = root;
                            forward_pointer_event(dpy, &ev, target, rx, ry);
                        }
                    }
                    break;
                }
                case KeyPress:
                case KeyRelease: {
                    XKeyEvent *k = &ev.xkey;
                    KeySym ks = XLookupKeysym(k, 0);
                    /* Space to advance permutation, q to quit */
                    if (ev.type == KeyPress) {
                        if (ks == XK_space) {
                            /* advance combination lexicographically */
                            idx_am++;
                            if (idx_am >= nam) { idx_am = 0; idx_xstr++; }
                            if (idx_xstr >= nxstr) { idx_xstr = 0; idx_rot_b++; }
                            if (idx_rot_b >= nrots) { idx_rot_b = 0; idx_rot_g++; }
                            if (idx_rot_g >= nrots) { idx_rot_g = 0; idx_rot_r++; }
                            if (idx_rot_r >= nrots) { idx_rot_r = 0; idx_base++; }
                            if (idx_base >= nbases) { idx_base = 0; }
                        } else if (ks == XK_q || ks == XK_Q) {
                            running = 0;
                        } else {
                            forward_key_event(dpy, &ev);
                        }
                    }
                    break;
                }
                default:
                    break;
            }
        }

        if (auto_mode) {
            /* advance automatically one step */
            idx_am++;
            if (idx_am >= nam) { idx_am = 0; idx_xstr++; }
            if (idx_xstr >= nxstr) { idx_xstr = 0; idx_rot_b++; }
            if (idx_rot_b >= nrots) { idx_rot_b = 0; idx_rot_g++; }
            if (idx_rot_g >= nrots) { idx_rot_g = 0; idx_rot_r++; }
            if (idx_rot_r >= nrots) { idx_rot_r = 0; idx_base++; }
            if (idx_base >= nbases) { idx_base = 0; }
        }

        /* throttle to avoid full CPU burn when desired */
        usleep(20000);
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
