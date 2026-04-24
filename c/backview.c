// overlay_alpha_boost.c
// Compile: gcc -O2 -o overlay_alpha_boost overlay_alpha_boost.c -lX11 -lXext -lXrender -lm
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
#include <math.h>

static volatile int running = 1;
static void handle_sigint(int _) { (void)_; running = 0; }

static uint8_t xor_state = 0x00;

/* Configuration spaces */
static const uint8_t base_values[] = {0x55, 0xAA, 0x33, 0xCC};
static const int rotations[] = {0,1,2,3,4};
enum xor_strategy { XSTR_ALL_CHANNELS, XSTR_COORDS, XSTR_PREVPIXEL };
static const enum xor_strategy xor_strategies[] = { XSTR_ALL_CHANNELS, XSTR_COORDS, XSTR_PREVPIXEL };
enum alpha_mode { AM_OR_BASE, AM_XOR_BASE, AM_CONST_255 };
static const enum alpha_mode alpha_modes[] = { AM_OR_BASE, AM_XOR_BASE, AM_CONST_255 };

/* Helper rotate-left */
static inline uint8_t rol(uint8_t v, int r) { if (!r) return v; return (uint8_t)((v << r) | (v >> (8 - r))); }

/* Pattern generator with alpha boost factor parameter k and focus geometry */
static inline void pattern_rgba_boost(unsigned x, unsigned y,
                                      uint8_t base,
                                      int rot_r, int rot_g, int rot_b,
                                      enum xor_strategy xstrat,
                                      enum alpha_mode amode,
                                      uint8_t prev_pixel,
                                      int focus_present,
                                      int fx, int fy, unsigned fw, unsigned fh,
                                      double k_boost,
                                      uint8_t *r, uint8_t *g, uint8_t *b, uint8_t *a)
{
    uint8_t rr = rol(base, rot_r);
    uint8_t gg = rol(base, rot_g);
    uint8_t bb = rol(base, rot_b);

    uint8_t local = xor_state;

    switch (xstrat) {
        case XSTR_ALL_CHANNELS: local ^= rr; local ^= gg; local ^= bb; break;
        case XSTR_COORDS: local ^= (uint8_t)(x & 0xFF); local ^= (uint8_t)(y & 0xFF); break;
        case XSTR_PREVPIXEL: local ^= prev_pixel; break;
    }

    rr ^= local; gg ^= local; bb ^= local;

    uint8_t alpha = 0;
    switch (amode) {
        case AM_OR_BASE: alpha = (uint8_t)(local | base); break;
        case AM_XOR_BASE: alpha = (uint8_t)(local ^ base); break;
        case AM_CONST_255: alpha = 0xFF; break;
    }

    /* If focus present and pixel is inside focus, apply n*log(n) boost to alpha.
       n is normalized distance from focus center in [0,1]. */
    if (focus_present && fw > 0 && fh > 0) {
        if ((unsigned)x >= (unsigned)fx && (unsigned)x < (unsigned)(fx + fw) &&
            (unsigned)y >= (unsigned)fy && (unsigned)y < (unsigned)(fy + fh)) {
            /* compute normalized coordinates relative to focus center */
            double cx = fx + ((double)fw) * 0.5;
            double cy = fy + ((double)fh) * 0.5;
            double dx = ((double)x) - cx;
            double dy = ((double)y) - cy;
            /* normalize by maximal half-diagonal so n in [0,1] */
            double half_w = fw * 0.5;
            double half_h = fh * 0.5;
            double maxr = sqrt(half_w*half_w + half_h*half_h);
            double dist = sqrt(dx*dx + dy*dy);
            double n = dist / (maxr > 0.0 ? maxr : 1.0);
            if (n < 0.0) n = 0.0;
            if (n > 1.0) n = 1.0;
            /* use smooth n*log(1+n) to avoid negative values at n=0 */
            double nlog = (n > 0.0) ? (n * log(1.0 + n)) : 0.0;
            double factor = 1.0 + k_boost * nlog;
            double new_alpha = (double)alpha * factor;
            if (new_alpha > 255.0) new_alpha = 255.0;
            alpha = (uint8_t)(new_alpha + 0.5);
        }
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

/* Compute root geometry */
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

/* Forwarding helpers (pointer/key) */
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
    double k_boost = 4.0; /* Verstärkungsfaktor, anpassbar via -k <value> */
    for (int i=1;i<argc;++i) {
        if (!strcmp(argv[i], "-a")) auto_mode = 1;
        else if (!strcmp(argv[i], "-k") && i+1<argc) { k_boost = atof(argv[++i]); if (k_boost < 0.0) k_boost = 0.0; }
    }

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

    if (want_forwarding) XSelectInput(dpy, root, SubstructureNotifyMask);

    size_t nbases = sizeof(base_values)/sizeof(base_values[0]);
    size_t nrots = sizeof(rotations)/sizeof(rotations[0]);
    size_t nxstr = sizeof(xor_strategies)/sizeof(xor_strategies[0]);
    size_t nam = sizeof(alpha_modes)/sizeof(alpha_modes[0]);

    size_t idx_base = 0, idx_rot = 1, idx_xstr = 0, idx_am = 0;
    uint8_t prev_pixel_byte = 0x00;

    while (running) {
        Window focus; int revert;
        XGetInputFocus(dpy, &focus, &revert);
        int have_focus_geo = 0;
        int fx=0, fy=0; unsigned fw=0, fh=0;
        if (focus != None && focus != PointerRoot) {
            if (get_window_root_geometry(dpy, focus, &fx, &fy, &fw, &fh)) have_focus_geo = 1;
        }

        uint8_t *dst = (uint8_t*)xim->data;
        xor_state = 0x00;
        prev_pixel_byte = 0x00;

        uint8_t cur_base = base_values[idx_base % nbases];
        int rot_r = rotations[idx_rot % nrots];
        int rot_g = rotations[(idx_rot+1) % nrots];
        int rot_b = rotations[(idx_rot+2) % nrots];
        enum xor_strategy cur_xstr = xor_strategies[idx_xstr % nxstr];
        enum alpha_mode cur_am = alpha_modes[idx_am % nam];

        for (int y = 0; y < scr_h; ++y) {
            for (int x = 0; x < scr_w; ++x) {
                uint8_t r=0,g=0,b=0,a=0;
                pattern_rgba_boost((unsigned)x,(unsigned)y,
                                    cur_base, rot_r, rot_g, rot_b,
                                    cur_xstr, cur_am, prev_pixel_byte,
                                    have_focus_geo, fx, fy, fw, fh,
                                    k_boost,
                                    &r,&g,&b,&a);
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

        while (XPending(dpy)) {
            XEvent ev;
            XNextEvent(dpy, &ev);
            if (!want_forwarding) {
                if (ev.type == Expose) { }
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
                    if (ev.type == KeyPress) {
                        if (ks == XK_space) {
                            idx_am++; if (idx_am >= nam) { idx_am = 0; idx_xstr++; }
                            if (idx_xstr >= nxstr) { idx_xstr = 0; idx_rot++; }
                            if (idx_rot >= nrots) { idx_rot = 0; idx_base++; }
                            if (idx_base >= nbases) idx_base = 0;
                        } else if (ks == XK_q || ks == XK_Q) {
                            running = 0;
                        } else {
                            forward_key_event(dpy, &ev);
                        }
                    }
                    break;
                }
                default: break;
            }
        }

        if (auto_mode) {
            idx_am++; if (idx_am >= nam) { idx_am = 0; idx_xstr++; }
            if (idx_xstr >= nxstr) { idx_xstr = 0; idx_rot++; }
            if (idx_rot >= nrots) { idx_rot = 0; idx_base++; }
            if (idx_base >= nbases) idx_base = 0;
        }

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

