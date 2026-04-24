/*
 * scharn_diag_autoif.c
 *
 * Erweiterte Diagnose mit automatischer Interface-Erkennung und verbose Ausgabe.
 *
 * Kompilieren:
 *   gcc -O2 -Wall -o scharn_diag_autoif scharn_diag_autoif.c
 *
 * Nutzung:
 *   sudo ./scharn_diag_autoif [-i wlan0] [--dry-run] [-h]
 *
 * Hinweis: Einige Prüfungen benötigen root-Rechte (iw dev add/delete, dmesg).
 */

#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <linux/wireless.h>
#include <errno.h>
#include <sys/stat.h>
#include <getopt.h>
#include <dirent.h>
//#include <net/if.h> /* für IFNAMSIZ */

#define IFNAMESZ 64
#define DETAILSZ 1024

typedef struct {
    int score;
    char details[DETAILSZ];
} DiagResult;

typedef struct {
    DiagResult driver;
    DiagResult firmware;
    DiagResult module_params;
    DiagResult ioctl;
    DiagResult nl80211;
    DiagResult regulatory;
    DiagResult vif;
    DiagResult hostapd;
    DiagResult dmesg;
    int total;
} FullReport;

int dry_run = 0;

/* Utility: sichere Append-Funktion */
static void append_detail(char *dst, const char *src, size_t maxlen) {
    if (!dst || !src) return;
    size_t cur = strnlen(dst, maxlen);
    if (cur >= maxlen - 1) return;
    strncat(dst, src, maxlen - cur - 1);
}

/* Utility: run command and capture output (first n bytes) */
static int run_cmd_capture(const char *cmd, char *out, size_t outlen) {
    if (!cmd || !out) return -1;
    FILE *fp = popen(cmd, "r");
    if (!fp) return -1;
    size_t read = fread(out, 1, outlen - 1, fp);
    out[read] = '\0';
    pclose(fp);
    return 0;
}

/* Automatische Interface-Erkennung:
   1) Suche in /sys/class/net/<if>/wireless
   2) Fallback: parse /proc/net/wireless
   Gibt erstes gefundenes Interface zurück oder NULL */
char *auto_detect_interface(char *buf, size_t buflen) {
    DIR *d;
    struct dirent *entry;
    const char *netdir = "/sys/class/net";
    d = opendir(netdir);
    if (d) {
        while ((entry = readdir(d)) != NULL) {
            if (entry->d_name[0] == '.') continue;
            char path[512];
            snprintf(path, sizeof(path), "%s/%s/wireless", netdir, entry->d_name);
            if (access(path, F_OK) == 0) {
                strncpy(buf, entry->d_name, buflen - 1);
                buf[buflen - 1] = '\0';
                closedir(d);
                return buf;
            }
        }
        closedir(d);
    }

    /* Fallback: /proc/net/wireless */
    FILE *fp = fopen("/proc/net/wireless", "r");
    if (fp) {
        char line[256];
        /* Skip header lines */
        fgets(line, sizeof(line), fp);
        fgets(line, sizeof(line), fp);
        while (fgets(line, sizeof(line), fp)) {
            /* Format: iface: ... */
            char *p = strtok(line, ":");
            if (p) {
                while (*p == ' ') p++;
                if (strlen(p) > 0) {
                    strncpy(buf, p, buflen - 1);
                    buf[buflen - 1] = '\0';
                    fclose(fp);
                    return buf;
                }
            }
        }
        fclose(fp);
    }

    return NULL;
}

/* 1. Treiber geladen */
DiagResult check_driver_loaded() {
    DiagResult r = {0, "Treiber nicht geladen."};
    if (access("/sys/module/iwlwifi", F_OK) == 0) {
        r.score = 20;
        strcpy(r.details, "iwlwifi Kernelmodul geladen.");
    } else {
        strcpy(r.details, "iwlwifi Kernelmodul nicht geladen.");
    }
    return r;
}

/* 2. Modulparameter prüfen */
DiagResult check_module_params() {
    DiagResult r = {0, "Keine Modulparameter gefunden."};
    const char *base = "/sys/module/iwlwifi/parameters/";
    struct stat st;
    if (stat("/sys/module/iwlwifi", &st) == 0) {
        r.score = 10;
        strcpy(r.details, "iwlwifi geladen; Modulparameter prüfen...");
        char buf[256];
        const char *params[] = {"power_save", "11n_disable", "swcrypto", NULL};
        for (int i = 0; params[i]; ++i) {
            char path[512];
            snprintf(path, sizeof(path), "%s%s", base, params[i]);
            if (access(path, R_OK) == 0) {
                FILE *f = fopen(path, "r");
                if (f) {
                    if (fgets(buf, sizeof(buf), f)) {
                        char tmp[512];
                        /* entferne newline */
                        buf[strcspn(buf, "\r\n")] = 0;
                        snprintf(tmp, sizeof(tmp), "\nParam %s = %s", params[i], buf);
                        append_detail(r.details, tmp, DETAILSZ);
                    }
                    fclose(f);
                }
            }
        }
    } else {
        strcpy(r.details, "iwlwifi Modul nicht vorhanden.");
    }
    return r;
}

/* 3. Firmware prüfen */
DiagResult check_firmware_files() {
    DiagResult r = {0, "Firmware nicht gefunden."};
    const char *fw_dir = "/lib/firmware/";
    char cmd[256], out[512];
    snprintf(cmd, sizeof(cmd), "ls %siwlwifi* 2>/dev/null | head -n 5", fw_dir);
    if (run_cmd_capture(cmd, out, sizeof(out)) == 0 && strlen(out) > 0) {
        r.score = 15;
        /* trim trailing newline */
        out[strcspn(out, "\r\n")] = 0;
        snprintf(r.details, DETAILSZ, "Gefundene Firmware-Dateien: %s", out);
    } else {
        strcpy(r.details, "Keine iwlwifi Firmware-Dateien unter /lib/firmware gefunden.");
    }
    return r;
}

/* 4. WEXT ioctl Support */
DiagResult check_ioctl_support(const char *ifname) {
    DiagResult res = {0, "Interface reagiert nicht auf WEXT-Anfragen."};
    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) {
        strcpy(res.details, "Socket-Fehler beim Erstellen.");
        return res;
    }
    struct iwreq wrq;
    memset(&wrq, 0, sizeof(wrq));
    strncpy(wrq.ifr_name, ifname, IFNAMSIZ-1);
    if (ioctl(sock, SIOCGIWNAME, &wrq) >= 0) {
        res.score = 10;
        strcpy(res.details, "Standard Wireless Extensions (ioctl) werden unterstützt.");
    } else {
        snprintf(res.details, DETAILSZ, "ioctl SIOCGIWNAME fehlgeschlagen: %s", strerror(errno));
    }
    close(sock);
    return res;
}

/* 5. NL80211 / iw list Parsing */
DiagResult check_nl80211() {
    DiagResult r = {0, "NL80211-Informationen nicht verfügbar."};
    FILE *fp = popen("iw list 2>/dev/null", "r");
    if (!fp) {
        strcpy(r.details, "iw nicht installiert oder kein Zugriff.");
        return r;
    }
    char line[1024];
    int found_combos = 0;
    int supports_ap = 0;
    int supports_sta = 0;
    int max_ifaces = 0;
    int has_ht = 0, has_vht = 0;
    while (fgets(line, sizeof(line), fp)) {
        if (strstr(line, "valid interface combinations:")) found_combos = 1;
        if (found_combos && strstr(line, "total <=")) {
            char *p = strstr(line, "total <=");
            if (p) {
                int val = atoi(p + strlen("total <="));
                if (val > max_ifaces) max_ifaces = val;
            }
        }
        if (strstr(line, "AP")) supports_ap = 1;
        if (strstr(line, "managed")) supports_sta = 1;
        if (strstr(line, "HT")) has_ht = 1;
        if (strstr(line, "VHT")) has_vht = 1;
    }
    pclose(fp);
    if (supports_ap && supports_sta && max_ifaces >= 2) {
        r.score = 30;
        snprintf(r.details, DETAILSZ, "NL80211: AP+STA unterstützt; max_ifaces=%d; HT=%d VHT=%d", max_ifaces, has_ht, has_vht);
    } else if (supports_ap && supports_sta) {
        r.score = 20;
        snprintf(r.details, DETAILSZ, "NL80211: AP+STA unterstützt; max_ifaces=%d", max_ifaces);
    } else if (supports_ap) {
        r.score = 10;
        strcpy(r.details, "NL80211: AP-Modus unterstützt, STA möglicherweise eingeschränkt.");
    } else {
        strcpy(r.details, "NL80211: AP/STA Kombination nicht gefunden.");
    }
    return r;
}

/* 6. Regulatory Check */
DiagResult check_regulatory() {
    DiagResult r = {5, "Regulatory Domain unklar; Standardannahme World (00)."};
    FILE *fp = popen("iw reg get 2>/dev/null", "r");
    if (!fp) {
        strcpy(r.details, "iw reg get nicht verfügbar.");
        return r;
    }
    char line[256];
    int found_country = 0;
    int dfs_restricted = 0;
    while (fgets(line, sizeof(line), fp)) {
        if (strstr(line, "country ")) {
            found_country = 1;
            append_detail(r.details, line, DETAILSZ);
        }
        if (strcasestr(line, "DFS") || strcasestr(line, "no-IR")) dfs_restricted = 1;
    }
    pclose(fp);
    if (found_country) {
        r.score += 10;
        if (dfs_restricted) {
            append_detail(r.details, " DFS/IR Einschränkungen erkannt.", DETAILSZ);
            r.score -= 2;
        } else {
            append_detail(r.details, " Keine DFS-Einschränkungen erkannt.", DETAILSZ);
            r.score += 2;
        }
    }
    return r;
}

/* 7. Virtuelles Interface anlegen (AP) */
DiagResult check_vif_creation(const char *ifname) {
    DiagResult r = {0, "Virtuelles Interface Test nicht durchgeführt."};
    if (dry_run) {
        r.score = 5;
        strcpy(r.details, "Dry-run: VIF-Erstellung übersprungen (Trockenlauf).");
        return r;
    }
    char cmd[512];
    snprintf(cmd, sizeof(cmd), "iw dev %s interface add scharn_test type __ap 2>/dev/null", ifname);
    int rc = system(cmd);
    if (rc == 0) {
        r.score = 15;
        strcpy(r.details, "Virtuelles AP-Interface erfolgreich erstellt.");
        system("iw dev scharn_test del 2>/dev/null");
    } else {
        snprintf(r.details, DETAILSZ, "VIF-Erstellung fehlgeschlagen (rc=%d).", rc);
    }
    return r;
}

/* 8. hostapd / systemd checks */
DiagResult check_hostapd_service() {
    DiagResult r = {0, "hostapd nicht gefunden oder nicht konfiguriert."};
    char out[512];
    if (run_cmd_capture("which hostapd 2>/dev/null", out, sizeof(out)) == 0 && strlen(out) > 0) {
        r.score = 10;
        strcpy(r.details, "hostapd vorhanden.");
        char svc[256];
        if (run_cmd_capture("systemctl status hostapd 2>/dev/null | head -n 5", svc, sizeof(svc)) == 0 && strlen(svc) > 0) {
            append_detail(r.details, " systemd service vorhanden.", DETAILSZ);
            r.score += 5;
        } else {
            append_detail(r.details, " systemd service nicht aktiv.", DETAILSZ);
        }
    } else {
        strcpy(r.details, "hostapd nicht installiert.");
    }
    return r;
}

/* 9. dmesg auf iwlwifi Fehler prüfen */
DiagResult check_dmesg() {
    DiagResult r = {0, "Keine relevanten dmesg-Einträge gefunden."};
    char out[2048];
    if (run_cmd_capture("dmesg | grep -i iwlwifi | tail -n 20 2>/dev/null", out, sizeof(out)) == 0 && strlen(out) > 0) {
        r.score = -5;
        snprintf(r.details, DETAILSZ, "dmesg iwlwifi Einträge:\n%s", out);
    } else {
        r.score = 5;
        strcpy(r.details, "Keine kritischen iwlwifi dmesg Einträge in den letzten 20 Zeilen.");
    }
    return r;
}

/* Summiere Report */
void compute_total(FullReport *rep) {
    if (!rep) return;
    rep->total = rep->driver.score + rep->firmware.score + rep->module_params.score +
                 rep->ioctl.score + rep->nl80211.score + rep->regulatory.score +
                 rep->vif.score + rep->hostapd.score + rep->dmesg.score;
    if (rep->total < 0) rep->total = 0;
    if (rep->total > 100) rep->total = 100;
}

/* Ausgabe: immer verbose, keine JSON */
void print_report(const char *ifname, FullReport *rep) {
    compute_total(rep);

    printf("====================================================\n");
    printf("   WiFi-Repeater Diagnose: ScharnweberExt (verbose)\n");
    printf("====================================================\n\n");

    printf("Erkanntes Interface: %s\n\n", ifname);

    printf("[1] Treiber-Check:     %s (%d)\n", rep->driver.details, rep->driver.score);
    printf("[2] Firmware-Check:    %s (%d)\n", rep->firmware.details, rep->firmware.score);
    printf("[3] Modul-Parameter:   %s (%d)\n", rep->module_params.details, rep->module_params.score);
    printf("[4] IOCTL-Check:       %s (%d)\n", rep->ioctl.details, rep->ioctl.score);
    printf("[5] NL80211-Check:     %s (%d)\n", rep->nl80211.details, rep->nl80211.score);
    printf("[6] Regulatory-Check:  %s (%d)\n", rep->regulatory.details, rep->regulatory.score);
    printf("[7] VIF-Test:          %s (%d)\n", rep->vif.details, rep->vif.score);
    printf("[8] hostapd-Check:     %s (%d)\n", rep->hostapd.details, rep->hostapd.score);
    printf("[9] Kernel-Log:        %s (%d)\n", rep->dmesg.details, rep->dmesg.score);

    printf("\n----------------------------------------------------\n");
    printf("ERMITTELTE WAHRSCHEINLICHKEIT: %d%%\n", rep->total);
    printf("----------------------------------------------------\n\n");

    if (rep->total >= 85) {
        printf("FAZIT: Sehr gute Voraussetzungen. Intel-Chipsatz sollte Repeater/AP-Betrieb gut unterstützen.\n");
    } else if (rep->total >= 60) {
        printf("FAZIT: Möglich, aber es können Einschränkungen auftreten (DFS, max interfaces, Treiber-Parameter).\n");
    } else if (rep->total >= 30) {
        printf("FAZIT: Eingeschränkt möglich; Treiber/Firmware oder Konfiguration benötigen Anpassung.\n");
    } else {
        printf("FAZIT: Unwahrscheinlich; Hardware/Treiber/Regulatory verhindern wahrscheinlich stabilen AP+STA Betrieb.\n");
    }
}

/* CLI Hilfe */
void print_help(const char *prog) {
    printf("Usage: sudo %s [-i <interface>] [--dry-run] [-h]\n", prog);
    printf("Options:\n");
    printf("  -i, --interface <if>   Interface name (z.B. wlan0). Wenn nicht angegeben, wird automatisch erkannt.\n");
    printf("      --dry-run          Keine Änderungen am System vornehmen (kein iw dev add)\n");
    printf("  -h, --help             Diese Hilfe\n");
}

/* main */
int main(int argc, char *argv[]) {
    char ifname[IFNAMESZ] = {0};
    static struct option long_options[] = {
        {"interface", required_argument, 0, 'i'},
        {"dry-run", no_argument, 0, 1},
        {"help", no_argument, 0, 'h'},
        {0,0,0,0}
    };

    int opt;
    int longindex = 0;
    while ((opt = getopt_long(argc, argv, "i:h", long_options, &longindex)) != -1) {
        switch (opt) {
            case 'i': strncpy(ifname, optarg, IFNAMESZ-1); break;
            case 'h': print_help(argv[0]); return 0;
            case 1: dry_run = 1; break;
            default: print_help(argv[0]); return 1;
        }
    }

    char autoif[IFNAMESZ] = {0};
    if (ifname[0] == '\0') {
        if (auto_detect_interface(autoif, sizeof(autoif))) {
            strncpy(ifname, autoif, IFNAMESZ-1);
            ifname[IFNAMESZ-1] = '\0';
            printf("Auto-detected wireless interface: %s\n", ifname);
        } else {
            fprintf(stderr, "Kein Wireless-Interface automatisch gefunden. Bitte -i <interface> angeben.\n");
            return 2;
        }
    } else {
        printf("Verwendetes Interface: %s\n", ifname);
    }

    if (geteuid() != 0 && !dry_run) {
        fprintf(stderr, "Warnung: Einige Prüfungen benötigen root. Führe trotzdem aus (einige Tests werden fehlschlagen).\n");
    }

    FullReport rep;
    memset(&rep, 0, sizeof(rep));

    rep.driver = check_driver_loaded();
    rep.module_params = check_module_params();
    rep.firmware = check_firmware_files();
    rep.ioctl = check_ioctl_support(ifname);
    rep.nl80211 = check_nl80211();
    rep.regulatory = check_regulatory();
    rep.vif = check_vif_creation(ifname);
    rep.hostapd = check_hostapd_service();
    rep.dmesg = check_dmesg();

    print_report(ifname, &rep);

    compute_total(&rep);
    if (rep.total >= 60) return 0;
    if (rep.total >= 30) return 3;
    return 4;
}

