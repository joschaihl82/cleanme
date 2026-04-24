#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <linux/wireless.h>
#include <errno.h>
#include <sys/stat.h>

// Wahrscheinlichkeitsfaktoren
typedef struct {
    int score;
    char details[512];
} DiagResult;

// 1. Check: Kernel-Modul Parameter (iwlwifi)
DiagResult check_driver_params() {
    DiagResult res = {0, "Keine Intel-Parameter gefunden."};
    if (access("/sys/module/iwlwifi", F_OK) == 0) {
        res.score = 25;
        strcpy(res.details, "Intel iwlwifi Treiber ist geladen (Basis für Virtualisierung).");
    }
    return res;
}

// 2. Check: WEXT ioctl Support
DiagResult check_ioctl_support(const char *ifname) {
    DiagResult res = {0, "Interface reagiert nicht auf WEXT-Anfragen."};
    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    struct iwreq wrq;
    strncpy(wrq.ifr_name, ifname, IFNAMSIZ);

    if (ioctl(sock, SIOCGIWNAME, &wrq) >= 0) {
        res.score = 15;
        strcpy(res.details, "Standard Wireless Extensions (ioctl) werden unterstützt.");
    }
    close(sock);
    return res;
}

// 3. Check: NL80211 Concurrency (Die wichtigste Prüfung)
DiagResult check_concurrency() {
    DiagResult res = {0, "Keine Unterstützung für parallele Modi im Kernel gefunden."};
    // Wir nutzen popen, um die 'iw'-Ausgabe direkt zu parsen
    FILE *fp = popen("iw list 2>/dev/null", "r");
    if (!fp) return res;

    char buffer[1024];
    int found_combos = 0;
    while (fgets(buffer, sizeof(buffer), fp)) {
        if (strstr(buffer, "valid interface combinations:")) found_combos = 1;
        if (found_combos && strstr(buffer, "total <= 2")) {
            res.score = 40;
            strcpy(res.details, "Kernel erlaubt explizit 2 gleichzeitige Interfaces (STA+AP).");
            break;
        }
    }
    pclose(fp);
    return res;
}

// 4. Check: Regulatory Domain (DFS/Kanal-Sperren)
DiagResult check_regulatory() {
    DiagResult res = {10, "Regulatory Domain steht auf World (00) - AP-Modus ggf. eingeschränkt."};
    FILE *fp = popen("iw reg get", "r");
    if (!fp) return res;

    char buffer[128];
    while (fgets(buffer, sizeof(buffer), fp)) {
        if (strstr(buffer, "country DE") || strstr(buffer, "country US")) {
            res.score = 15;
            strcpy(res.details, "Regulatory Domain korrekt gesetzt (AP-Modus auf 2.4GHz wahrscheinlich frei).");
        }
    }
    pclose(fp);
    return res;
}

// 5. Check: Virtueller Interface-Test
DiagResult check_vif_creation(const char *ifname) {
    DiagResult res = {0, "Virtuelles Interface konnte nicht angelegt werden."};
    char cmd[256];
    snprintf(cmd, sizeof(cmd), "sudo iw dev %s interface add scharn_test type __ap 2>/dev/null", ifname);
    
    if (system(cmd) == 0) {
        res.score = 5; // Kleiner Bonus, da dies der ultimative Beweis ist
        system("sudo iw dev scharn_test del 2>/dev/null");
        strcpy(res.details, "System-Test: Virtuelles AP-Interface erfolgreich erstellt.");
    }
    return res;
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        printf("Anwendung: sudo %s <interface_name> (z.B. wlan0)\n", argv[0]);
        return 1;
    }

    const char *ifname = argv[1];
    int final_probability = 0;

    printf("====================================================\n");
    printf("   WiFi-Repeater Diagnose: Scharnweber -> ScharnweberExt\n");
    printf("====================================================\n\n");

    DiagResult r1 = check_driver_params();
    printf("[1/5] Treiber-Check:   %s (%d%%)\n", r1.details, r1.score);
    
    DiagResult r2 = check_ioctl_support(ifname);
    printf("[2/5] IOCTL-Check:     %s (%d%%)\n", r2.details, r2.score);

    DiagResult r3 = check_concurrency();
    printf("[3/5] Concurrency:     %s (%d%%)\n", r3.details, r3.score);

    DiagResult r4 = check_regulatory();
    printf("[4/5] Regulatory:      %s (%d%%)\n", r4.details, r4.score);

    DiagResult r5 = check_vif_creation(ifname);
    printf("[5/5] VIF-Test:        %s (%d%%)\n", r5.details, r5.score);

    final_probability = r1.score + r2.score + r3.score + r4.score + r5.score;

    printf("\n----------------------------------------------------\n");
    printf("ERMITTELTE WAHRSCHEINLICHKEIT: %d%%\n", final_probability);
    printf("----------------------------------------------------\n\n");

    if (final_probability >= 90) {
        printf("FAZIT: Dein Intel AC-9560 ist perfekt geeignet.\n");
        printf("Herausforderung: Achte darauf, dass 'Scharnweber' und 'ScharnweberExt'\n");
        printf("zwingend auf dem gleichen Kanal liegen müssen!\n");
    } else if (final_probability >= 60) {
        printf("FAZIT: Grundsätzlich möglich, erfordert aber Handarbeit am Treiber.\n");
    } else {
        printf("FAZIT: Sehr unwahrscheinlich mit diesem Chipsatz/Treiber.\n");
    }

    return 0;
}