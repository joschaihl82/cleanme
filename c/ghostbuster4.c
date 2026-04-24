// rapid_noise_x11.c
// Sehr schnelle zufällige Bildausgabe mit Xlib
// Kompilieren: gcc -O2 -Wall -o rapid_noise_x11 rapid_noise_x11.c -lX11 -lm

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <time.h>
#include <math.h>
#include <signal.h>

static volatile int running = 1;

void handle_sigint(int sig) {
    (void)sig;
    running = 0;
}

unsigned int rnd_u32() {
    return ((unsigned int)rand() << 16) ^ (unsigned int)rand();
}

int main() {
    signal(SIGINT, handle_sigint);
    srand((unsigned int)time(NULL) ^ (unsigned int)getpid());

    Display *dpy = XOpenDisplay(NULL);
    if (!dpy) {
        fprintf(stderr, "Fehler: Kann X-Display nicht öffnen\n");
        return 1;
    }

    int screen = DefaultScreen(dpy);
    Window root = RootWindow(dpy, screen);

    int screen_w = DisplayWidth(dpy, screen);
    int screen_h = DisplayHeight(dpy, screen);

    XSetWindowAttributes attrs;
    attrs.override_redirect = True;
    attrs.background_pixel = BlackPixel(dpy, screen);
    attrs.event_mask = ExposureMask | KeyPressMask | StructureNotifyMask;

    Window win = XCreateWindow(
        dpy, root,
        0, 0, screen_w, screen_h, 0,
        CopyFromParent, InputOutput, CopyFromParent,
        CWOverrideRedirect | CWBackPixel | CWEventMask, &attrs
    );

    XMapRaised(dpy, win);
    XFlush(dpy);

    GC gc = XCreateGC(dpy, win, 0, NULL);

    // Backing pixmap to reduce flicker
    Pixmap back = XCreatePixmap(dpy, win, screen_w, screen_h, DefaultDepth(dpy, screen));
    XGCValues gcv;
    gcv.graphics_exposures = False;
    XChangeGC(dpy, gc, GCGraphicsExposures, &gcv);

    // Parameters zur Steuerung
    const int shapes_per_frame = 120;   // Anzahl zufälliger Formen pro Frame
    const useconds_t frame_delay_us = 5000; // 5000us = 200 FPS (anpassen nach Bedarf)
    const int max_size = (screen_w < screen_h ? screen_w : screen_h) / 6;

    // Zustände für einige fokussierte Objekte, die sich bewegen
    const int movers = 8;
    int mx[movers], my[movers], mvx[movers], mvy[movers], msize[movers], mcol[movers];

    for (int i = 0; i < movers; ++i) {
        mx[i] = rand() % screen_w;
        my[i] = rand() % screen_h;
        mvx[i] = (rand() % 11) - 5;
        mvy[i] = (rand() % 11) - 5;
        if (mvx[i] == 0 && mvy[i] == 0) mvx[i] = 1;
        msize[i] = 20 + (rand() % (max_size));
        mcol[i] = rnd_u32() & 0xFFFFFF;
    }

    // Hauptschleife
    while (running) {
        // Reagiere auf Pending Events minimal, damit Fenster-Manager nicht meckert
        while (XPending(dpy)) {
            XEvent e;
            XNextEvent(dpy, &e);
            if (e.type == ConfigureNotify) {
                XConfigureEvent ce = e.xconfigure;
                if (ce.width != screen_w || ce.height != screen_h) {
                    screen_w = ce.width;
                    screen_h = ce.height;
                    XFreePixmap(dpy, back);
                    back = XCreatePixmap(dpy, win, screen_w, screen_h, DefaultDepth(dpy, screen));
                }
            }
        }

        // Fülle Hintergrund zufällig leicht transparent-ähnlich durch Muster
        unsigned int base_color = rnd_u32() & 0xFFFFFF;
        XSetForeground(dpy, gc, base_color);
        XFillRectangle(dpy, back, gc, 0, 0, screen_w, screen_h);

        // Zeichne viele zufällige Formen
        for (int i = 0; i < shapes_per_frame; ++i) {
            int ty = rand() % 3;
            int x = rand() % screen_w;
            int y = rand() % screen_h;
            int w = 1 + rand() % max_size;
            int h = 1 + rand() % max_size;
            unsigned int color = rnd_u32() & 0xFFFFFF;
            XSetForeground(dpy, gc, color);

            if (ty == 0) {
                // Rechteck
                XFillRectangle(dpy, back, gc, x - w/2, y - h/2, w, h);
            } else if (ty == 1) {
                // Linie
                int x2 = x + ((int)rand() % (max_size*2)) - max_size;
                int y2 = y + ((int)rand() % (max_size*2)) - max_size;
                XDrawLine(dpy, back, gc, x, y, x2, y2);
            } else {
                // Kreis approximiert mit FillArc
                XFillArc(dpy, back, gc, x - w/2, y - w/2, w, w, 0, 360*64);
            }
        }

        // Zeichne fokussierte, sich bewegende Objekte und erzeuge "Geisterirreführungen"
        for (int i = 0; i < movers; ++i) {
            // Aktualisiere Position
            mx[i] += mvx[i];
            my[i] += mvy[i];
            if (mx[i] < 0 || mx[i] > screen_w) mvx[i] = -mvx[i] + ((rand()%3)-1);
            if (my[i] < 0 || my[i] > screen_h) mvy[i] = -mvy[i] + ((rand()%3)-1);

            // Zufallsflimmern zur Irreführung
            int copies = 3 + (rand() % 6);
            for (int c = 0; c < copies; ++c) {
                int ox = mx[i] + ((rand()%201)-100);
                int oy = my[i] + ((rand()%201)-100);
                unsigned int col = (mcol[i] ^ (rnd_u32() & 0xFFFFFF)) & 0xFFFFFF;
                XSetForeground(dpy, gc, col);
                int s = msize[i] / (1 + (rand()%3));
                XFillArc(dpy, back, gc, ox - s/2, oy - s/2, s, s, 0, 360*64);
            }
        }

        // Kopiere Backbuffer auf Fenster
        XCopyArea(dpy, back, win, gc, 0, 0, (unsigned int)screen_w, (unsigned int)screen_h, 0, 0);
        XFlush(dpy);

        // Sehr kurze Pause, anpassen um CPU/Display zu schonen
        if (frame_delay_us > 0) usleep(frame_delay_us);
    }

    // Aufräumen
    XFreePixmap(dpy, back);
    XFreeGC(dpy, gc);
    XDestroyWindow(dpy, win);
    XCloseDisplay(dpy);
    return 0;
}

