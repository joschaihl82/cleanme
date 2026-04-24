// overlay_ring_fast.c
// Compile: gcc -O3 -march=native -funroll-loops -o overlay_ring_fast overlay_ring_fast.c -lX11 -lXext -lXrender -lm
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
#include <string.h>
#include <unistd.h>
#include <math.h>
#include <signal.h>

static volatile int running = 1;
static void onint(int _) { (void)_; running = 0; }

static int find_argb_visual(Display *dpy, XVisualInfo *out) {
    XVisualInfo tmpl; tmpl.screen = DefaultScreen(dpy);
    int n=0;
    XVisualInfo *vis = XGetVisualInfo(dpy, VisualScreenMask, &tmpl, &n);
    if (!vis || n<=0) { if (vis) XFree(vis); return 0; }
    for (int i=0;i<n;++i) {
        if (vis[i].depth==32 &&
           (vis[i].visual->class==TrueColor || vis[i].visual->class==DirectColor)) {
            *out = vis[i]; XFree(vis); return 1;
        }
    }
    XFree(vis); return 0;
}

/* fast HSV->RGB integer (h in [0..255], s in [0..255], v in [0..255]) -> r,g,b 0..255
   Uses integer arithmetic, avoids divisions in inner loop. */
static inline void hsv8_to_rgb8(uint8_t h, uint8_t s, uint8_t v, uint8_t *r, uint8_t *g, uint8_t *b) {
    if (s == 0) { *r = *g = *b = v; return; }
    uint8_t region = h / 43;               /* 0..5 */
    uint8_t remainder = (h - (region * 43)) * 6; /* 0..255 approx */
    uint16_t p = (uint16_t)(v * (255 - s)) / 255;
    uint16_t q = (uint16_t)(v * (255 - ((s * remainder) / 255))) / 255;
    uint16_t t = (uint16_t)(v * (255 - ((s * (255 - remainder)) / 255))) / 255;
    switch (region) {
        case 0: *r = v; *g = t; *b = p; break;
        case 1: *r = q; *g = v; *b = p; break;
        case 2: *r = p; *g = v; *b = t; break;
        case 3: *r = p; *g = q; *b = v; break;
        case 4: *r = t; *g = p; *b = v; break;
        default: *r = v; *g = p; *b = q; break;
    }
}

int main(void) {
    signal(SIGINT, onint);
    Display *dpy = XOpenDisplay(NULL);
    if (!dpy) { fprintf(stderr,"XOpenDisplay failed\n"); return 1; }

    XVisualInfo vinfo;
    if (!find_argb_visual(dpy, &vinfo)) { fprintf(stderr,"no 32-bit visual\n"); XCloseDisplay(dpy); return 1; }

    int scr = DefaultScreen(dpy);
    Window root = RootWindow(dpy, scr);
    int W = DisplayWidth(dpy, scr), H = DisplayHeight(dpy, scr);

    Colormap col = XCreateColormap(dpy, root, vinfo.visual, AllocNone);
    XSetWindowAttributes swa; swa.colormap = col; swa.background_pixel = 0; swa.border_pixel = 0; swa.override_redirect = True;

    Window overlay = XCreateWindow(dpy, root, 0,0, W, H, 0, vinfo.depth, InputOutput, vinfo.visual,
                                   CWColormap|CWBackPixel|CWBorderPixel|CWOverrideRedirect, &swa);
    if (!overlay) { fprintf(stderr,"XCreateWindow failed\n"); XCloseDisplay(dpy); return 1; }

    int shape_ev=0, shape_err=0;
    if (XShapeQueryExtension(dpy, &shape_ev, &shape_err)) XShapeCombineMask(dpy, overlay, ShapeInput, 0,0, None, ShapeSet);
    else XSelectInput(dpy, overlay, ExposureMask|KeyPressMask|ButtonPressMask|PointerMotionMask);

    XMapWindow(dpy, overlay); XRaiseWindow(dpy, overlay); XFlush(dpy);

    XShmSegmentInfo shminfo;
    XImage *xim = XShmCreateImage(dpy, vinfo.visual, vinfo.depth, ZPixmap, NULL, &shminfo, W, H);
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

    /* Ring buffer: store one row per entry */
    const size_t row_bytes = (size_t)W * (size_t)bytespp;
    uint8_t *ring = aligned_alloc(64, (size_t)H * row_bytes);
    if (!ring) { fprintf(stderr,"alloc failed\n"); return 1; }
    memset(ring, 0, (size_t)H * row_bytes);

    /* Precompute palette (thin rainbow across width) once and rotate hue offset each frame */
    uint8_t *palette_row = aligned_alloc(64, row_bytes);
    if (!palette_row) { free(ring); fprintf(stderr,"alloc failed\n"); return 1; }

    const int band_thickness = 2;        /* thin rainbow height in pixels */
    const uint8_t alpha_val = (uint8_t)round(255.0 * 0.90); /* 90% transparent -> alpha 90% of 255 */
    /* note: "transparency 90%" interpreted as alpha=0.9*255 (opaque 90%). */

    int head = 0;
    double t = 0.0;
    const double dt = 1.0/120.0;         /* try high update rate */
    const double hue_speed = 0.0025;    /* hue drift per frame (small) */

    /* performance: compute hue per x with integer arithmetic */
    while (running) {
        /* build palette row for current time offset */
        /* hue range across width 0..255 */
        for (int x=0;x<W;++x) {
            /* hue shifts slowly over time */
            uint8_t hue = (uint8_t)fmod((double)(x * 256.0 / W) + t * 256.0 * hue_speed, 256.0);
            /* high saturation and high value for vivid rainbow */
            uint8_t sat = 255;
            uint8_t val = 255;
            uint8_t r,g,b;
            hsv8_to_rgb8(hue, sat, val, &r, &g, &b);
            uint8_t *p = palette_row + (size_t)x * bytespp;
            if (bytespp >= 4) {
                if (big_end) { p[0] = alpha_val; p[1] = r; p[2] = g; p[3] = b; }
                else         { p[0] = b; p[1] = g; p[2] = r; p[3] = alpha_val; }
            } else if (bytespp == 3) {
                p[0] = r; p[1] = g; p[2] = b;
            } else {
                for (int i=0;i<bytespp;++i) p[i]=0;
            }
        }

        /* write band_thickness rows into ring at 'head' (thin rainbow), rest rows are transparent rows */
        /* transparent row (all zeros) */
        static uint8_t *transparent_row = NULL;
        if (!transparent_row) {
            transparent_row = aligned_alloc(64, row_bytes);
            if (transparent_row) memset(transparent_row, 0, row_bytes);
        }

        /* write topmost newest rows: first write transparent rows if needed then palette rows.
           For best visual effect place palette rows at newest location so they move downward. */
        /* write one palette row per band pixel height */
        for (int b = 0; b < band_thickness; ++b) {
            uint8_t *dest = ring + (size_t)head * row_bytes;
            memcpy(dest, palette_row, row_bytes);
            head = (head + 1) % H;
        }
        /* immediately overwrite next positions with transparent rows to ensure thin band and free space:
           we keep ring filled with transparent rows except where palette was written; to keep speed we
           write only the palette rows and rely on ring initialization for remaining rows.
        */

        /* render ring to XImage: newest appears at y=0 */
        uint8_t *dst_base = (uint8_t*)xim->data;
        /* copy contiguous block in one or two memcpy calls to minimize loop overhead */
        int newest_index = (head - 1 + H) % H;
        int first_block_rows = H - (newest_index + 1);
        /* layout: newest at y=0 corresponds to index newest_index, then newest_index-1 -> y=1, ... wrap */
        /* We'll copy in two passes for contiguous memory */
        int top_idx = newest_index;
        /* copy from top_idx down to 0 (top block) */
        size_t top_rows = (size_t)(top_idx + 1);
        size_t top_bytes = top_rows * row_bytes;
        size_t dst_offset = 0;
        if (top_rows > 0) {
            memcpy(dst_base + dst_offset, ring + (size_t)0 * row_bytes, top_bytes);
            dst_offset += top_bytes;
        }
        /* copy remaining rows from ring[top_idx+1 .. H-1] to bottom of image */
        size_t rem_rows = (size_t)H - top_rows;
        if (rem_rows > 0) {
            memcpy(dst_base + dst_offset, ring + top_bytes, rem_rows * row_bytes);
        }

        XShmPutImage(dpy, overlay, gc, xim, 0,0,0,0, W, H, False);
        XFlush(dpy);

        /* events: allow quit */
        while (XPending(dpy)) {
            XEvent ev; XNextEvent(dpy, &ev);
            if (ev.type == KeyPress) {
                KeySym ks = XLookupKeysym(&ev.xkey, 0);
                if (ks == XK_q || ks == XK_Q) running = 0;
            }
        }

        /* advance time, small sleep */
        t += dt;
        usleep((useconds_t)(dt * 1e6));
    }

    free(palette_row);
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

