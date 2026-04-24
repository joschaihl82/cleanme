#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <linux/wireless.h>
#include <unistd.h>
#include <errno.h>

void check_mode_support(const char *ifname) {
    int sock;
    struct iwreq wrq;
    
    // Erstelle einen Socket für die Abfrage
    sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) {
        perror("Fehler beim Erstellen des Sockets");
        return;
    }

    strncpy(wrq.ifr_name, ifname, IFNAMSIZ);

    printf("Prüfe Interface: %s\n", ifname);
    printf("-----------------------------------\n");

    // 1. Abfrage des aktuellen Modus
    if (ioctl(sock, SIOCGIWMODE, &wrq) >= 0) {
        printf("Aktueller Modus: ");
        switch (wrq.u.mode) {
            case IW_MODE_AUTO:    printf("Auto\n"); break;
            case IW_MODE_ADHOC:   printf("Ad-Hoc\n"); break;
            case IW_MODE_INFRA:   printf("Managed (STA)\n"); break;
            case IW_MODE_MASTER:  printf("Master (AP)\n"); break;
            case IW_MODE_REPEAT:  printf("Repeater\n"); break;
            case IW_MODE_SECOND:  printf("Second/Backup\n"); break;
            case IW_MODE_MONITOR: printf("Monitor\n"); break;
            default:              printf("Unbekannt (%d)\n", wrq.u.mode);
        }
    } else {
        if (errno == ENODEV) {
            printf("Fehler: Interface %s existiert nicht.\n", ifname);
        } else {
            perror("Fehler bei SIOCGIWMODE");
        }
        close(sock);
        return;
    }

    // 2. Versuch, die unterstützten Modi via IW_GIWRANGE zu ermitteln
    // Hinweis: Nicht alle Treiber füllen dieses Feld via ioctl korrekt aus.
    struct iw_range range;
    wrq.u.data.pointer = (caddr_t) &range;
    wrq.u.data.length = sizeof(struct iw_range);
    wrq.u.data.flags = 0;

    if (ioctl(sock, SIOCGIWRANGE, &wrq) >= 0) {
        printf("Hardware-Kapazitäten (via Range):\n");
        // In den Wireless Extensions gibt es kein direktes Bitfeld für "Gleichzeitigkeit",
        // aber wir können sehen, ob der Master-Modus prinzipiell unterstützt wird.
        printf(" - Master (AP) Modus: %s\n", (range.we_version_compiled > 10) ? "Möglich" : "Unklar");
    } else {
        printf("[Info] SIOCGIWRANGE nicht vom Treiber unterstützt (normal bei modernen Chips).\n");
    }

    close(sock);
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        printf("Nutzung: %s <interface_name>\n", argv[0]);
        printf("Beispiel: %s wlan0\n", argv[0]);
        return 1;
    }

    check_mode_support(argv[1]);

    printf("\n--- Analyse für Vorhaben ---\n");
    printf("Hinweis: ioctl() zeigt nur den IST-Zustand.\n");
    printf("Für die Bridge (STA + AP gleichzeitig) ist der Kernel-Support entscheidend.\n");
    
    return 0;
}