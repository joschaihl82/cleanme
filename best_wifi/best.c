/*
 bestwifi.c
 Single-file tool that uses the wpa_supplicant control socket API (embedded minimal wpa_ctrl)
 to scan (via wpa_supplicant SCAN/SCAN_RESULTS), pick the strongest BSSID for a given SSID
 (e.g., "VivaLAN1") and force the connection to that BSSID by creating/finding an open network
 profile and setting its bssid + selecting it.

 Compile:
   gcc -O2 -o bestwifi bestwifi.c -lpthread

 Usage (run as root or with access to wpa_supplicant control socket):
   sudo ./bestwifi <if> <interval_s> <SSID>
 Example:
   sudo ./bestwifi wlan0 5 VivaLAN1

 Notes:
 - This file contains a small, self-contained implementation of the minimal wpa_ctrl client
   functionality (open, request, close) using UNIX domain sockets. It is not the full
   wpa_ctrl.c from wpa_supplicant but sufficient for sending commands and receiving replies.
 - wpa_supplicant must be running and exposing a control socket (e.g., /var/run/wpa_supplicant/<if>).
 - The program uses only the wpa_supplicant control interface (no iw, libnl, NetworkManager).
 - For production use, add robust error handling, event handling (CTRL-EVENT-SCAN-RESULTS),
   RSSI averaging and backoff to avoid flapping.
*/

#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <time.h>
#include <stddef.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/types.h>
#include <sys/select.h>
#include <fcntl.h>
#include <pthread.h>

#define DEFAULT_INTERVAL 5
#define HYSTERESIS_DB 3.0
#define SCAN_WAIT_MS 1500
#define CTRL_REPLY_MAX 8192

/* Minimal wpa_ctrl-like API (embedded) */

struct wpa_ctrl {
    int s;
    struct sockaddr_un local;
    struct sockaddr_un remote;
    char local_path[108];
    char remote_path[108];
};

/* create an abstract local socket name to bind to (avoids filesystem cleanup) */
static int make_local_sockname(char *buf, size_t buflen)
{
    pid_t pid = getpid();
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    /* format: "\0bestwifi-<pid>-<ns>" (abstract namespace) */
    int n = snprintf(buf, buflen, "\0bestwifi-%d-%ld", (int)pid, ts.tv_nsec % 100000);
    if (n <= 0 || (size_t)n >= buflen) return -1;
    return 0;
}

/* open control socket to wpa_supplicant control path (path is e.g. /var/run/wpa_supplicant/wlan0) */
static struct wpa_ctrl *wpa_ctrl_open(const char *ctrl_path)
{
    struct wpa_ctrl *ctrl = calloc(1, sizeof(*ctrl));
    if (!ctrl) return NULL;

    int s = socket(AF_UNIX, SOCK_DGRAM, 0);
    if (s < 0) { free(ctrl); return NULL; }

    /* bind local abstract socket */
    memset(&ctrl->local, 0, sizeof(ctrl->local));
    ctrl->local.sun_family = AF_UNIX;
    if (make_local_sockname(ctrl->local.sun_path, sizeof(ctrl->local.sun_path)) < 0) {
        close(s); free(ctrl); return NULL;
    }
    /* sun_path already contains leading '\0' for abstract namespace */
    size_t local_len = offsetof(struct sockaddr_un, sun_path) + strlen(ctrl->local.sun_path);
    if (bind(s, (struct sockaddr *)&ctrl->local, local_len) < 0) {
        /* fallback: try filesystem temp path */
        snprintf(ctrl->local.sun_path, sizeof(ctrl->local.sun_path), "/tmp/bestwifi-%d", (int)getpid());
        unlink(ctrl->local.sun_path);
        local_len = offsetof(struct sockaddr_un, sun_path) + strlen(ctrl->local.sun_path) + 1;
        if (bind(s, (struct sockaddr *)&ctrl->local, local_len) < 0) {
            close(s); free(ctrl); return NULL;
        }
    }

    /* prepare remote address */
    memset(&ctrl->remote, 0, sizeof(ctrl->remote));
    ctrl->remote.sun_family = AF_UNIX;
    strncpy(ctrl->remote.sun_path, ctrl_path, sizeof(ctrl->remote.sun_path)-1);
    size_t remote_len = offsetof(struct sockaddr_un, sun_path) + strlen(ctrl->remote.sun_path) + 1;

    /* connect */
    if (connect(s, (struct sockaddr *)&ctrl->remote, remote_len) < 0) {
        close(s); free(ctrl); return NULL;
    }

    ctrl->s = s;
    strncpy(ctrl->remote_path, ctrl_path, sizeof(ctrl->remote_path)-1);
    return ctrl;
}

static void wpa_ctrl_close(struct wpa_ctrl *ctrl)
{
    if (!ctrl) return;
    if (ctrl->s >= 0) close(ctrl->s);
    /* if we bound to a filesystem path, remove it */
    if (ctrl->local.sun_path[0] == '/') unlink(ctrl->local.sun_path);
    free(ctrl);
}

/* send command and wait for reply (simple blocking with timeout) */
static int wpa_ctrl_request(struct wpa_ctrl *ctrl, const char *cmd, char *reply, size_t *reply_len, int timeout_ms)
{
    if (!ctrl || ctrl->s < 0) return -1;
    ssize_t res = send(ctrl->s, cmd, strlen(cmd), 0);
    if (res < 0) return -1;

    /* wait for reply with select */
    fd_set rfds;
    FD_ZERO(&rfds);
    FD_SET(ctrl->s, &rfds);
    struct timeval tv;
    if (timeout_ms > 0) {
        tv.tv_sec = timeout_ms / 1000;
        tv.tv_usec = (timeout_ms % 1000) * 1000;
    } else {
        tv.tv_sec = 5; tv.tv_usec = 0;
    }
    int rv = select(ctrl->s + 1, &rfds, NULL, NULL, &tv);
    if (rv <= 0) return -2; /* timeout or error */

    ssize_t r = recv(ctrl->s, reply, *reply_len, 0);
    if (r < 0) return -1;
    if ((size_t)r < *reply_len) reply[r] = '\0';
    *reply_len = (size_t)r;
    return 0;
}

/* Helper: open control socket for interface name (tries common paths) */
static struct wpa_ctrl *open_ctrl_for_iface(const char *ifname)
{
    char path[256];
    const char *candidates[] = {
        "/var/run/wpa_supplicant/%s",
        "/run/wpa_supplicant/%s",
        NULL
    };
    for (int i = 0; candidates[i]; i++) {
        snprintf(path, sizeof(path), candidates[i], ifname);
        struct wpa_ctrl *c = wpa_ctrl_open(path);
        if (c) return c;
    }
    /* try ifname as full path */
    struct wpa_ctrl *c = wpa_ctrl_open(ifname);
    return c;
}

/* --- SCAN_RESULTS parsing helpers --- */

/* parse a single SCAN_RESULTS line:
   format: bssid\tfreq\tsignal\tflags\tssid
   returns 0 on success */
static int parse_scan_line(const char *line, char *bssid, double *signal_dbm, char *ssid, size_t ssid_len)
{
    if (!line || !bssid || !signal_dbm || !ssid) return -1;
    char buf[1024];
    strncpy(buf, line, sizeof(buf)-1);
    buf[sizeof(buf)-1] = '\0';

    char *save = NULL;
    char *tok = strtok_r(buf, "\t", &save);
    if (!tok) return -1;
    strncpy(bssid, tok, 64); bssid[63] = '\0';

    tok = strtok_r(NULL, "\t", &save); /* freq */
    if (!tok) return -1;

    tok = strtok_r(NULL, "\t", &save); /* signal */
    if (!tok) return -1;
    double sig = atof(tok);
    *signal_dbm = sig;

    tok = strtok_r(NULL, "\t", &save); /* flags */
    /* ssid */
    tok = strtok_r(NULL, "\t", &save);
    if (!tok) ssid[0] = '\0';
    else {
        size_t l = strlen(tok);
        while (l && (tok[l-1] == '\n' || tok[l-1] == '\r')) tok[--l] = '\0';
        strncpy(ssid, tok, ssid_len-1);
        ssid[ssid_len-1] = '\0';
    }
    return 0;
}

/* find network id for SSID via LIST_NETWORKS; returns id or -1 */
static int find_network_id(struct wpa_ctrl *ctrl, const char *ssid)
{
    char reply[4096];
    size_t len = sizeof(reply);
    if (wpa_ctrl_request(ctrl, "LIST_NETWORKS", reply, &len, 5000) < 0) return -1;
    /* reply: header line then lines like: id\tssid\tbssid\tflags */
    char *p = reply;
    char *line = NULL;
    /* strtok modifies buffer; use strtok_r */
    char *saveptr = NULL;
    line = strtok_r(p, "\n", &saveptr); /* header */
    if (!line) return -1;
    while ((line = strtok_r(NULL, "\n", &saveptr)) != NULL) {
        int id = -1;
        char net_ssid[256] = {0};
        if (sscanf(line, "%d\t%255[^\t]\t", &id, net_ssid) >= 1) {
            if (strcmp(net_ssid, ssid) == 0) return id;
        }
    }
    return -1;
}

/* add network and configure as open network; returns network id or -1 */
static int add_open_network(struct wpa_ctrl *ctrl, const char *ssid)
{
    char reply[256];
    size_t len = sizeof(reply);
    if (wpa_ctrl_request(ctrl, "ADD_NETWORK", reply, &len, 5000) < 0) return -1;
    int id = atoi(reply);
    if (id < 0) return -1;

    char cmd[512];
    /* set SSID: wpa_cli expects ssid "\"SSID\"" (quotes inside) */
    snprintf(cmd, sizeof(cmd), "SET_NETWORK %d ssid \"\\\"%s\\\"\"", id, ssid);
    len = sizeof(reply);
    if (wpa_ctrl_request(ctrl, cmd, reply, &len, 5000) < 0) return -1;

    /* set key_mgmt NONE for open network */
    snprintf(cmd, sizeof(cmd), "SET_NETWORK %d key_mgmt NONE", id);
    len = sizeof(reply);
    if (wpa_ctrl_request(ctrl, cmd, reply, &len, 5000) < 0) return -1;

    /* enable network */
    snprintf(cmd, sizeof(cmd), "ENABLE_NETWORK %d", id);
    len = sizeof(reply);
    if (wpa_ctrl_request(ctrl, cmd, reply, &len, 5000) < 0) return -1;

    /* save config (optional) */
    len = sizeof(reply);
    wpa_ctrl_request(ctrl, "SAVE_CONFIG", reply, &len, 2000);

    return id;
}

/* set bssid for network id and select it */
static int set_bssid_and_select(struct wpa_ctrl *ctrl, int netid, const char *bssid)
{
    char cmd[256];
    char reply[256];
    size_t len = sizeof(reply);

    snprintf(cmd, sizeof(cmd), "SET_NETWORK %d bssid %s", netid, bssid);
    if (wpa_ctrl_request(ctrl, cmd, reply, &len, 5000) < 0) return -1;

    snprintf(cmd, sizeof(cmd), "SELECT_NETWORK %d", netid);
    len = sizeof(reply);
    if (wpa_ctrl_request(ctrl, cmd, reply, &len, 5000) < 0) return -1;

    return 0;
}

/* --- main loop: SCAN -> SCAN_RESULTS -> pick best BSSID for SSID -> set/select network --- */

int main(int argc, char **argv)
{
    if (argc < 4) {
        fprintf(stderr, "Usage: %s <if> <interval_s> <SSID>\n", argv[0]);
        return 1;
    }
    const char *ifname = argv[1];
    int interval = atoi(argv[2]);
    if (interval <= 0) interval = DEFAULT_INTERVAL;
    const char *target_ssid = argv[3];

    struct wpa_ctrl *ctrl = open_ctrl_for_iface(ifname);
    if (!ctrl) {
        fprintf(stderr, "Failed to open wpa_supplicant control interface for '%s'\n", ifname);
        return 1;
    }
    printf("Connected to wpa_supplicant control for %s\n", ifname);

    char last_bssid[64] = {0};
    double last_sig = -1000.0;

    while (1) {
        /* trigger scan */
        char reply[CTRL_REPLY_MAX];
        size_t len = sizeof(reply);
        if (wpa_ctrl_request(ctrl, "SCAN", reply, &len, 2000) < 0) {
            fprintf(stderr, "Failed to request SCAN\n");
            sleep(interval);
            continue;
        }

        /* wait a short time for results to be available */
        usleep(SCAN_WAIT_MS * 1000);

        /* get scan results */
        len = sizeof(reply);
        if (wpa_ctrl_request(ctrl, "SCAN_RESULTS", reply, &len, 5000) < 0) {
            fprintf(stderr, "Failed to get SCAN_RESULTS\n");
            sleep(interval);
            continue;
        }

        /* parse results: first line is header */
        char *buf = reply;
        char *line = NULL;
        char *saveptr = NULL;
        line = strtok_r(buf, "\n", &saveptr); /* header */
        if (!line) {
            fprintf(stderr, "No scan results\n");
            sleep(interval);
            continue;
        }

        char best_bssid[64] = {0};
        double best_sig = -1000.0;
        int found = 0;

        while ((line = strtok_r(NULL, "\n", &saveptr)) != NULL) {
            char bssid[64] = {0};
            double sig = -1000.0;
            char ssid[256] = {0};
            if (parse_scan_line(line, bssid, &sig, ssid, sizeof(ssid)) == 0) {
                if (ssid[0] && strcmp(ssid, target_ssid) == 0) {
                    if (!found || sig > best_sig) {
                        strncpy(best_bssid, bssid, sizeof(best_bssid)-1);
                        best_sig = sig;
                        found = 1;
                    }
                }
            }
        }

        if (!found) {
            printf("[%ld] No AP with SSID '%s' found in scan\n", time(NULL), target_ssid);
            sleep(interval);
            continue;
        }

        printf("[%ld] Best BSSID for '%s' is %s (%.1f dBm)\n", time(NULL), target_ssid, best_bssid, best_sig);

        /* decide whether to switch (hysteresis) */
        int do_switch = 0;
        if (last_bssid[0] == 0) {
            do_switch = 1;
        } else if (strcmp(best_bssid, last_bssid) != 0) {
            if (best_sig - last_sig > HYSTERESIS_DB) do_switch = 1;
            else printf("New AP not sufficiently better (delta %.1f dB), skipping\n", best_sig - last_sig);
        } else {
            /* same BSSID, nothing to do */
            do_switch = 0;
        }

        if (do_switch) {
            int netid = find_network_id(ctrl, target_ssid);
            if (netid < 0) {
                printf("No existing network for SSID '%s', creating one\n", target_ssid);
                netid = add_open_network(ctrl, target_ssid);
                if (netid < 0) {
                    fprintf(stderr, "Failed to create network for SSID '%s'\n", target_ssid);
                    sleep(interval);
                    continue;
                }
                printf("Created network id %d for SSID '%s'\n", netid, target_ssid);
            } else {
                printf("Found existing network id %d for SSID '%s'\n", netid, target_ssid);
            }

            if (set_bssid_and_select(ctrl, netid, best_bssid) == 0) {
                printf("Switched to BSSID %s (netid %d)\n", best_bssid, netid);
                strncpy(last_bssid, best_bssid, sizeof(last_bssid)-1);
                last_sig = best_sig;
            } else {
                fprintf(stderr, "Failed to set/select network for BSSID %s\n", best_bssid);
            }
        }

        sleep(interval);
    }

    wpa_ctrl_close(ctrl);
    return 0;
}

