#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <math.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdio.h>
#include <time.h>

#define WIDTH 800
#define HEIGHT 600

// HSV → RGB Umwandlung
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

int main() {
    Display *dpy = XOpenDisplay(NULL);
    if (!dpy) {
        fprintf(stderr, "Fehler: Kein Display gefunden.\n");
        return 1;
    }

    int screen = DefaultScreen(dpy);
    Window win = XCreateSimpleWindow(dpy, RootWindow(dpy, screen),
                                     0, 0, WIDTH, HEIGHT, 0,
                                     BlackPixel(dpy, screen),
                                     BlackPixel(dpy, screen));
    XMapWindow(dpy, win);
    XFlush(dpy);

    GC gc = XCreateGC(dpy, win, 0, NULL);

    float hue = 0.0;
    float speed = 0.01;
    float t = 0.0;

    while (1) {
        // Sinusmodulierte Geschwindigkeit
        speed = 0.005 + 0.01 * (sin(t) + 1.0) / 2.0;
        hue += speed;
        if (hue > 1.0) hue -= 1.0;

        int r, g, b;
        hsv_to_rgb(hue, 1.0, 1.0, &r, &g, &b);

        XSetForeground(dpy, gc, (r << 16) | (g << 8) | b);
        XFillRectangle(dpy, win, gc, 0, 0, WIDTH, HEIGHT);
        XFlush(dpy);

        t += 0.05; // Zeitparameter für Sinus
    }

    XCloseDisplay(dpy);
    return 0;
}

