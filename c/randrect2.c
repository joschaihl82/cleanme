// overlay_bubbles_faint.c
// Compile: gcc -O2 -o overlay_bubbles_faint overlay_bubbles_faint.c -lX11 -lXext -lXrender -lm
// Run: ./overlay_bubbles_faint
// Sichtbares ARGB-Overlay mit sehr hoher Transparenz (Rechtecke ~99.9% transparent) und sehr dezenten Seifenblasen.

#define _GNU_SOURCE
#include <X11/Xlib.h>
#include <X11/Xutil.h>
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
#include <math.h>

static volatile int running = 1;
static void onint(int s){ (void)s; running = 0; }

/* --- helpers --- */
static inline float frandf(void){ return (float)rand() / (float)RAND_MAX; }
static inline int irand(int a, int b){ return a + (rand() % (b - a + 1)); }

/* draw_rect_argb: alpha blending for ARGB/ZPixmap memory */
static void draw_rect_argb(uint8_t *dst, int img_w, int img_h, int bytespp, int big_endian,
                           int rx, int ry, int rw, int rh, uint8_t a, uint8_t r, uint8_t g, uint8_t b)
{
    if (rx < 0) { rw += rx; rx = 0; }
    if (ry < 0) { rh += ry; ry = 0; }
    if (rx >= img_w || ry >= img_h) return;
    if (rx + rw > img_w) rw = img_w - rx;
    if (ry + rh > img_h) rh = img_h - ry;
    if (rw <= 0 || rh <= 0) return;

    float af = a / 255.0f;
    float oma = 1.0f - af;
    for (int y = 0; y < rh; ++y) {
        uint8_t *p = dst + ((ry + y) * img_w + rx) * bytespp;
        for (int x = 0; x < rw; ++x) {
            uint8_t db=0,dg=0,dr=0,da=0;
            if (bytespp >= 4) {
                if (big_endian) { da = p[0]; dr = p[1]; dg = p[2]; db = p[3]; }
                else            { db = p[0]; dg = p[1]; dr = p[2]; da = p[3]; }
            } else if (bytespp == 3) { dr = p[0]; dg = p[1]; db = p[2]; da = 255; }
            uint8_t nr = (uint8_t)(r * af + dr * oma + 0.5f);
            uint8_t ng = (uint8_t)(g * af + dg * oma + 0.5f);
            uint8_t nb = (uint8_t)(b * af + db * oma + 0.5f);
            uint8_t na = (uint8_t)(255 * (af + (da/255.0f) * oma) + 0.5f);
            if (bytespp >= 4) {
                if (big_endian) { p[0]=na; p[1]=nr; p[2]=ng; p[3]=nb; }
                else            { p[0]=nb; p[1]=ng; p[2]=nr; p[3]=na; }
            } else if (bytespp == 3) {
                p[0]=nr; p[1]=ng; p[2]=nb;
            }
            p += bytespp;
        }
    }
}

/* Bubble structure and renderer */
typedef struct { float x,y,vx,vy,r,life,phase; } Bubble;
static void draw_bubble_argb(uint8_t *dst, int img_w, int img_h, int bytespp, int big_endian,
                             Bubble *bub, uint8_t base_r, uint8_t base_g, uint8_t base_b, float global_alpha_scale)
{
    int cx = (int)roundf(bub->x);
    int cy = (int)roundf(bub->y);
    int R = (int)ceilf(bub->r);
    int sx = cx - R, sy = cy - R, ex = cx + R, ey = cy + R;
    if (ex < 0 || ey < 0 || sx >= img_w || sy >= img_h) return;
    for (int y = sy; y <= ey; ++y) {
        if (y < 0 || y >= img_w) continue;
        for (int x = sx; x <= ex; ++x) {
            if (x < 0 || x >= img_w) continue;
            float dx = x - bub->x;
            float dy = y - bub->y;
            float d = sqrtf(dx*dx + dy*dy);
            if (d > bub->r) continue;
            float t = d / bub->r;
            float rim = expf(- (t - 0.9f) * (t - 0.9f) * 50.0f);
            if (rim < 0.0f) rim = 0.0f;
            float inner = (1.0f - t) * 0.6f;
            float af = fminf(1.0f, rim*0.6f + inner*0.8f) * bub->life;
            af *= global_alpha_scale; /* scale down to achieve ~99.9% transparency */
            if (af <= 0.0f) continue;
            float shimmer = 0.5f + 0.5f * sinf(bub->phase + d*0.15f);
            uint8_t a = (uint8_t)fmaxf(0.0f, fminf(255.0f, af * 255.0f));
            uint8_t rr = (uint8_t)fminf(255.0f, base_r * (0.6f + 0.4f*shimmer));
            uint8_t gg = (uint8_t)fminf(255.0f, base_g * (0.6f + 0.4f*shimmer));
            uint8_t bb = (uint8_t)fminf(255.0f, base_b * (0.6f + 0.4f*shimmer));
            uint8_t *p = dst + (y * img_w + x) * bytespp;
            uint8_t db=0,dg=0,dr=0,da=0;
            if (bytespp >= 4) {
                if (big_endian) { da = p[0]; dr = p[1]; dg = p[2]; db = p[3]; }
                else            { db = p[0]; dg = p[1]; dr = p[2]; da = p[3]; }
            } else if (bytespp == 3) { dr = p[0]; dg = p[1]; db = p[2]; da = 255; }
            float af_f = a / 255.0f;
            float oma = 1.0f - af_f;
            uint8_t nr = (uint8_t)(rr * af_f + dr * oma + 0.5f);
            uint8_t ng = (uint8_t)(gg * af_f + dg * oma + 0.5f);
            uint8_t nb = (uint8_t)(bb * af_f + db * oma + 0.5f);
            uint8_t na = (uint8_t)(255 * (af_f + (da/255.0f) * oma) + 0.5f);
            if (bytespp >= 4) {
                if (big_endian) { p[0]=na; p[1]=nr; p[2]=ng; p[3]=nb; }
                else            { p[0]=nb; p[1]=ng; p[2]=nr; p[3]=na; }
            } else if (bytespp == 3) {
                p[0]=nr; p[1]=ng; p[2]=nb;
            }
        }
    }
}

int main(void) {
    signal(SIGINT, onint);
    srand((unsigned)time(NULL) ^ (unsigned)getpid());

    Display *dpy = XOpenDisplay(NULL);
    if (!dpy) { fprintf(stderr,"XOpenDisplay failed\n"); return 1; }

    int shape_ev=0, shape_err=0;
    int have_shape = XShapeQueryExtension(dpy, &shape_ev, &shape_err);

    int shm_maj=0, shm_min=0; Bool shm_pix=0;
    if (!XShmQueryVersion(dpy, &shm_maj, &shm_min, &shm_pix)) {
        fprintf(stderr,"XShm not available\n"); XCloseDisplay(dpy); return 1;
    }

    XVisualInfo tmpl; tmpl.screen = DefaultScreen(dpy);
    int nvis=0;
    XVisualInfo *vis = XGetVisualInfo(dpy, VisualScreenMask, &tmpl, &nvis);
    XVisualInfo vinfo; int found = 0;
    if (vis) {
        for (int i=0;i<nvis;++i) {
            if (vis[i].depth == 32 &&
               (vis[i].visual->class == TrueColor || vis[i].visual->class == DirectColor)) {
                vinfo = vis[i]; found = 1; break;
            }
        }
        XFree(vis);
    }
    if (!found) { fprintf(stderr,"No 32-bit ARGB visual\n"); XCloseDisplay(dpy); return 1; }

    int scr = DefaultScreen(dpy);
    Window root = RootWindow(dpy, scr);
    int scr_w = DisplayWidth(dpy, scr), scr_h = DisplayHeight(dpy, scr);

    Colormap col = XCreateColormap(dpy, root, vinfo.visual, AllocNone);
    XSetWindowAttributes swa;
    swa.colormap = col; swa.background_pixel = 0; swa.border_pixel = 0; swa.override_redirect = True; swa.event_mask = 0;

    Window overlay = XCreateWindow(dpy, root, 0, 0, scr_w, scr_h, 0,
                                   vinfo.depth, InputOutput, vinfo.visual,
                                   CWColormap | CWBackPixel | CWBorderPixel | CWOverrideRedirect | CWEventMask,
                                   &swa);
    if (!overlay) { fprintf(stderr,"XCreateWindow failed\n"); XCloseDisplay(dpy); return 1; }

    if (have_shape) {
        XShapeCombineMask(dpy, overlay, ShapeInput, 0, 0, None, ShapeSet);
    } else {
        fprintf(stderr,"Warning: XShape unavailable; overlay may intercept input\n");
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
    if (!XShmAttach(dpy, &shminfo)) { fprintf(stderr,"XShmAttach failed\n"); shmdt(shminfo.shmaddr); shmctl(shminfo.shmid, IPC_RMID, 0); XDestroyImage(xim); XDestroyWindow(dpy, overlay); XCloseDisplay(dpy); return 1; }
    shmctl(shminfo.shmid, IPC_RMID, 0);

    GC gc = XCreateGC(dpy, overlay, 0, NULL);
    int bytespp = xim->bits_per_pixel / 8;
    int big_endian = (ImageByteOrder(dpy) == MSBFirst);

    /* bubbles */
    const int MAX_BUBBLES = 48;
    Bubble *bubbles = calloc(MAX_BUBBLES, sizeof(Bubble));
    int bubble_count = MAX_BUBBLES / 2;
    for (int i = 0; i < bubble_count; ++i) {
        bubbles[i].x = frandf() * scr_w;
        bubbles[i].y = frandf() * scr_h;
        bubbles[i].r = 8.0f + frandf() * 60.0f;
        bubbles[i].vx = (frandf() - 0.5f) * 40.0f;
        bubbles[i].vy = (frandf() - 0.5f) * 40.0f;
        bubbles[i].life = 0.6f + frandf()*0.6f;
        bubbles[i].phase = frandf() * 6.2831853f;
    }

    const int RECTS_PER_FRAME = 80;
    const uint8_t RECT_ALPHA = 0x01; /* ~99.6% transparent */
    const float BUBBLE_GLOBAL_ALPHA_SCALE = 0.0035f; /* tune to get very faint bubbles (~0.35% max -> ~99.65% transparent) */

    struct timespec prev_ts;
    clock_gettime(CLOCK_MONOTONIC, &prev_ts);

    while (running) {
        struct timespec now;
        clock_gettime(CLOCK_MONOTONIC, &now);
        float dt = (now.tv_sec - prev_ts.tv_sec) + (now.tv_nsec - prev_ts.tv_nsec) * 1e-9f;
        if (dt <= 0.0f) dt = 0.016f;
        prev_ts = now;

        for (int i = 0; i < bubble_count; ++i) {
            Bubble *b = &bubbles[i];
            b->x += b->vx * dt;
            b->y += b->vy * dt;
            b->phase += dt * (0.5f + frandf());
            if (b->x < -b->r || b->x > scr_w + b->r || b->y < -b->r || b->y > scr_h + b->r) {
                b->x = frandf() * scr_w;
                b->y = frandf() * scr_h;
                b->r = 8.0f + frandf() * 60.0f;
                b->vx = (frandf() - 0.5f) * 40.0f;
                b->vy = (frandf() - 0.5f) * 40.0f;
                b->life = 0.6f + frandf()*0.6f;
                b->phase = frandf() * 6.2831853f;
            }
        }

        /* clear to transparent */
        uint8_t *dst = (uint8_t*)xim->data;
        size_t total_pixels = (size_t)scr_w * (size_t)scr_h;
        if (bytespp >= 4) memset(dst, 0x00, total_pixels * bytespp);
        else memset(dst, 0x00, total_pixels * bytespp);

        /* draw faint rectangles */
        for (int i = 0; i < RECTS_PER_FRAME; ++i) {
            int rw = irand(1, 25), rh = irand(1, 25);
            int rx = irand(0, scr_w - 1), ry = irand(0, scr_h - 1);
            if (rx + rw > scr_w) rw = scr_w - rx;
            if (ry + rh > scr_h) rh = scr_h - ry;
            uint8_t rr = 255;
            uint8_t gg = 40 + (rand() & 0x3F);
            uint8_t bb = 60 + (rand() & 0x3F);
            draw_rect_argb(dst, scr_w, scr_h, bytespp, big_endian, rx, ry, rw, rh, RECT_ALPHA, rr, gg, bb);
        }

        /* draw very faint bubbles */
        for (int i = 0; i < bubble_count; ++i) {
            uint8_t br = 220 + (rand() & 0x1F);
            uint8_t bg = 200 + (rand() & 0x1F);
            uint8_t bb = 255;
            draw_bubble_argb(dst, scr_w, scr_h, bytespp, big_endian, &bubbles[i], br, bg, bb, BUBBLE_GLOBAL_ALPHA_SCALE);
        }

        XShmPutImage(dpy, overlay, gc, xim, 0,0,0,0, scr_w, scr_h, False);
        XFlush(dpy);

        while (XPending(dpy)) { XEvent ev; XNextEvent(dpy, &ev); (void)ev; }

        usleep(25000); /* ~40 FPS */
    }

    XFreeGC(dpy, gc);
    XShmDetach(dpy, &shminfo);
    XDestroyImage(xim);
    shmdt(shminfo.shmaddr);
    XUnmapWindow(dpy, overlay);
    XDestroyWindow(dpy, overlay);
    XCloseDisplay(dpy);
    free(bubbles);
    return 0;
}

