// overlay_simulated_backchannel.c
// Compile: gcc -O2 -o overlay_simulated_backchannel overlay_simulated_backchannel.c -lX11 -lXext -lXrender -lm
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

/* NTSC-like alpha modulation (shared by renderer and tuner) */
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

/* deterministic BW pixel generation helper (used for pattern and tuner) */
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

/* quick score for local optimizer */
static double quick_score(int scr_w,int scr_h,int fx,int fy,unsigned fw,unsigned fh,
                          uint8_t base,int rot_r,int rot_g,int rot_b,
                          double k_boost,double pixel_strength,double scan_freq,int bw_threshold,
                          int sample_w,int sample_h)
{
    if (!(fw>0 && fh>0)) return -1e9;
    double step_x = (double)scr_w / (double)sample_w;
    double step_y = (double)scr_h / (double)sample_h;
    double sum_focus = 0.0, sum_out = 0.0, sum_focus_sq = 0.0;
    int cnt_focus = 0, cnt_out = 0;

    for (int j=0;j<sample_h;++j) {
        for (int i=0;i<sample_w;++i) {
            int sx = (int)(i * step_x);
            int sy = (int)(j * step_y);
            uint8_t xstate = 0x00;
            (void)compute_bw_pixel(base, rot_r, rot_g, rot_b, &xstate);
            uint8_t alpha = compute_alpha_ntsc(sx,sy,fx,fy,fw,fh, base, xstate, k_boost, pixel_strength, scan_freq);
            if ((unsigned)sx >= (unsigned)fx && (unsigned)sx < (unsigned)(fx+fw) &&
                (unsigned)sy >= (unsigned)fy && (unsigned)sy < (unsigned)(fy+fh)) {
                sum_focus += (double)alpha; sum_focus_sq += (double)alpha * (double)alpha; cnt_focus++;
            } else { sum_out += (double)alpha; cnt_out++; }
        }
    }
    if (cnt_focus == 0) return -1e9;
    double mean_focus = sum_focus / (double)cnt_focus;
    double mean_out = (cnt_out>0) ? (sum_out / (double)cnt_out) : 0.0;
    double var_focus = (sum_focus_sq / (double)cnt_focus) - (mean_focus * mean_focus);
    if (var_focus < 0.0) var_focus = 0.0;
    double std_focus = sqrt(var_focus);
    double score = (mean_focus - mean_out) + 0.5 * (std_focus / 255.0);
    return score;
}

/* small tweak function for local search */
typedef struct { double k; double s; double f; int t; } Params;
static void tweak_params(const Params *src, Params *dst, double scale_k, double scale_s, double scale_f, int scale_t) {
    dst->k = src->k + ((double)rand() / RAND_MAX * 2.0 - 1.0) * scale_k; if (dst->k < 0.0) dst->k = 0.0;
    dst->s = src->s + ((double)rand() / RAND_MAX * 2.0 - 1.0) * scale_s; if (dst->s < 0.0) dst->s = 0.0; if (dst->s > 1.0) dst->s = 1.0;
    dst->f = src->f + ((double)rand() / RAND_MAX * 2.0 - 1.0) * scale_f; if (dst->f < 0.1) dst->f = 0.1;
    dst->t = src->t + (int)round(((double)rand() / RAND_MAX * 2.0 - 1.0) * scale_t); if (dst->t < 0) dst->t = 0; if (dst->t > 255) dst->t = 255;
}

/* simulated camera sample generator: deterministic pseudo-random pattern per-frame and per-stream */
static inline uint8_t simulated_camera_bw(int stream_id, int frame, int x, int y) {
    /* combine coordinates, stream id and frame into a 32-bit hash-like PRNG */
    uint32_t v = (uint32_t)frame * 2654435761u + (uint32_t)stream_id * 97531u;
    v ^= (uint32_t)x * 374761393u;
    v ^= (uint32_t)y * 668265263u;
    /* xorshift */
    v ^= v << 13; v ^= v >> 17; v ^= v << 5;
    /* map low bit to B/W or map low 3 bits for texture */
    uint8_t pattern = (uint8_t)((v >> ((x + y + stream_id + frame) & 3)) & 0xFF);
    /* threshold to B/W */
    return (pattern & 0x1) ? 255 : 0;
}

int main(void) {
    signal(SIGINT, handle_sigint);
    srand((unsigned)time(NULL));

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

    /* dynamic parameters (start values) */
    Params cur = { 8.0, 0.7, 20.0, 128 };
    double scale_k = 2.0, scale_s = 0.15, scale_f = 6.0; int scale_t = 24;
    int tweak_counter = 0;
    int frame_counter = 0;
    const int n_streams = 3; /* simulate multiple camera streams */

    while (running) {
        Window focus; int revert;
        XGetInputFocus(dpy, &focus, &revert);
        int have_focus_geo = 0;
        int fx=0, fy=0; unsigned fw=0, fh=0;
        if (focus != None && focus != PointerRoot) {
            if (get_window_root_geometry(dpy, focus, &fx, &fy, &fw, &fh)) have_focus_geo = 1;
        }

        /* lightweight dynamic tuning: try a few local candidates each frame when focus present */
        if (have_focus_geo) {
            if ((tweak_counter & 127) == 0) {
                scale_k *= 0.95; if (scale_k < 0.05) scale_k = 0.05;
                scale_s *= 0.95; if (scale_s < 0.005) scale_s = 0.005;
                scale_f *= 0.95; if (scale_f < 0.2) scale_f = 0.2;
                scale_t = (int)round((double)scale_t * 0.95); if (scale_t < 1) scale_t = 1;
            }
            int trials = 6;
            double best_score = -1e12;
            Params best = cur;
            for (int tt=0; tt<trials; ++tt) {
                Params cand;
                tweak_params(&cur,&cand, scale_k, scale_s, scale_f, scale_t);
                double sc = quick_score(scr_w,scr_h,fx,fy,fw,fh, base_values[idx_base % 3],
                                        rotations[idx_rot % 3], rotations[(idx_rot+1)%3], rotations[(idx_rot+2)%3],
                                        cand.k, cand.s, cand.f, cand.t, 48, 48);
                if (sc > best_score) { best_score = sc; best = cand; }
            }
            double cur_score = quick_score(scr_w,scr_h,fx,fy,fw,fh, base_values[idx_base % 3],
                                           rotations[idx_rot % 3], rotations[(idx_rot+1)%3], rotations[(idx_rot+2)%3],
                                           cur.k, cur.s, cur.f, cur.t, 48, 48);
            if (best_score > cur_score) {
                cur.k = cur.k * 0.6 + best.k * 0.4;
                cur.s = cur.s * 0.6 + best.s * 0.4;
                cur.f = cur.f * 0.6 + best.f * 0.4;
                cur.t = (int)round((double)cur.t * 0.6 + (double)best.t * 0.4);
                if (cur.t < 0) cur.t = 0; if (cur.t > 255) cur.t = 255;
            }
            tweak_counter++;
        } else {
            /* relax to defaults */
            cur.k = cur.k * 0.98 + 6.0 * 0.02;
            cur.s = cur.s * 0.98 + 0.6 * 0.02;
            cur.f = cur.f * 0.98 + 18.0 * 0.02;
            cur.t = (int)round((double)cur.t * 0.98 + 128.0 * 0.02);
        }

        /* render frame: combine simulated camera streams into overlay pixels
           but only modify Alpha; RGB are pure B/W from simulated camera mixture */
        uint8_t *dst = (uint8_t*)xim->data;
        uint8_t cur_base = base_values[idx_base % (sizeof(base_values)/sizeof(base_values[0]))];
        int rot_r = rotations[idx_rot % (sizeof(rotations)/sizeof(rotations[0]))];
        int rot_g = rotations[(idx_rot+1) % (sizeof(rotations)/sizeof(rotations[0]))];
        int rot_b = rotations[(idx_rot+2) % (sizeof(rotations)/sizeof(rotations[0]))];

        for (int y=0;y<scr_h;++y) {
            for (int x=0;x<scr_w;++x) {
                /* combine several simulated streams with small offsets for texture */
                int mix = 0;
                for (int s=0; s<n_streams; ++s) {
                    int sx = x + (s * 7);
                    int sy = y + (s * 13);
                    uint8_t cam_bw = simulated_camera_bw(s, frame_counter, sx, sy);
                    mix += (int)cam_bw;
                }
                /* average and threshold to B/W to keep strict black/white */
                int avg = mix / n_streams;
                uint8_t bw = (avg >= 128) ? 255 : 0;

                /* also allow deterministic BW pattern fallback based on base/rotation for variety */
                uint8_t xstate = 0x00;
                (void)compute_bw_pixel(cur_base, rot_r, rot_g, rot_b, &xstate);

                /* alpha only: compute NTSC-modulated alpha for focus region */
                uint8_t alpha = compute_alpha_ntsc(x,y, fx,fy,fw,fh, cur_base, xstate, cur.k, cur.s, cur.f);

                if (bytespp >= 4) {
                    if (big_end) { dst[0]=alpha; dst[1]=bw; dst[2]=bw; dst[3]=bw; }
                    else         { dst[0]=bw; dst[1]=bw; dst[2]=bw; dst[3]=alpha; }
                } else if (bytespp == 3) { dst[0]=bw; dst[1]=bw; dst[2]=bw; }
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
                        /* forward other keys to focused window */
                        Window focus; int revert;
                        XGetInputFocus(dpy,&focus,&revert);
                        if (focus != None && focus != PointerRoot) {
                            XEvent ne = ev; ne.xkey.window = focus; ne.xkey.send_event = True;
                            XSendEvent(dpy, focus, True, KeyPressMask|KeyReleaseMask, &ne); XFlush(dpy);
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

