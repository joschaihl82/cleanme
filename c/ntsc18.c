// ntsc_scan_sim.c
// Simulate NTSC interlaced scanning of the opposite/root screen using X11
// Compile: gcc -O2 -march=native -o ntsc_scan_sim ntsc_scan_sim.c -lX11 -lXext -lXrender -lm
#define _GNU_SOURCE
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/extensions/XShm.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <unistd.h>
#include <signal.h>
#include <sys/ipc.h>
#include <sys/shm.h>

static volatile int running = 1;
static void onint(int) { running = 0; }

static int find_argb_visual(Display *dpy, XVisualInfo *out) {
    XVisualInfo tmpl; tmpl.screen = DefaultScreen(dpy);
    int n = 0;
    XVisualInfo *vis = XGetVisualInfo(dpy, VisualScreenMask, &tmpl, &n);
    if (!vis) return 0;
    for (int i = 0; i < n; ++i) {
        if (vis[i].depth == 32 &&
           (vis[i].visual->class == TrueColor || vis[i].visual->class == DirectColor)) {
            *out = vis[i]; XFree(vis); return 1;
        }
    }
    XFree(vis); return 0;
}

/* simple luma from rgb */
static inline double luma_u8(uint8_t r, uint8_t g, uint8_t b) {
    return 0.2126 * r + 0.7152 * g + 0.0722 * b;
}

/* basic 1D gaussian blur horizontally */
static void horiz_blur(uint8_t *src, uint8_t *dst, int w, int channels, int radius) {
    if (radius <= 0) { memcpy(dst, src, (size_t)w * channels); return; }
    int kernel = radius*2+1;
    int denom = 0;
    int *k = malloc(sizeof(int)*kernel);
    for (int i=-radius;i<=radius;i++) {
        int v = radius+1 - abs(i); /* simple triangular kernel */
        k[i+radius] = v; denom += v;
    }
    for (int x=0;x<w;++x) {
        for (int c=0;c<channels;++c) {
            int sum = 0;
            for (int i=-radius;i<=radius;++i) {
                int sx = x + i;
                if (sx < 0) sx = 0;
                if (sx >= w) sx = w-1;
                sum += src[(sx*channels)+c] * k[i+radius];
            }
            dst[(x*channels)+c] = (uint8_t)(sum/denom);
        }
    }
    free(k);
}

int main(void) {
    signal(SIGINT, onint);

    Display *dpy = XOpenDisplay(NULL);
    if (!dpy) { fprintf(stderr,"XOpenDisplay failed\n"); return 1; }

    XVisualInfo vinfo;
    if (!find_argb_visual(dpy, &vinfo)) { fprintf(stderr,"No 32-bit visual\n"); XCloseDisplay(dpy); return 1; }

    int scr = DefaultScreen(dpy);
    Window root = RootWindow(dpy, scr);
    int scr_w = DisplayWidth(dpy, scr), scr_h = DisplayHeight(dpy, scr);
    if (scr_w <= 0 || scr_h <= 0) { fprintf(stderr,"Bad screen size\n"); XCloseDisplay(dpy); return 1; }

    Colormap col = XCreateColormap(dpy, root, vinfo.visual, AllocNone);
    XSetWindowAttributes swa; swa.colormap = col; swa.background_pixel = 0; swa.border_pixel = 0; swa.override_redirect = True;

    Window overlay = XCreateWindow(dpy, root, 0, 0, scr_w, scr_h, 0,
                                   vinfo.depth, InputOutput, vinfo.visual,
                                   CWColormap|CWBackPixel|CWBorderPixel|CWOverrideRedirect, &swa);
    XMapWindow(dpy, overlay);
    XRaiseWindow(dpy, overlay);
    XFlush(dpy);

    /* create XImage for overlay render */
    XShmSegmentInfo shminfo_out, shminfo_in;
    XImage *xout = XShmCreateImage(dpy, vinfo.visual, vinfo.depth, ZPixmap, NULL, &shminfo_out, scr_w, scr_h);
    if (!xout) { fprintf(stderr,"XShmCreateImage out failed\n"); XDestroyWindow(dpy, overlay); XCloseDisplay(dpy); return 1; }
    size_t out_size = (size_t)xout->bytes_per_line * (size_t)xout->height;
    shminfo_out.shmid = shmget(IPC_PRIVATE, out_size, IPC_CREAT | 0600);
    shminfo_out.shmaddr = xout->data = shmat(shminfo_out.shmid, 0, 0);
    shminfo_out.readOnly = False;
    XShmAttach(dpy, &shminfo_out);
    shmctl(shminfo_out.shmid, IPC_RMID, 0);

    /* create XImage for source capture (use root window) */
    Visual *rootvis = DefaultVisual(dpy, scr);
    int depth_in = DefaultDepth(dpy, scr);
    XImage *xin = XShmCreateImage(dpy, rootvis, depth_in, ZPixmap, NULL, &shminfo_in, scr_w, scr_h);
    if (!xin) { fprintf(stderr,"XShmCreateImage in failed\n"); XShmDetach(dpy, &shminfo_out); XDestroyImage(xout); XDestroyWindow(dpy, overlay); XCloseDisplay(dpy); return 1; }
    size_t in_size = (size_t)xin->bytes_per_line * (size_t)xin->height;
    shminfo_in.shmid = shmget(IPC_PRIVATE, in_size, IPC_CREAT | 0600);
    shminfo_in.shmaddr = xin->data = shmat(shminfo_in.shmid, 0, 0);
    shminfo_in.readOnly = False;
    XShmAttach(dpy, &shminfo_in);
    shmctl(shminfo_in.shmid, IPC_RMID, 0);

    GC gc = XCreateGC(dpy, overlay, 0, NULL);

    /* NTSC-like parameters */
    const int total_lines = 525;           /* NTSC total lines */
    const int visible_lines = 480;         /* area to display */
    const double field_rate = 59.94;       /* fields per second */
    const int halfline_offset = 1;         /* simulate halfline by offsetting every other field */
    const int scan_thickness = 1;          /* render per-pixel row thickness */
    const int chroma_blur_radius = 2;      /* horizontal blur radius to simulate chroma */
    const double luma_gamma = 1.0/2.2;

    int field = 0;     /* 0 = even, 1 = odd */
    int scan_y = 0;
    double time_acc = 0.0;
    const double dt = 1.0/60.0;

    /* temporary buffers for processed scanline */
    uint8_t *src_row = malloc((size_t)scr_w * 4);
    uint8_t *blur_row = malloc((size_t)scr_w * 4);
    if (!src_row || !blur_row) { fprintf(stderr,"alloc failed\n"); return 1; }

    /* main loop */
    while (running) {
        /* capture source (root) into xin buffer */
        /* use XShmGetImage for speed if supported */
        XShmGetImage(dpy, root, xin, 0, 0, AllPlanes);

        /* compute number of scanlines to produce this frame based on step (simulate motion) */
        /* For simplicity: produce one field per frame, moving half-line every frame */
        /* Determine top visible line index in source for this field */
        int top_line = 0;
        /* If odd field, start with halfline offset to simulate interlace */
        top_line = (field == 0) ? 0 : 1;

        /* render visible_lines into overlay xout buffer, mapping each NTSC scanline to a screen row
           and sampling from xin source; use halfline pattern: render every other source line per field.
        */
        uint8_t *out_ptr = (uint8_t*)xout->data;
        size_t out_stride = xout->bytes_per_line;
        size_t in_stride = xin->bytes_per_line;

        /* Clear output to transparent black (assume ARGB) */
        memset(xout->data, 0, out_size);

        /* For each visible row, compute source y with interlace mapping */
        for (int dst_row = 0; dst_row < visible_lines; ++dst_row) {
            /* source line index: map visible region centered in source display */
            int src_line = dst_row + (scr_h - visible_lines)/2;
            /* apply field interlace: sample either even or odd lines of the source */
            int sample_line = src_line * 2 + top_line; /* exaggeration to simulate interlace spacing */
            /* clamp */
            if (sample_line < 0) sample_line = 0;
            if (sample_line >= scr_h-1) sample_line = scr_h-1;

            /* extract source pixels into src_row (convert to 32bit RGB if necessary) */
            uint8_t *in_rowp = (uint8_t*)xin->data + (size_t)sample_line * in_stride;
            for (int x = 0; x < scr_w; ++x) {
                /* read pixel from xin: handle common 24/32bpp layouts (assume TrueColor) */
                unsigned long pixel = 0;
                /* safe: use XGetPixel (slower) but portable for layout differences */
                unsigned long pix = XGetPixel(xin, x, sample_line);
                uint8_t r = (pix & xin->red_mask) ? (uint8_t)((pix & xin->red_mask) >> 16) : (uint8_t)((pix>>16)&0xFF);
                uint8_t g = (pix & xin->green_mask) ? (uint8_t)((pix & xin->green_mask) >> 8) : (uint8_t)((pix>>8)&0xFF);
                uint8_t b = (pix & xin->blue_mask) ? (uint8_t)((pix & xin->blue_mask)) : (uint8_t)(pix & 0xFF);
                src_row[x*4 + 0] = r;
                src_row[x*4 + 1] = g;
                src_row[x*4 + 2] = b;
                src_row[x*4 + 3] = 0xFF;
            }

            /* simulate chroma lowpass (horizontal blur) */
            horiz_blur(src_row, blur_row, scr_w, 4, chroma_blur_radius);

            /* map blurred row into output with scanline intensity shaping */
            uint8_t *dst_rowp = out_ptr + (size_t)dst_row * out_stride;
            for (int x = 0; x < scr_w; ++x) {
                uint8_t r = blur_row[x*4 + 0];
                uint8_t g = blur_row[x*4 + 1];
                uint8_t b = blur_row[x*4 + 2];
                /* apply slight gamma and scanline darkening */
                double L = luma_u8(r,g,b);
                double Lg = pow(L/255.0, luma_gamma) * 255.0;
                /* scanline envelope: darker between lines to mimic phosphor decay */
                double env = (dst_row % 2 == field) ? 1.0 : 0.65;
                uint8_t ro = (uint8_t)fmin(255.0, (double)r * env);
                uint8_t go = (uint8_t)fmin(255.0, (double)g * env);
                uint8_t bo = (uint8_t)fmin(255.0, (double)b * env);

                /* write to output (assume xout is 32bpp ARGB little-endian or big-endian) */
                if (xout->bits_per_pixel == 32) {
                    if (ImageByteOrder(dpy) == LSBFirst) {
                        /* little-endian: B G R A */
                        dst_rowp[x*4 + 0] = bo;
                        dst_rowp[x*4 + 1] = go;
                        dst_rowp[x*4 + 2] = ro;
                        dst_rowp[x*4 + 3] = 0xFF;
                    } else {
                        /* big-endian: A R G B */
                        dst_rowp[x*4 + 0] = 0xFF;
                        dst_rowp[x*4 + 1] = ro;
                        dst_rowp[x*4 + 2] = go;
                        dst_rowp[x*4 + 3] = bo;
                    }
                } else if (xout->bits_per_pixel == 24) {
                    dst_rowp[x*3 + 0] = ro;
                    dst_rowp[x*3 + 1] = go;
                    dst_rowp[x*3 + 2] = bo;
                }
            }
        }

        /* push overlay */
        XShmPutImage(dpy, overlay, gc, xout, 0, 0, 0, 0, scr_w, visible_lines, False);
        XFlush(dpy);

        /* advance field (simulate half-line progression) */
        field ^= 1;
        usleep((useconds_t)(1e6 / field_rate));
        /* handle events */
        while (XPending(dpy)) {
            XEvent ev; XNextEvent(dpy, &ev);
            if (ev.type == KeyPress) {
                KeySym ks = XLookupKeysym(&ev.xkey, 0);
                if (ks == XK_q || ks == XK_Q) running = 0;
                if (ks == XK_space) { /* pause briefly */ sleep(1); }
            }
        }
        time_acc += dt;
    }

    free(src_row);
    free(blur_row);

    /* cleanup */
    XFreeGC(dpy, gc);
    XShmDetach(dpy, &shminfo_in);
    XDestroyImage(xin);
    shmdt(shminfo_in.shmaddr);
    XShmDetach(dpy, &shminfo_out);
    XDestroyImage(xout);
    shmdt(shminfo_out.shmaddr);
    XUnmapWindow(dpy, overlay);
    XDestroyWindow(dpy, overlay);
    XCloseDisplay(dpy);
    return 0;
}

