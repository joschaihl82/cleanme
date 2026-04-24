// geiger_usvh_gpio.c
// Zählt Impulse über ein Zeitfenster und berechnet µSv/h.
// Hinweis: GPIO-Zugriff ist plattformspezifisch; hier wird /sys/class/gpio verwendet (alt).
// Für Raspberry Pi nutze besser libgpiod (v2) und edge-events.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>

// Gerätespezifischer Faktor (µSv/h pro CPM) – Herstellerangabe!
static const double CPM_TO_USVH = 0.0057; // Platzhalter

static inline double now_s(void) {
    struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}

int main(void) {
    // TODO: GPIO initialisieren (Export, Richtung, Edge=falling/rising, fd öffnen).
    // Dieser Teil hängt von deiner Plattform ab; ersetze ihn durch libgpiod-Event-Loop.
    fprintf(stderr, "GPIO-Teil ist Platzhalter. Bitte libgpiod-Event-API nutzen.\n");

    // Beispielhafte Zähllogik (ohne echten GPIO): ersetze "pulse_count" durch echte Events.
    double window_s = 60.0; // Messfenster
    double t_start = now_s();
    unsigned long pulse_count = 0;

    while (1) {
        // pulse_count++ bei jedem echten GPIO-Edge-Event
        // Platzhalter: warte auf externen Event-Callback

        // Fensterende prüfen
        double t_now = now_s();
        double dt = t_now - t_start;
        if (dt >= window_s) {
            double cpm = (pulse_count / dt) * 60.0;
            double usvh = cpm * CPM_TO_USVH;
            printf("CPM=%.2f | µSv/h=%.6f\n", cpm, usvh);
            pulse_count = 0;
            t_start = t_now;
        }
        // kleine Pause, falls keine Events (optional):
        usleep(10000);
    }
    return 0;
}

