// overlay_moving_bar.c
// Compile: gcc -O2 -o overlay_moving_bar overlay_moving_bar.c -lX11 -lXext -lXrender -lm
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
#include <time.h>

static volatile int running = 1;
static void handle_sigint(int _) { (void)_; running = 0; }

/* rotate-left helper */
static inline uint8_t rol(uint8_t v, int r) { if (!r) return v; return (uint8_t)((v << r) | (v >> (8 - r))); }

/* Best-effort: walk up parent chain to get window geometry in root coords */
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

/* NTSC-like alpha modulation (used inside focus) */
static inline uint8_t compute_alpha_ntsc(int x,int y,int fx,int fy,unsigned fw,unsigned fh,
                                         uint8_t base,uint8_t xor_state,
                                         double k_boost,double pixel_strength,double scan_freq)
{
    if (!(fw>0 && fh>0 && (unsigned)x >= (unsigned)fx && (unsigned)x < (unsigned)(fx+fw) &&
          (unsigned)y >= (unsigned)fy && (unsigned)y < (unsigned)(fy+fh))) {
        return (uint8_t)(xor_state | base);
    }

    double rel_y = ((double)y - (double)fy) / (double)fh;
    if (rel_y < 0.0) rel_y = 0.0; if (rel_y > 1.0) rel_y = 1.0;
    double vert = 0.5 + 0.5 * sin(2.0 * M_PI * scan_freq * rel_y - M_PI_2);

    double rel_x = ((double)x - (double)fx) / (double)fw;
    if (rel_x < 0.0) rel_x = 0.0; if (rel_x > 1.0) rel_x = 1.0;
    double horiz = 0.5 + 0.5 * sin(2.0 * M_PI * (rel_x * scan_freq * 2.0 + rel_y * 3.0));

    double sample = vert * (1.0 - pixel_strength) + (vert * horiz) * pixel_strength;

    double cx = fx + fw * 0.5;
    double cy = fy + fh * 0.5;
    double dx = (double)x - cx;
    double dy = (double)y - cy;
    double maxr = sqrt((fw * 0.5)*(fw * 0.5) + (fh * 0.5)*(fh * 0.5));
    double dist = sqrt(dx*dx + dy*dy);
    double n = (maxr > 0.0) ? (dist / maxr) : 0.0;
    if (n < 0.0) n = 0.0; if (n > 1.0) n = 1.0;
    double nlog = (n > 0.0) ? (n * log(1.0 + n)) : 0.0;
    double radial = 1.0 + k_boost * nlog;

    double mod = sample * radial;
    if (mod < 0.0) mod = 0.0;

    double base_alpha = (double)(xor_state | base);
    double new_alpha = base_alpha * mod;
    uint8_t out_alpha;
    if (mod >= 0.95) out_alpha = 0xFF;
    else if (mod <= 0.05) out_alpha = 0x00;
    else { if (new_alpha > 255.0) new_alpha = 255.0; out_alpha = (uint8_t)(new_alpha + 0.5); }
    return out_alpha;
}

/* deterministic BW pixel generation helper */
static inline uint8_t compute_bw_pixel(uint8_t base,int rot_r,int rot_g,int rot_b,uint8_t *out_xstate) {
    uint8_t rr = rol(base, rot_r);
    uint8_t gg = rol(base, rot_g);
    uint8_t bb = rol(base, rot_b);
    uint8_t xs = 0x00;
    xs ^= rr; xs ^= gg; xs ^= bb;
    rr ^= xs; gg ^= xs; bb ^= xs;
    *out_xstate = xs;
    int lum = (int)(((uint32_t)rr * 2126 + (uint32_t)gg * 7152 + (uint32_t)bb * 722) / 10000);
    return (lum >= 128) ? 255 : 0;
}

/* forward pointer/key */
static void forward_pointer_event(Display *dpy, XEvent *evt, Window target, int root_x, int root_y) {
    if (!dpy || !evt) return;
    XEvent ne = *evt;
    if (ne.type == ButtonPress || ne.type == ButtonRelease || ne.type == MotionNotify) {
        XButtonEvent *be = (XButtonEvent*)&ne;
        Window child; int tx=0, ty=0;
        XTranslateCoordinates(dpy, RootWindow(dpy, DefaultScreen(dpy)), target, root_x, root_y, &tx, &ty, &child);
        be->window = target; be->x = tx; be->y = ty; be->x_root = root_x; be->y_root = root_y; be->send_event = True;
        XSendEvent(dpy, target, True, ButtonPressMask|ButtonReleaseMask|PointerMotionMask, &ne);
        XFlush(dpy);
    }
}

static void forward_key_event(Display *dpy, XEvent *evt) {
    if (!dpy || !evt) return;
    XKeyEvent *ke = (XKeyEvent*)evt;
    Window focus; int revert;
    XGetInputFocus(dpy, &focus, &revert);
    if (focus==None || focus==PointerRoot) return;
    XEvent ne = *evt; ne.xkey.window = focus; ne.xkey.send_event = True;
    XSendEvent(dpy, focus, True, KeyPressMask|KeyReleaseMask, &ne); XFlush(dpy);
}

int main(void) {
    signal(SIGINT, handle_sigint);

    Display *dpy = XOpenDisplay(NULL);
    if (!dpy) { fprintf(stderr,"XOpenDisplay failed\n"); return 1; }

    int shape_ev=0, shape_err=0;
    int have_shape = XShapeQueryExtension(dpy, &shape_ev, &shape_err);

    int shm_maj=0, shm_min=0; Bool shm_pix=0;
    if (!XShmQueryVersion(dpy, &shm_maj, &shm_min, &shm_pix)) { fprintf(stderr,"XShm not available\n"); XCloseDisplay(dpy); return 1; }

    XVisualInfo vinfo;
    XVisualInfo tmpl; tmpl.screen = DefaultScreen(dpy);
    int nvis=0;
    XVisualInfo *vis = XGetVisualInfo(dpy, VisualScreenMask, &tmpl, &nvis);
    int found = 0;
    for (int i=0;i<nvis;++i) {
        if (vis[i].depth == 32 && (vis[i].visual->class == TrueColor || vis[i].visual->class == DirectColor)) { vinfo = vis[i]; found = 1; break; }
    }
    if (vis) XFree(vis);
    if (!found) { fprintf(stderr,"No 32-bit ARGB visual\n"); XCloseDisplay(dpy); return 1; }

    int scr = DefaultScreen(dpy);
    Window root = RootWindow(dpy, scr);
    int scr_w = DisplayWidth(dpy, scr), scr_h = DisplayHeight(dpy, scr);

    Colormap col = XCreateColormap(dpy, root, vinfo.visual, AllocNone);
    XSetWindowAttributes swa; swa.colormap = col; swa.background_pixel = 0; swa.border_pixel = 0; swa.override_redirect = True;

    Window overlay = XCreateWindow(dpy, root, 0,0, scr_w, scr_h, 0, vinfo.depth, InputOutput, vinfo.visual,
                                   CWColormap|CWBackPixel|CWBorderPixel|CWOverrideRedirect, &swa);
    if (!overlay) { fprintf(stderr,"XCreateWindow failed\n"); XCloseDisplay(dpy); return 1; }

    int want_forwarding = 1;
    if (have_shape) { XShapeCombineMask(dpy, overlay, ShapeInput, 0,0, None, ShapeSet); want_forwarding = 0; }
    else { XSelectInput(dpy, overlay, ButtonPressMask|ButtonReleaseMask|PointerMotionMask|KeyPressMask|KeyReleaseMask|ExposureMask); want_forwarding = 1; }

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

    if (want_forwarding) XSelectInput(dpy, root, SubstructureNotifyMask);

    const uint8_t base_values[] = {0x55,0xAA,0x33};
    const int rotations[] = {0,1,2};
    size_t idx_base = 0, idx_rot = 0;

    /* dynamic NTSC parameters (tuned dynamically earlier; here fixed start values) */
    double cur_k = 8.0;
    double cur_s = 0.7;
    double cur_f = 20.0;
    int cur_t = 128;

    /* bar size */
    const int bar_w = 10;
    const int bar_h = 20;

    /* motion parameters */
    double time_secs = 0.0;
    const double dt = 1.0/50.0; /* approximate timestep per frame for motion */
    double speed_growth = 0.02; /* accelerates over time multiplicatively */
    double base_speed = 1.0;    /* base angular velocity */

    int frame_counter = 0;

    while (running) {
        Window focus; int revert;
        XGetInputFocus(dpy, &focus, &revert);
        int have_focus_geo = 0;
        int fx=0, fy=0; unsigned fw=0, fh=0;
        if (focus != None && focus != PointerRoot) {
            if (get_window_root_geometry(dpy, focus, &fx, &fy, &fw, &fh)) have_focus_geo = 1;
        }

        /* update time and speed (deterministic, no randomness) */
        time_secs += dt;
        double speed_factor = base_speed * (1.0 + speed_growth * (double)frame_counter * dt); /* rises linearly with frame count */
        /* angular phases for horizontal and vertical motion */
        double phase_x = time_secs * speed_factor * 2.0; /* horizontal phase */
        double phase_y = time_secs * speed_factor * 1.3 + 1.0; /* vertical phase slightly different */

        /* compute bar position (sinusoidal) mapped to screen coords */
        double amp_x = (double)(scr_w - bar_w);
        double amp_y = (double)(scr_h - bar_h);

        /* normalized sine in [0..1] */
        double nx = 0.5 * (1.0 + sin(phase_x));
        double ny = 0.5 * (1.0 + sin(phase_y));

        int bar_x = (int)floor(nx * amp_x);
        int bar_y = (int)floor(ny * amp_y);

        /* render frame */
        uint8_t *dst = (uint8_t*)xim->data;
        uint8_t cur_base = base_values[idx_base % (sizeof(base_values)/sizeof(base_values[0]))];
        int rot_r = rotations[idx_rot % (sizeof(rotations)/sizeof(rotations[0]))];
        int rot_g = rotations[(idx_rot+1) % (sizeof(rotations)/sizeof(rotations[0]))];
        int rot_b = rotations[(idx_rot+2) % (sizeof(rotations)/sizeof(rotations[0]))];

        for (int y=0; y<scr_h; ++y) {
            for (int x=0; x<scr_w; ++x) {
                /* base deterministic BW pixel */
                uint8_t xstate = 0x00;
                uint8_t bw = compute_bw_pixel(cur_base, rot_r, rot_g, rot_b, &xstate);

                /* if pixel within moving bar, set BW = 255 (visible), else keep computed BW */
                int in_bar = 0;
                if (x >= bar_x && x < bar_x + bar_w && y >= bar_y && y < bar_y + bar_h) in_bar = 1;
                uint8_t out_bw = in_bar ? 255 : bw;

                /* alpha modulation only: compute NTSC-like alpha inside focus region.
                   Additionally, emphasize bar area by temporarily increasing radial boost locally:
                   when pixel inside bar and inside focus, amplify cur_k slightly. */
                double local_k = cur_k;
                if (in_bar) local_k = cur_k * 1.5;

                uint8_t alpha = compute_alpha_ntsc(x,y, fx,fy,fw,fh, cur_base, xstate, local_k, cur_s, cur_f);

                if (bytespp >= 4) {
                    if (big_end) { dst[0]=alpha; dst[1]=out_bw; dst[2]=out_bw; dst[3]=out_bw; }
                    else         { dst[0]=out_bw; dst[1]=out_bw; dst[2]=out_bw; dst[3]=alpha; }
                } else if (bytespp == 3) { dst[0]=out_bw; dst[1]=out_bw; dst[2]=out_bw; }
                else { for (int i=0;i<bytespp;++i) dst[i]=0; }
                dst += bytespp;
            }
        }

        XShmPutImage(dpy, overlay, gc, xim, 0,0,0,0, scr_w, scr_h, False);
        XFlush(dpy);

        frame_counter++;

        /* event handling: forwarding + simple controls */
        while (XPending(dpy)) {
            XEvent ev; XNextEvent(dpy,&ev);
            switch (ev.type) {
                case ButtonPress: case ButtonRelease: case MotionNotify: {
                    if (!have_shape && want_forwarding) {
                        int rx=0,ry=0,winx,winy; Window root_ret, child; unsigned mask;
                        if (XQueryPointer(dpy, overlay, &root_ret,&child,&rx,&ry,&winx,&winy,&mask)) {
                            Window target = (child!=None) ? child : root;
                            if (target==None) target = root;
                            XEvent ne = ev; XButtonEvent *be=(XButtonEvent*)&ne;
                            int tx=0,ty=0; XTranslateCoordinates(dpy, RootWindow(dpy, DefaultScreen(dpy)), target, rx, ry, &tx, &ty, &child);
                            be->window = target; be->x=tx; be->y=ty; be->x_root=rx; be->y_root=ry; be->send_event=True;
                            XSendEvent(dpy, target, True, ButtonPressMask|ButtonReleaseMask|PointerMotionMask, &ne);
                            XFlush(dpy);
                        }
                    }
                    break;
                }
                case KeyPress: {
                    XKeyEvent *k=&ev.xkey; KeySym ks = XLookupKeysym(k,0);
                    if (ks == XK_space) {
                        idx_rot++; if (idx_rot >= (sizeof(rotations)/sizeof(rotations[0]))) { idx_rot = 0; idx_base++; if (idx_base >= (sizeof(base_values)/sizeof(base_values[0]))) idx_base = 0; }
                    } else if (ks == XK_q || ks == XK_Q) { running = 0; }
                    else {
                        /* forward other keys */
                        Window focus2; int revert2; XGetInputFocus(dpy,&focus2,&revert2);
                        if (focus2 != None && focus2 != PointerRoot) {
                            XEvent ne = ev; ne.xkey.window = focus2; ne.xkey.send_event = True;
                            XSendEvent(dpy, focus2, True, KeyPressMask|KeyReleaseMask, &ne); XFlush(dpy);
                        }
                    }
                    break;
                }
                default: break;
            }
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

