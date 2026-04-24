/*### Overlay mit NTSC-ähnlicher Bildschirmabtastung (nur Alpha moduliert, B/W RGB)

- Kompiliere:
```bash
gcc -O2 -o overlay_bw_alpha_ntsc overlay_bw_alpha_ntsc.c -lX11 -lXext -lXrender -lm
```

- Verhalten: RGB werden auf reines Schwarz/Weiß reduziert; innerhalb des fokussierten Fensters wird nur der Alpha-Kanal durch eine NTSC‑ähnliche Zeilenabtastung moduliert. Modulation ist sinusförmig über Scanline-Phasen mit einstellbarer Pixelstärke und Zeilenamplitude. Alpha wird entweder Richtung 0x00 oder 0xFF getrieben (Clamping), RGB bleiben unverändert (B/W). Steuerung: Space = nächste Permutation; Q = quit; Optionen: -k <boost> (Alpha-Boost-Faktor), -s <strength> (Pixelstärke 0..1), -f <freq> (NTSC scanline frequency factor), -t <threshold> (B/W Schwelle), -a autoloop.
*/
// overlay_bw_alpha_ntsc.c
// Compile: gcc -O2 -o overlay_bw_alpha_ntsc overlay_bw_alpha_ntsc.c -lX11 -lXext -lXrender -lm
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

/* small rotate-left helper */
static inline uint8_t rol(uint8_t v, int r) { if (!r) return v; return (uint8_t)((v << r) | (v >> (8 - r))); }

/* global running XOR state to keep deterministic pattern evolution */
static uint8_t xor_state = 0x00;

/* produce RGB pattern then convert to black & white (threshold);
   alpha will be modulated only by NTSC-style scan sampling inside focused window.
   Parameters:
    - k_boost: overall alpha multiplier baseline (applied after modulation)
    - pixel_strength: local per-pixel modulation amplitude [0..1]
    - scan_freq: controls how many sinus cycles across the focus height (float >0)
    - bw_threshold: luminance threshold for conversion to 0/255
*/
static inline void pattern_bw_ntsc_alpha(unsigned x, unsigned y,
                                         uint8_t base,
                                         int rot_r, int rot_g, int rot_b,
                                         uint8_t prev_pixel,
                                         int focus_present,
                                         int fx, int fy, unsigned fw, unsigned fh,
                                         double k_boost,
                                         double pixel_strength,
                                         double scan_freq,
                                         int bw_threshold,
                                         uint8_t *r, uint8_t *g, uint8_t *b, uint8_t *a)
{
    /* RGB base pattern (deterministic) */
    uint8_t rr = rol(base, rot_r);
    uint8_t gg = rol(base, rot_g);
    uint8_t bb = rol(base, rot_b);

    /* update running state and apply to RGB (keeps pattern evolving) */
    xor_state ^= rr; xor_state ^= gg; xor_state ^= bb;
    rr ^= xor_state; gg ^= xor_state; bb ^= xor_state;

    /* convert to B/W by luminance threshold */
    int lum = (int)(((uint32_t)rr * 2126 + (uint32_t)gg * 7152 + (uint32_t)bb * 722) / 10000);
    uint8_t bw = (lum >= bw_threshold) ? 255 : 0;

    /* base alpha before NTSC modulation */
    uint8_t base_alpha = (uint8_t)(xor_state | base);

    /* default: use base_alpha if not in focus */
    uint8_t out_alpha = base_alpha;

    if (focus_present && fw > 0 && fh > 0) {
        /* check inside focused rectangle */
        if ((unsigned)x >= (unsigned)fx && (unsigned)x < (unsigned)(fx + fw) &&
            (unsigned)y >= (unsigned)fy && (unsigned)y < (unsigned)(fy + fh)) {

            /* compute normalized vertical position in focus [0..1] (top=0) */
            double rel_y = ((double)y - (double)fy) / (double)fh;
            if (rel_y < 0.0) rel_y = 0.0;
            if (rel_y > 1.0) rel_y = 1.0;

            /* NTSC-like scan sampling: use sinusoidal line intensity across vertical position
               and an additional horizontal sub-pixel sinus for "pixel strength" variation.
               The result modulates alpha between 0 and 1 then applied to full alpha range.
            */

            /* vertical carrier (scanline envelope) */
            double vert = 0.5 + 0.5 * sin(2.0 * M_PI * scan_freq * rel_y - M_PI_2); /* range [0..1] */
            /* horizontal micro-modulation per pixel to emulate sampling jitter */
            double rel_x = ((double)x - (double)fx) / (double)fw;
            if (rel_x < 0.0) rel_x = 0.0; if (rel_x > 1.0) rel_x = 1.0;
            double horiz = 0.5 + 0.5 * sin(2.0 * M_PI * (rel_x * scan_freq * 2.0 + rel_y * 3.0));
            /* combine with pixel_strength */
            double sample = vert * (1.0 - pixel_strength) + (vert * horiz) * pixel_strength;

            /* apply a secondary slow sinus envelope across the focus center to emulate N*log(N) emphasis
               but keep strictly positive and smoothly varying */
            double cx = fx + fw * 0.5;
            double cy = fy + fh * 0.5;
            double dx = (double)x - cx;
            double dy = (double)y - cy;
            double maxr = sqrt((fw * 0.5)*(fw * 0.5) + (fh * 0.5)*(fh * 0.5));
            double dist = sqrt(dx*dx + dy*dy);
            double n = (maxr > 0.0) ? (dist / maxr) : 0.0;
            if (n < 0.0) n = 0.0; if (n > 1.0) n = 1.0;
            double nlog = (n > 0.0) ? (n * log(1.0 + n)) : 0.0;
            double radial = 1.0 + k_boost * nlog; /* >=1.0 */

            /* final sample amplitude multiplied by radial factor, then scaled to alpha domain.
               We drive alpha either to near 0x00 or to 0xFF depending on sample: use thresholding
               to make "backchannel" clearly visible as requested (alpha clipped to 0 or 255).
               However keep some continuous blending by mapping sample to continuous alpha,
               then optionally snap to extremes if strong enough.
            */
            double mod = sample * radial;

            /* map mod to [0,1], clamp */
            if (mod < 0.0) mod = 0.0;
            /* allow mod to exceed 1.0 but clamp later */
            double new_alpha = (double)base_alpha * mod;

            /* extreme-only behavior: if mod very low -> 0x00, if mod very high -> 0xFF,
               else keep mapped value. Controls tuned so backchannel regions become strongly opaque. */
            if (mod >= 0.95) {
                out_alpha = 0xFF;
            } else if (mod <= 0.05) {
                out_alpha = 0x00;
            } else {
                if (new_alpha > 255.0) new_alpha = 255.0;
                out_alpha = (uint8_t)(new_alpha + 0.5);
            }
        }
    }

    *r = bw; *g = bw; *b = bw; *a = out_alpha;
}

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

/* compute root geometry of a window by walking parents */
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

/* forwarding helpers */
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

    /* defaults (tuneable) */
    double k_boost = 12.0;        /* radial N*log(1+n) strength */
    double pixel_strength = 0.8;  /* per-pixel sinus contribution [0..1] */
    double scan_freq = 30.0;      /* how many cycles across focus height (NTSC-like feel) */
    int bw_threshold = 128;
    int auto_mode = 0;

    for (int i=1;i<argc;++i) {
        if (!strcmp(argv[i], "-k") && i+1<argc) { k_boost = atof(argv[++i]); if (k_boost < 0.0) k_boost = 0.0; }
        else if (!strcmp(argv[i], "-s") && i+1<argc) { pixel_strength = atof(argv[++i]); if (pixel_strength < 0.0) pixel_strength = 0.0; if (pixel_strength > 1.0) pixel_strength = 1.0; }
        else if (!strcmp(argv[i], "-f") && i+1<argc) { scan_freq = atof(argv[++i]); if (scan_freq <= 0.0) scan_freq = 1.0; }
        else if (!strcmp(argv[i], "-t") && i+1<argc) { bw_threshold = atoi(argv[++i]); if (bw_threshold < 0) bw_threshold = 0; if (bw_threshold > 255) bw_threshold = 255; }
        else if (!strcmp(argv[i], "-a")) auto_mode = 1;
    }

    Display *dpy = XOpenDisplay(NULL);
    if (!dpy) { fprintf(stderr,"XOpenDisplay failed\n"); return 1; }

    int shape_ev=0, shape_err=0;
    int have_shape = XShapeQueryExtension(dpy, &shape_ev, &shape_err);

    int shm_maj=0, shm_min=0; Bool shm_pix=0;
    if (!XShmQueryVersion(dpy, &shm_maj, &shm_min, &shm_pix)) { fprintf(stderr,"XShm not available\n"); XCloseDisplay(dpy); return 1; }

    XVisualInfo vinfo;
    if (!find_argb_visual(dpy, &vinfo)) { fprintf(stderr,"No 32-bit ARGB visual\n"); XCloseDisplay(dpy); return 1; }

    int scr = DefaultScreen(dpy);
    Window root = RootWindow(dpy, scr);
    int scr_w = DisplayWidth(dpy, scr), scr_h = DisplayHeight(dpy, scr);

    Colormap col = XCreateColormap(dpy, root, vinfo.visual, AllocNone);
    XSetWindowAttributes swa;
    swa.colormap = col; swa.background_pixel = 0; swa.border_pixel = 0; swa.override_redirect = True;

    int want_forwarding = 1;
    Window overlay = XCreateWindow(dpy, root, 0, 0, scr_w, scr_h, 0,
                                   vinfo.depth, InputOutput, vinfo.visual,
                                   CWColormap|CWBackPixel|CWBorderPixel|CWOverrideRedirect, &swa);
    if (!overlay) { fprintf(stderr,"XCreateWindow failed\n"); XCloseDisplay(dpy); return 1; }

    if (have_shape) {
        XShapeCombineMask(dpy, overlay, ShapeInput, 0, 0, None, ShapeSet);
        want_forwarding = 0;
    } else {
        XSelectInput(dpy, overlay, ButtonPressMask|ButtonReleaseMask|PointerMotionMask|KeyPressMask|KeyReleaseMask|ExposureMask);
        want_forwarding = 1;
    }

    XMapWindow(dpy, overlay); XRaiseWindow(dpy, overlay); XFlush(dpy);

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

    const uint8_t base_values[] = {0x55, 0xAA, 0x33};
    const int rotations[] = {0,1,2};
    size_t idx_base = 0, idx_rot = 0;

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
        uint8_t prev_pixel_byte = 0x00;

        uint8_t cur_base = base_values[idx_base % (sizeof(base_values)/sizeof(base_values[0]))];
        int rot_r = rotations[idx_rot % (sizeof(rotations)/sizeof(rotations[0]))];
        int rot_g = rotations[(idx_rot+1) % (sizeof(rotations)/sizeof(rotations[0]))];
        int rot_b = rotations[(idx_rot+2) % (sizeof(rotations)/sizeof(rotations[0]))];

        for (int y = 0; y < scr_h; ++y) {
            for (int x = 0; x < scr_w; ++x) {
                uint8_t r=0,g=0,b=0,a=0;
                pattern_bw_ntsc_alpha((unsigned)x,(unsigned)y,
                                      cur_base, rot_r, rot_g, rot_b,
                                      prev_pixel_byte,
                                      have_focus_geo, fx, fy, fw, fh,
                                      k_boost,
                                      pixel_strength,
                                      scan_freq,
                                      bw_threshold,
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
            if (!want_forwarding) { if (ev.type == Expose) {} }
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
                            idx_rot++; if (idx_rot >= (sizeof(rotations)/sizeof(rotations[0]))) { idx_rot = 0; idx_base++; }
                            if (idx_base >= (sizeof(base_values)/sizeof(base_values[0]))) idx_base = 0;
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
            idx_rot++; if (idx_rot >= (sizeof(rotations)/sizeof(rotations[0]))) { idx_rot = 0; idx_base++; }
            if (idx_base >= (sizeof(base_values)/sizeof(base_values[0]))) idx_base = 0;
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

