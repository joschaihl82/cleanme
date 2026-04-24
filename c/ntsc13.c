// overlay_ring_fast_step.c
// Compile: gcc -O3 -march=native -funroll-loops -pipe -o overlay_ring_fast_step overlay_ring_fast_step.c -lX11 -lXext -lXrender -lm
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
#include <errno.h>

static volatile int running = 1;
static void onint(int) { running = 0; }

static int find_argb_visual(Display *dpy, XVisualInfo *out) {
    XVisualInfo tmpl; tmpl.screen = DefaultScreen(dpy);
    int n=0;
    XVisualInfo *vis = XGetVisualInfo(dpy, VisualScreenMask, &tmpl, &n);
    if (!vis || n<=0) { if (vis) XFree(vis); return 0; }
    for (int i=0;i<n;++i) {
        if (vis[i].depth==32 &&
           (vis[i].visual->class==TrueColor || vis[i].visual->class==DirectColor)) { *out = vis[i]; XFree(vis); return 1; }
    }
    XFree(vis); return 0;
}

/* integer HSV->RGB 0..255 (fast approximate) */
static inline void hsv8_to_rgb8(uint8_t h, uint8_t s, uint8_t v, uint8_t *r, uint8_t *g, uint8_t *b) {
    if (s == 0) { *r = *g = *b = v; return; }
    uint8_t region = h / 43;               /* 0..5 */
    uint8_t rem = (h - region * 43) * 6;   /* 0..255 */
    uint16_t p = (uint16_t)((uint32_t)v * (255 - s) / 255);
    uint16_t q = (uint16_t)((uint32_t)v * (255 - ((uint32_t)s * rem / 255)) / 255);
    uint16_t t = (uint16_t)((uint32_t)v * (255 - ((uint32_t)s * (255 - rem) / 255)) / 255);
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
    if (!find_argb_visual(dpy,&vinfo)) { fprintf(stderr,"no 32-bit visual\n"); XCloseDisplay(dpy); return 1; }

    int scr = DefaultScreen(dpy);
    Window root = RootWindow(dpy,scr);
    int W = DisplayWidth(dpy,scr), H = DisplayHeight(dpy,scr);

    Colormap col = XCreateColormap(dpy, root, vinfo.visual, AllocNone);
    XSetWindowAttributes swa; swa.colormap = col; swa.background_pixel = 0; swa.border_pixel = 0; swa.override_redirect = True;

    Window overlay = XCreateWindow(dpy, root, 0,0, W, H, 0, vinfo.depth, InputOutput, vinfo.visual,
                                   CWColormap|CWBackPixel|CWBorderPixel|CWOverrideRedirect, &swa);
    if (!overlay) { fprintf(stderr,"XCreateWindow failed\n"); XCloseDisplay(dpy); return 1; }

    int shape_ev=0, shape_err=0;
    if (XShapeQueryExtension(dpy,&shape_ev,&shape_err)) XShapeCombineMask(dpy, overlay, ShapeInput, 0,0, None, ShapeSet);
    else XSelectInput(dpy, overlay, ExposureMask|KeyPressMask);

    XMapWindow(dpy, overlay); XRaiseWindow(dpy, overlay); XFlush(dpy);

    XShmSegmentInfo shminfo;
    XImage *xim = XShmCreateImage(dpy, vinfo.visual, vinfo.depth, ZPixmap, NULL, &shminfo, W, H);
    if (!xim) { fprintf(stderr,"XShmCreateImage failed\n"); XDestroyWindow(dpy,overlay); XCloseDisplay(dpy); return 1; }
    size_t xim_stride = (size_t)xim->bytes_per_line;
    size_t xim_size = xim_stride * (size_t)xim->height;
    shminfo.shmid = shmget(IPC_PRIVATE, xim_size, IPC_CREAT | 0600);
    if (shminfo.shmid < 0) { perror("shmget"); XDestroyImage(xim); XDestroyWindow(dpy,overlay); XCloseDisplay(dpy); return 1; }
    shminfo.shmaddr = xim->data = shmat(shminfo.shmid, 0, 0);
    if (xim->data == (char*)-1) { perror("shmat"); shmctl(shminfo.shmid, IPC_RMID,0); XDestroyImage(xim); XDestroyWindow(dpy,overlay); XCloseDisplay(dpy); return 1; }
    shminfo.readOnly = False;
    if (!XShmAttach(dpy,&shminfo)) { fprintf(stderr,"XShmAttach failed\n"); shmdt(shminfo.shmaddr); shmctl(shminfo.shmid, IPC_RMID,0); XDestroyImage(xim); XDestroyWindow(dpy,overlay); XCloseDisplay(dpy); return 1; }
    shmctl(shminfo.shmid, IPC_RMID, 0);

    GC gc = XCreateGC(dpy, overlay, 0, NULL);
    int bytespp = xim->bits_per_pixel / 8;
    int big_end = (ImageByteOrder(dpy) == MSBFirst);

    /* ring buffer rows */
    const size_t row_bytes = (size_t)W * (size_t)bytespp;
    uint8_t *ring = NULL;
    if (posix_memalign((void**)&ring, 64, (size_t)H * row_bytes) != 0) { fprintf(stderr,"posix_memalign failed\n"); return 1; }
    memset(ring, 0, (size_t)H * row_bytes);

    /* precompute HSV->RGB palette for width W into 256-hue table to reuse */
    uint8_t *palette_row = NULL;
    if (posix_memalign((void**)&palette_row, 64, row_bytes) != 0) { free(ring); fprintf(stderr,"alloc failed\n"); return 1; }

    const int band_thickness = 2;                 /* thin band; increase if desired */
    const uint8_t alpha_val = (uint8_t)round(255.0 * 0.90); /* alpha 90% opaque */
    int head = 0;

    /* step control (1..100) adjustable with + and - keys */
    int step = 1;                                 /* default vertical step (1..100) */

    double t = 0.0;
    const double dt = 1.0/240.0;                  /* attempt fast updates */
    const double hue_speed = 0.0009;             /* slow drift */

    /* small temp transparent row to fill when needed */
    uint8_t *transparent_row = NULL;
    if (posix_memalign((void**)&transparent_row, 64, row_bytes) != 0) { free(ring); free(palette_row); fprintf(stderr,"alloc failed\n"); return 1; }
    memset(transparent_row, 0, row_bytes);

    while (running) {
        /* build palette row once per frame (cheap) */
        /* hue per x using integer mapping (0..255) */
        for (int x=0;x<W;++x) {
            /* hue map: 0..255 across width with global drift */
            uint8_t hue = (uint8_t)fmod((double)(x * 256.0 / W) + t * 256.0 * hue_speed, 256.0);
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

        /* write 'step' newest rows into ring as palette rows (thin band repeated if band_thickness>1) */
        for (int s = 0; s < step; ++s) {
            /* first write band_thickness rows of palette (so each advance may write multiple rows) */
            for (int b = 0; b < band_thickness; ++b) {
                uint8_t *dest = ring + (size_t)head * row_bytes;
                memcpy(dest, palette_row, row_bytes);
                head = (head + 1) % H;
            }
            /* then write one transparent row to separate bands if desired (optional) */
            uint8_t *dest = ring + (size_t)head * row_bytes;
            memcpy(dest, transparent_row, row_bytes);
            head = (head + 1) % H;
        }

        /* render ring to XImage - newest at y=0
           We can copy in two memcpy calls for contiguous segments for speed.
        */
        uint8_t *dst_base = (uint8_t*)xim->data;
        /* newest is at head-1 */
        int newest = head - 1; if (newest < 0) newest += H;
        /* copy from ring[newest+1 .. H-1] then ring[0..newest] appropriately to produce newest at top */
        /* compute contiguous tail block starting at (newest+1) */
        int start_idx = (newest + 1) % H;
        int first_block_rows = H - start_idx; /* number of contiguous rows from start_idx to H-1 */
        size_t first_bytes = (size_t)first_block_rows * row_bytes;
        if (first_block_rows > 0) {
            memcpy(dst_base, ring + (size_t)start_idx * row_bytes, first_bytes);
        }
        size_t second_bytes = (size_t)(H - first_block_rows) * row_bytes;
        if (second_bytes > 0) {
            memcpy(dst_base + first_bytes, ring + 0, second_bytes);
        }

        XShmPutImage(dpy, overlay, gc, xim, 0,0,0,0, W, H, False);
        XFlush(dpy);

        /* input handling: + to increase step, - to decrease; q to quit */
        while (XPending(dpy)) {
            XEvent ev; XNextEvent(dpy, &ev);
            if (ev.type == KeyPress) {
                KeySym ks = XLookupKeysym(&ev.xkey, 0);
                if (ks == XK_q || ks == XK_Q) { running = 0; break; }
                if (ks == XK_plus || ks == XK_equal) { step++; if (step > 100) step = 100; }
                if (ks == XK_minus || ks == XK_underscore) { step--; if (step < 1) step = 1; }
            }
        }

        t += dt;
        /* busy-sleep small; letting CPU run is intended for speed; increase usleep to reduce CPU */
        usleep( (useconds_t)(dt * 1e6) );
    }

    free(transparent_row);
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

