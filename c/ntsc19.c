// ntsc_scan_sim.c
// NTSC-like interlace scan simulation, with total_lines = screen_height / 2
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
    if (!vis || n <= 0) { if (vis) XFree(vis); return 0; }
    for (int i = 0; i < n; ++i) {
        if (vis[i].depth == 32 &&
           (vis[i].visual->class == TrueColor || vis[i].visual->class == DirectColor)) {
            *out = vis[i]; XFree(vis); return 1;
        }
    }
    XFree(vis);
    return 0;
}

/* simple luma from rgb */
static inline double luma_u8(uint8_t r, uint8_t g, uint8_t b) {
    return 0.2126 * r + 0.7152 * g + 0.0722 * b;
}

/* simple horizontal triangular blur */
static void horiz_blur_rgba(uint8_t *src, uint8_t *dst, int w, int radius) {
    if (radius <= 0) { memcpy(dst, src, (size_t)w * 4); return; }
    int kernel = 2*radius + 1;
    int *k = (int*)malloc(sizeof(int)*kernel);
    if (!k) { memcpy(dst, src, (size_t)w * 4); return; }
    int denom = 0;
    for (int i=-radius;i<=radius;i++) { k[i+radius] = radius + 1 - abs(i); denom += k[i+radius]; }
    for (int x=0;x<w;++x) {
        for (int c=0;c<4;++c) {
            int s = 0;
            for (int i=-radius;i<=radius;i++) {
                int sx = x + i;
                if (sx < 0) sx = 0;
                if (sx >= w) sx = w-1;
                s += src[(sx*4) + c] * k[i+radius];
            }
            dst[(x*4) + c] = (uint8_t)(s / denom);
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
    if (scr_w <= 0 || scr_h <= 0) { fprintf(stderr,"Bad screen size W=%d H=%d\n", scr_w, scr_h); XCloseDisplay(dpy); return 1; }

    /* dynamic NTSC-like parameters derived from screen size */
    const int total_lines = scr_h / 2;      /* user request: total_lines = screen_height / 2 */
    const int visible_lines = scr_h;        /* map visible area to full screen height */
    const double field_rate = 59.94;        /* fields per second (approx NTSC) */
    const int chroma_blur_radius = 2;       /* horizontal chroma lowpass radius */
    const double luma_gamma = 1.0/2.2;

    Colormap col = XCreateColormap(dpy, root, vinfo.visual, AllocNone);
    XSetWindowAttributes swa; swa.colormap = col; swa.background_pixel = 0; swa.border_pixel = 0; swa.override_redirect = True;

    Window overlay = XCreateWindow(dpy, root, 0, 0, scr_w, scr_h, 0,
                                   vinfo.depth, InputOutput, vinfo.visual,
                                   CWColormap|CWBackPixel|CWBorderPixel|CWOverrideRedirect, &swa);
    if (!overlay) { fprintf(stderr,"XCreateWindow failed\n"); XCloseDisplay(dpy); return 1; }

    if (XShapeQueryExtension(dpy, &(int){0}, &(int){0})) {
        XShapeCombineMask(dpy, overlay, ShapeInput, 0, 0, None, ShapeSet);
    } else {
        XSelectInput(dpy, overlay, ExposureMask | KeyPressMask);
    }

    XMapWindow(dpy, overlay);
    XRaiseWindow(dpy, overlay);
    XFlush(dpy);

    /* allocate XShm images for capture and overlay */
    XShmSegmentInfo shminfo_out, shminfo_in;
    XImage *xout = XShmCreateImage(dpy, vinfo.visual, vinfo.depth, ZPixmap, NULL, &shminfo_out, scr_w, scr_h);
    if (!xout) { fprintf(stderr,"XShmCreateImage out failed\n"); XDestroyWindow(dpy, overlay); XCloseDisplay(dpy); return 1; }
    size_t out_size = (size_t)xout->bytes_per_line * (size_t)xout->height;
    shminfo_out.shmid = shmget(IPC_PRIVATE, out_size, IPC_CREAT | 0600);
    shminfo_out.shmaddr = xout->data = shmat(shminfo_out.shmid, 0, 0);
    shminfo_out.readOnly = False;
    XShmAttach(dpy, &shminfo_out);
    shmctl(shminfo_out.shmid, IPC_RMID, 0);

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

    /* allocate temporary rows (RGBA) */
    uint8_t *src_row = (uint8_t*)malloc((size_t)scr_w * 4);
    uint8_t *blur_row = (uint8_t*)malloc((size_t)scr_w * 4);
    if (!src_row || !blur_row) { fprintf(stderr,"alloc failed\n"); return 1; }

    int field = 0; /* even=0 odd=1 */
    int frame = 0;
    const double dt = 1.0 / field_rate;
    while (running) {
        /* capture source (root) */
        XShmGetImage(dpy, root, xin, 0, 0, AllPlanes);

        /* For NTSC-like interlace simulation:
           - total_lines represents the analogue count per field (here set to scr_h/2)
           - we map those total_lines into visible_lines by scaling
           - For each visible destination row, compute corresponding source sample with interlace offset
        */
        memset(xout->data, 0, out_size); /* clear output */

        /* compute vertical scaling factor from NTSC total_lines -> visible_lines */
        double scale = (double)visible_lines / (double)total_lines;

        for (int dst_row = 0; dst_row < visible_lines; ++dst_row) {
            /* map dst_row to an analogue NTSC line index */
            double ntsc_line = (double)dst_row / scale; /* in [0,total_lines) */
            /* choose field sampling: even/odd lines per field */
            int line_index = (int)floor(ntsc_line);
            /* add half-line offset for odd field */
            int sample_line = line_index * 2 + (field ? 1 : 0);
            /* map sample_line back into source pixel rows (centered) */
            int src_line = sample_line;
            /* scale to source screen coordinate range */
            src_line = (int)round((double)src_line * ((double)scr_h / (double)(total_lines * 2)));
            if (src_line < 0) src_line = 0;
            if (src_line >= scr_h) src_line = scr_h - 1;

            /* extract source pixels for src_line into RGBA buffer using XGetPixel (robust) */
            for (int x = 0; x < scr_w; ++x) {
                unsigned long pix = XGetPixel(xin, x, src_line);
                /* extract components in a portable way */
                uint8_t r = (uint8_t)((pix >> 16) & 0xFF);
                uint8_t g = (uint8_t)((pix >> 8) & 0xFF);
                uint8_t b = (uint8_t)(pix & 0xFF);
                src_row[x*4 + 0] = r;
                src_row[x*4 + 1] = g;
                src_row[x*4 + 2] = b;
                src_row[x*4 + 3] = 0xFF;
            }

            /* chroma lowpass (horizontal blur) */
            horiz_blur_rgba(src_row, blur_row, scr_w, chroma_blur_radius);

            /* apply scanline envelope and write into output image row */
            uint8_t *dstp = (uint8_t*)xout->data + (size_t)dst_row * xout->bytes_per_line;
            for (int x = 0; x < scr_w; ++x) {
                uint8_t r = blur_row[x*4 + 0];
                uint8_t g = blur_row[x*4 + 1];
                uint8_t b = blur_row[x*4 + 2];

                /* apply slight gamma and scanline darkening */
                double L = luma_u8(r,g,b);
                double env = ((dst_row & 1) == field) ? 1.0 : 0.7; /* alternate weaker lines */
                uint8_t ro = (uint8_t)fmin(255.0, (double)r * env);
                uint8_t go = (uint8_t)fmin(255.0, (double)g * env);
                uint8_t bo = (uint8_t)fmin(255.0, (double)b * env);

                if (xout->bits_per_pixel == 32) {
                    if (ImageByteOrder(dpy) == LSBFirst) {
                        dstp[x*4 + 0] = bo;
                        dstp[x*4 + 1] = go;
                        dstp[x*4 + 2] = ro;
                        dstp[x*4 + 3] = 0xFF;
                    } else {
                        dstp[x*4 + 0] = 0xFF;
                        dstp[x*4 + 1] = ro;
                        dstp[x*4 + 2] = go;
                        dstp[x*4 + 3] = bo;
                    }
                } else if (xout->bits_per_pixel == 24) {
                    dstp[x*3 + 0] = ro;
                    dstp[x*3 + 1] = go;
                    dstp[x*3 + 2] = bo;
                }
            }
        }

        /* put image: write full visible area */
        XShmPutImage(dpy, overlay, gc, xout, 0, 0, 0, 0, scr_w, visible_lines, False);
        XFlush(dpy);

        /* toggle field (half-line progression) */
        field ^= 1;
        frame++;

        /* events */
        while (XPending(dpy)) {
            XEvent ev; XNextEvent(dpy, &ev);
            if (ev.type == KeyPress) {
                KeySym ks = XLookupKeysym(&ev.xkey, 0);
                if (ks == XK_q || ks == XK_Q) running = 0;
                if (ks == XK_space) { /* pause briefly */ sleep(1); }
            }
        }

        usleep((useconds_t)(1e6 / field_rate));
    }

    free(src_row);
    free(blur_row);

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

