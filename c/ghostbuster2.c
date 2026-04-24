#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <time.h>

void hsv_to_rgb(float h, float s, float v, int *r, int *g, int *b) {
    float c = v * s;
    float x = c * (1 - fabs(fmod(h * 6, 2) - 1));
    float m = v - c;
    float r_, g_, b_;

    if (h < 1.0/6)      { r_ = c; g_ = x; b_ = 0; }
    else if (h < 2.0/6) { r_ = x; g_ = c; b_ = 0; }
    else if (h < 3.0/6) { r_ = 0; g_ = c; b_ = x; }
    else if (h < 4.0/6) { r_ = 0; g_ = x; b_ = c; }
    else if (h < 5.0/6) { r_ = x; g_ = 0; b_ = c; }
    else               { r_ = c; g_ = 0; b_ = x; }

    *r = (int)((r_ + m) * 255);
    *g = (int)((g_ + m) * 255);
    *b = (int)((b_ + m) * 255);
}

void set_fullscreen(Display *dpy, Window win) {
    Atom wm_state = XInternAtom(dpy, "_NET_WM_STATE", False);
    Atom fullscreen = XInternAtom(dpy, "_NET_WM_STATE_FULLSCREEN", False);

    XEvent xev = {0};
    xev.type = ClientMessage;
    xev.xclient.window = win;
    xev.xclient.message_type = wm_state;
    xev.xclient.format = 32;
    xev.xclient.data.l[0] = 1; // _NET_WM_STATE_ADD
    xev.xclient.data.l[1] = fullscreen;
    xev.xclient.data.l[2] = 0;

    XSendEvent(dpy, DefaultRootWindow(dpy), False,
               SubstructureRedirectMask | SubstructureNotifyMask, &xev);
}

int main() {
    Display *dpy = XOpenDisplay(NULL);
    if (!dpy) {
        fprintf(stderr, "Fehler: Kein Display gefunden.\n");
        return 1;
    }

    int screen = DefaultScreen(dpy);
    int width = DisplayWidth(dpy, screen);
    int height = DisplayHeight(dpy, screen);

    Window win = XCreateSimpleWindow(dpy, RootWindow(dpy, screen),
                                     0, 0, width, height, 0,
                                     BlackPixel(dpy, screen),
                                     BlackPixel(dpy, screen));
    set_fullscreen(dpy, win);
    XMapWindow(dpy, win);
    XFlush(dpy);

    GC gc = XCreateGC(dpy, win, 0, NULL);

    float base_hue = 0.0;
    float t = 0.0;
    int toggle = 0;

    while (1) {
        float speed = 0.005 + 0.01 * (sin(t) + 1.0) / 2.0;
        t += speed;

        float hue = toggle ? base_hue : fmod(base_hue + 0.5, 1.0);
        toggle = !toggle;

        int r, g, b;
        hsv_to_rgb(hue, 1.0, 1.0, &r, &g, &b);

        XSetForeground(dpy, gc, (r << 16) | (g << 8) | b);
        XFillRectangle(dpy, win, gc, 0, 0, width, height);
        XFlush(dpy);
    }

    XCloseDisplay(dpy);
    return 0;
}

