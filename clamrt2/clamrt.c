// main.c
// Fully automatic foreground scanner using libclamav and /proc with ALSA alerts
// - No CLI args, no sockets, no interactive input
// - Runs automatically: startup quickscan, then periodic background scans with progress/ETA
// - Quarantines to /virus, logs to /tmp/clamrt/clamrt.log
// Build:
//   gcc -std=c11 -O2 -pthread main.c -o clamrt -lclamav -lasound
// Run:
//   sudo ./clamrt
//
// Notes:
// - Must run as root for memory scanning (/proc/<pid>/mem).
// - Prototype: harden IPC, quarantine, and privilege separation before production.

#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <dirent.h>
#include <pthread.h>
#include <time.h>
#include <stdint.h>
#include <stdbool.h>
#include <math.h>

#include <alsa/asoundlib.h>
#include <clamav.h>

#define DEFAULT_QUARANTINE_DIR "/virus"
#define LOG_DIR "/tmp/clamrt"
#define LOG_FILE LOG_DIR "/clamrt.log"

/* Configuration-less defaults (no CLI args, no interaction) */
static const char *g_quarantine_dir = DEFAULT_QUARANTINE_DIR;
static int g_scan_interval_seconds = 300;               /* periodic scan every 5 minutes */
static size_t g_max_memory_snapshot = 4 * 1024 * 1024;  /* 4 MiB snapshot per region */
static size_t g_max_file_scan_size = 200 * 1024 * 1024;/* 200 MiB threshold */

static volatile sig_atomic_t g_running = 1;
static volatile sig_atomic_t g_paused = 0;
static volatile sig_atomic_t g_scan_requested = 0;

static struct cl_engine *g_engine = NULL;

/* Thread synchronization */
static pthread_mutex_t alsa_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t console_mutex = PTHREAD_MUTEX_INITIALIZER;

/* Forward declarations */
static void run_quickscan(void);
static void *quickscan_thread_fn(void *arg);
static void *main_loop(void *arg);
static void run_freshclam_background(void);

/* -------------------- Logging -------------------- */
static void log_append(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    char buf[4096];
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);

    time_t t = time(NULL);
    struct tm tm;
    localtime_r(&t, &tm);
    char ts[64];
    strftime(ts, sizeof(ts), "%Y-%m-%dT%H:%M:%S%z", &tm);

    mkdir(LOG_DIR, 0755);
    FILE *f = fopen(LOG_FILE, "a");
    if (f) {
        fprintf(f, "[%s] %s\n", ts, buf);
        fclose(f);
    }
    /* Also print to stdout/stderr so operator can see progress in foreground */
    fprintf(stderr, "[%s] %s\n", ts, buf);
}

/* -------------------- Signals & privileges -------------------- */
static void handle_sigint(int sig) {
    (void)sig;
    g_running = 0;
}
static void ensure_root_or_exit(void) {
    if (geteuid() != 0) {
        fprintf(stderr, "This program must be run as root\n");
        exit(1);
    }
}

/* -------------------- Console progress bar -------------------- */
static void print_progress_line(const char *phase, int percent, int estimated_seconds, int remaining_seconds) {
    pthread_mutex_lock(&console_mutex);
    int width = 40;
    int filled = (percent * width) / 100;
    if (filled < 0) filled = 0; if (filled > width) filled = width;
    char bar[256];
    int pos = 0;
    pos += snprintf(bar + pos, sizeof(bar) - pos, "%s [", phase);
    for (int i = 0; i < filled; ++i) pos += snprintf(bar + pos, sizeof(bar) - pos, "#");
    for (int i = filled; i < width; ++i) pos += snprintf(bar + pos, sizeof(bar) - pos, "-");
    pos += snprintf(bar + pos, sizeof(bar) - pos, "] %3d%% ETA:%4ds REM:%4ds", percent, estimated_seconds, remaining_seconds);
    fprintf(stdout, "\r%s", bar);
    fflush(stdout);
    pthread_mutex_unlock(&console_mutex);
}
static void clear_progress_line(void) {
    pthread_mutex_lock(&console_mutex);
    fprintf(stdout, "\r%120s\r", " ");
    fflush(stdout);
    pthread_mutex_unlock(&console_mutex);
}

/* -------------------- ALSA tone helper -------------------- */
static int alsa_play_tone_blocking(double freq_hz, double seconds, double amplitude) {
    snd_pcm_t *pcm = NULL;
    snd_pcm_hw_params_t *params = NULL;
    unsigned int sample_rate = 44100;
    int rc = snd_pcm_open(&pcm, "default", SND_PCM_STREAM_PLAYBACK, 0);
    if (rc < 0) {
        log_append("ALSA open failed: %s", snd_strerror(rc));
        return -1;
    }
    snd_pcm_hw_params_malloc(&params);
    snd_pcm_hw_params_any(pcm, params);
    snd_pcm_hw_params_set_access(pcm, params, SND_PCM_ACCESS_RW_INTERLEAVED);
    snd_pcm_hw_params_set_format(pcm, params, SND_PCM_FORMAT_S16_LE);
    snd_pcm_hw_params_set_channels(pcm, params, 1);
    snd_pcm_hw_params_set_rate_near(pcm, params, &sample_rate, 0);
    snd_pcm_uframes_t frames = 1024;
    snd_pcm_hw_params_set_period_size_near(pcm, params, &frames, 0);
    rc = snd_pcm_hw_params(pcm, params);
    if (rc < 0) {
        log_append("ALSA hw_params failed: %s", snd_strerror(rc));
        snd_pcm_hw_params_free(params);
        snd_pcm_close(pcm);
        return -1;
    }
    snd_pcm_hw_params_free(params);

    int total_frames = (int)(seconds * sample_rate);
    if (total_frames <= 0) {
        snd_pcm_close(pcm);
        return -1;
    }
    int16_t *buffer = malloc(sizeof(int16_t) * total_frames);
    if (!buffer) { snd_pcm_close(pcm); return -1; }
    for (int i = 0; i < total_frames; ++i) {
        double t = (double)i / (double)sample_rate;
        double v = amplitude * sin(2.0 * M_PI * freq_hz * t);
        if (v > 1.0) v = 1.0; if (v < -1.0) v = -1.0;
        buffer[i] = (int16_t)(v * 32767.0);
    }

    int written = 0;
    while (written < total_frames) {
        int to_write = total_frames - written;
        int frames_written = snd_pcm_writei(pcm, buffer + written, to_write);
        if (frames_written == -EPIPE) {
            snd_pcm_prepare(pcm);
            continue;
        } else if (frames_written < 0) {
            log_append("ALSA writei error: %s", snd_strerror(frames_written));
            break;
        }
        written += frames_written;
    }

    snd_pcm_drain(pcm);
    snd_pcm_close(pcm);
    free(buffer);
    return 0;
}
static void *alsa_thread_play_tone(void *arg) {
    double *params = (double *)arg;
    double freq = params[0];
    double seconds = params[1];
    double amp = params[2];
    free(params);
    pthread_mutex_lock(&alsa_mutex);
    alsa_play_tone_blocking(freq, seconds, amp);
    pthread_mutex_unlock(&alsa_mutex);
    return NULL;
}
static void alsa_play_tone_async(double freq_hz, double seconds, double amplitude) {
    double *params = malloc(sizeof(double)*3);
    if (!params) return;
    params[0] = freq_hz; params[1] = seconds; params[2] = amplitude;
    pthread_t tid;
    if (pthread_create(&tid, NULL, alsa_thread_play_tone, params) == 0) pthread_detach(tid);
    else free(params);
}
static void alsa_alert_startup(void) { alsa_play_tone_async(880.0, 0.18, 0.35); }
static void alsa_alert_success(void) { alsa_play_tone_async(1320.0, 0.12, 0.25); }
static void *virus_alert_thread_fn(void *arg) {
    (void)arg;
    pthread_mutex_lock(&alsa_mutex);
    alsa_play_tone_blocking(1200.0, 0.10, 0.45);
    usleep(90000);
    alsa_play_tone_blocking(900.0, 0.10, 0.45);
    usleep(90000);
    alsa_play_tone_blocking(600.0, 0.30, 0.55);
    pthread_mutex_unlock(&alsa_mutex);
    return NULL;
}
static void alsa_alert_virus(void) {
    pthread_t tid;
    if (pthread_create(&tid, NULL, virus_alert_thread_fn, NULL) == 0) pthread_detach(tid);
}

/* -------------------- ClamAV engine -------------------- */
static bool clam_init_engine(char *errbuf, size_t errlen) {
    int ret = cl_init(CL_INIT_DEFAULT);
    if (ret != CL_SUCCESS) {
        snprintf(errbuf, errlen, "cl_init failed: %s", cl_strerror(ret));
        return false;
    }
    g_engine = cl_engine_new();
    if (!g_engine) {
        snprintf(errbuf, errlen, "cl_engine_new returned NULL");
        return false;
    }
    unsigned int sigs = 0;
    ret = cl_load(NULL, g_engine, &sigs, CL_DB_STDOPT);
    if (ret != CL_SUCCESS) {
        snprintf(errbuf, errlen, "cl_load failed: %s", cl_strerror(ret));
        cl_engine_free(g_engine);
        g_engine = NULL;
        return false;
    }
    ret = cl_engine_compile(g_engine);
    if (ret != CL_SUCCESS) {
        snprintf(errbuf, errlen, "cl_engine_compile failed: %s", cl_strerror(ret));
        cl_engine_free(g_engine);
        g_engine = NULL;
        return false;
    }
    log_append("ClamAV engine initialized (%u signatures)", sigs);
    return true;
}
static void clam_cleanup_engine(void) {
    if (g_engine) {
        cl_engine_free(g_engine);
        g_engine = NULL;
    }
}

/* -------------------- Scan helpers & quarantine -------------------- */
static bool scan_file_path(const char *path, char *virusname, size_t vnlen) {
    if (!g_engine) return false;
    const char *v = NULL;
    int ret = cl_scanfile(path, &v, NULL, g_engine, 0);
    if (ret == CL_VIRUS && v) {
        strncpy(virusname, v, vnlen-1);
        virusname[vnlen-1] = '\0';
        return true;
    }
    return false;
}
static bool scan_buffer(const unsigned char *buf, unsigned long len, char *virusname, size_t vnlen) {
    if (!g_engine) return false;
#ifdef HAVE_CL_SCANBUFFER
    const char *v = NULL;
    int ret = cl_scanbuffer(buf, len, &v, NULL, g_engine, CL_SCAN_STDOPT);
    if (ret == CL_VIRUS && v) {
        strncpy(virusname, v, vnlen-1);
        virusname[vnlen-1] = '\0';
        return true;
    }
    return false;
#else
    char tmpname[] = "/tmp/clamrt-XXXXXX";
    int fd = mkstemp(tmpname);
    if (fd < 0) return false;
    ssize_t w = write(fd, buf, len);
    (void)w;
    close(fd);
    bool res = scan_file_path(tmpname, virusname, vnlen);
    unlink(tmpname);
    return res;
#endif
}
static bool quarantine_file(const char *path, char *newpath, size_t nlen) {
    struct stat st;
    if (stat(path, &st) != 0) return false;
    char base[512];
    const char *p = strrchr(path, '/');
    if (p) strncpy(base, p+1, sizeof(base)-1);
    else strncpy(base, path, sizeof(base)-1);
    base[sizeof(base)-1] = '\0';
    char ts[64];
    time_t t = time(NULL);
    struct tm tm; localtime_r(&t, &tm);
    strftime(ts, sizeof(ts), "%Y%m%d-%H%M%S", &tm);
    snprintf(newpath, nlen, "%s/%s.%s", g_quarantine_dir, base, ts);
    mkdir(g_quarantine_dir, 0755);
    if (rename(path, newpath) == 0) return true;
    int in = open(path, O_RDONLY);
    if (in < 0) return false;
    int out = open(newpath, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (out < 0) { close(in); return false; }
    char buf[8192];
    ssize_t r;
    while ((r = read(in, buf, sizeof(buf))) > 0) write(out, buf, r);
    close(in); close(out);
    unlink(path);
    return true;
}

/* -------------------- Process inspector -------------------- */
typedef struct {
    uintptr_t start;
    uintptr_t end;
    char perms[8];
    char pathname[1024];
} mem_region_t;

static int list_pids(pid_t **out) {
    DIR *d = opendir("/proc");
    if (!d) return 0;
    struct dirent *ent;
    int count = 0;
    int cap = 256;
    pid_t *arr = malloc(sizeof(pid_t) * cap);
    while ((ent = readdir(d)) != NULL) {
        if (ent->d_type != DT_DIR) continue;
        char *s = ent->d_name;
        bool alld = true;
        for (int i = 0; s[i]; ++i) if (!isdigit((unsigned char)s[i])) { alld = false; break; }
        if (!alld) continue;
        pid_t pid = (pid_t)atoi(s);
        if (pid <= 0) continue;
        if (count >= cap) { cap *= 2; arr = realloc(arr, sizeof(pid_t) * cap); }
        arr[count++] = pid;
    }
    closedir(d);
    *out = arr;
    return count;
}

static int parse_maps(pid_t pid, mem_region_t **out) {
    char path[256];
    snprintf(path, sizeof(path), "/proc/%d/maps", pid);
    FILE *f = fopen(path, "r");
    if (!f) return 0;
    char line[2048];
    int count = 0, cap = 128;
    mem_region_t *arr = malloc(sizeof(mem_region_t) * cap);
    while (fgets(line, sizeof(line), f)) {
        char addr[64], perms[8], rest[1024];
        if (sscanf(line, "%63s %7s %*s %*s %*s %1023[^\n]", addr, perms, rest) < 2) continue;
        char *dash = strchr(addr, '-');
        if (!dash) continue;
        *dash = '\0';
        uintptr_t start = (uintptr_t)strtoull(addr, NULL, 16);
        uintptr_t end = (uintptr_t)strtoull(dash+1, NULL, 16);
        if (count >= cap) { cap *= 2; arr = realloc(arr, sizeof(mem_region_t) * cap); }
        arr[count].start = start;
        arr[count].end = end;
        strncpy(arr[count].perms, perms, sizeof(arr[count].perms)-1);
        arr[count].perms[sizeof(arr[count].perms)-1] = '\0';
        char *p = rest;
        while (*p == ' ') ++p;
        if (*p) {
            char *nl = strchr(p, '\n'); if (nl) *nl = '\0';
            strncpy(arr[count].pathname, p, sizeof(arr[count].pathname)-1);
            arr[count].pathname[sizeof(arr[count].pathname)-1] = '\0';
        } else arr[count].pathname[0] = '\0';
        count++;
    }
    fclose(f);
    *out = arr;
    return count;
}

static ssize_t read_mem_region(pid_t pid, mem_region_t *mr, unsigned char *buf, size_t maxbytes) {
    if (!strchr(mr->perms, 'r')) return -1;
    char path[256];
    snprintf(path, sizeof(path), "/proc/%d/mem", pid);
    int fd = open(path, O_RDONLY);
    if (fd < 0) return -1;
    size_t region = (size_t)(mr->end - mr->start);
    size_t toread = region;
    if (toread > maxbytes) toread = maxbytes;
    ssize_t n = pread(fd, buf, toread, (off_t)mr->start);
    close(fd);
    if (n <= 0) return -1;
    return n;
}

/* -------------------- QuickScan (memory-focused) -------------------- */
static void run_quickscan(void) {
    log_append("QuickScan started");
    pid_t *pids = NULL;
    int npids = list_pids(&pids);
    unsigned char *buf = malloc(g_max_memory_snapshot);
    if (!buf) buf = malloc(1);
    bool any = false;

    int total_regions = 0;
    for (int i = 0; i < npids; ++i) {
        pid_t pid = pids[i];
        if (pid == getpid()) continue;
        mem_region_t *regions = NULL;
        int n = parse_maps(pid, &regions);
        for (int j = 0; j < n; ++j) if (strchr(regions[j].perms, 'r')) total_regions++;
        free(regions);
    }

    if (total_regions == 0) {
        print_progress_line("quickscan", 100, 0, 0);
        clear_progress_line();
        log_append("QuickScan: no readable regions found");
        free(buf);
        free(pids);
        return;
    }

    double avgPerRegion = 0.05;
    int estimatedSeconds = (int)ceil(total_regions * avgPerRegion);
    int processed = 0;

    for (int i = 0; i < npids && g_running; ++i) {
        pid_t pid = pids[i];
        if (pid == getpid()) continue;
        mem_region_t *regions = NULL;
        int n = parse_maps(pid, &regions);
        for (int j = 0; j < n && g_running; ++j) {
            if (!strchr(regions[j].perms, 'r')) continue;
            ssize_t r = read_mem_region(pid, &regions[j], buf, g_max_memory_snapshot);
            processed++;
            int percent = (int)((processed * 100) / total_regions);
            int elapsedEstimate = (int)round(processed * avgPerRegion);
            int remaining = estimatedSeconds - elapsedEstimate;
            if (remaining < 0) remaining = 0;
            print_progress_line("quickscan", percent, estimatedSeconds, remaining);

            if (r <= 0) continue;
            char virus[256] = {0};
            if (scan_buffer(buf, (unsigned long)r, virus, sizeof(virus))) {
                any = true;
                log_append("QuickScan INFECTION pid=%d path=%s virus=%s", pid, regions[j].pathname[0] ? regions[j].pathname : "anonymous", virus);
                alsa_alert_virus();
            }
        }
        free(regions);
    }

    clear_progress_line();
    if (any) log_append("QuickScan finished: infected");
    else { log_append("QuickScan finished: no threats"); alsa_alert_success(); }
    free(buf);
    free(pids);
}

/* -------------------- Background scan loop (automatic) -------------------- */
static void *main_loop(void *arg) {
    (void)arg;
    log_append("Background scan loop started (automatic)");
    /* Run an initial quickscan on startup */
    run_quickscan();

    while (g_running) {
        for (int i = 0; i < g_scan_interval_seconds && g_running; ++i) {
            sleep(1);
        }
        if (!g_running) break;
        if (g_paused) continue;
        log_append("Background scan cycle started (automatic)");

        pid_t *pids = NULL;
        int npids = list_pids(&pids);
        int total_tasks = 0;

        /* First pass: count tasks for ETA */
        for (int i = 0; i < npids; ++i) {
            pid_t pid = pids[i];
            if (pid == getpid()) continue;
            char fdpath[256];
            snprintf(fdpath, sizeof(fdpath), "/proc/%d/fd", pid);
            DIR *d = opendir(fdpath);
            if (d) {
                struct dirent *ent;
                while ((ent = readdir(d)) != NULL) if (ent->d_type != DT_DIR) total_tasks++;
                closedir(d);
            }
            mem_region_t *regions = NULL;
            int nregions = parse_maps(pid, &regions);
            for (int r = 0; r < nregions; ++r) if (regions[r].pathname[0] == '/') total_tasks++;
            free(regions);
        }

        if (total_tasks == 0) {
            print_progress_line("scan", 100, 0, 0);
            clear_progress_line();
            log_append("Background scan: no tasks found");
            free(pids);
            continue;
        }

        double avgPerTask = 0.05;
        int estimatedSeconds = (int)ceil(total_tasks * avgPerTask);
        int processed = 0;
        bool any_infected = false;

        /* Second pass: perform scanning */
        for (int i = 0; i < npids && g_running; ++i) {
            pid_t pid = pids[i];
            if (pid == getpid()) continue;
            char fdpath[256];
            snprintf(fdpath, sizeof(fdpath), "/proc/%d/fd", pid);
            DIR *d = opendir(fdpath);
            if (d) {
                struct dirent *ent;
                while ((ent = readdir(d)) != NULL && g_running) {
                    if (ent->d_type == DT_DIR) continue;
                    char linkpath[512];
                    snprintf(linkpath, sizeof(linkpath), "%s/%s", fdpath, ent->d_name);
                    char target[1024];
                    ssize_t n = readlink(linkpath, target, sizeof(target)-1);
                    processed++;
                    int percent = (int)((processed * 100) / total_tasks);
                    int elapsedEstimate = (int)round(processed * avgPerTask);
                    int remaining = estimatedSeconds - elapsedEstimate;
                    if (remaining < 0) remaining = 0;
                    print_progress_line("scan", percent, estimatedSeconds, remaining);

                    if (n <= 0) continue;
                    target[n] = '\0';
                    if (target[0] != '/') continue;
                    struct stat st;
                    if (stat(target, &st) != 0) continue;
                    if (!S_ISREG(st.st_mode)) continue;
                    if ((size_t)st.st_size > g_max_file_scan_size) {
                        FILE *f = fopen(target, "rb");
                        if (!f) continue;
                        unsigned char sample[1024*1024];
                        size_t r = fread(sample, 1, sizeof(sample), f);
                        fclose(f);
                        if (r > 0) {
                            char virus[256] = {0};
                            if (scan_buffer(sample, (unsigned long)r, virus, sizeof(virus))) {
                                any_infected = true;
                                log_append("INFECTION pid=%d file=%s virus=%s", pid, target, virus);
                                alsa_alert_virus();
                                char newp[1024];
                                if (quarantine_file(target, newp, sizeof(newp))) log_append("Quarantined %s -> %s", target, newp);
                            }
                        }
                    } else {
                        char virus[256] = {0};
                        if (scan_file_path(target, virus, sizeof(virus))) {
                            any_infected = true;
                            log_append("INFECTION pid=%d file=%s virus=%s", pid, target, virus);
                            alsa_alert_virus();
                            char newp[1024];
                            if (quarantine_file(target, newp, sizeof(newp))) log_append("Quarantined %s -> %s", target, newp);
                        }
                    }
                }
                closedir(d);
            }

            mem_region_t *regions = NULL;
            int nregions = parse_maps(pid, &regions);
            for (int r = 0; r < nregions && g_running; ++r) {
                if (regions[r].pathname[0] != '/') continue;
                processed++;
                int percent = (int)((processed * 100) / total_tasks);
                int elapsedEstimate = (int)round(processed * avgPerTask);
                int remaining = estimatedSeconds - elapsedEstimate;
                if (remaining < 0) remaining = 0;
                print_progress_line("scan", percent, estimatedSeconds, remaining);

                struct stat st;
                if (stat(regions[r].pathname, &st) != 0) continue;
                if (!S_ISREG(st.st_mode)) continue;
                char virus[256] = {0};
                if (scan_file_path(regions[r].pathname, virus, sizeof(virus))) {
                    any_infected = true;
                    log_append("INFECTION pid=%d mapped=%s virus=%s", pid, regions[r].pathname, virus);
                    alsa_alert_virus();
                    char newp[1024];
                    if (quarantine_file(regions[r].pathname, newp, sizeof(newp))) log_append("Quarantined %s -> %s", regions[r].pathname, newp);
                }
            }
            free(regions);
        }

        clear_progress_line();
        if (!any_infected) { alsa_alert_success(); log_append("Background scan cycle finished: no threats"); }
        else log_append("Background scan cycle finished: infections found");

        free(pids);
    }
    log_append("Background scan loop exiting");
    return NULL;
}

/* -------------------- freshclam helper -------------------- */
static void run_freshclam_background(void) {
    log_append("Running freshclam in background");
    pid_t pid = fork();
    if (pid == 0) {
        execlp("freshclam", "freshclam", (char*)NULL);
        _exit(1);
    } else if (pid > 0) {
        log_append("freshclam started pid=%d", pid);
    } else {
        log_append("freshclam fork failed: %s", strerror(errno));
    }
}

/* -------------------- Main (fully automatic, no interaction) -------------------- */
int main(void) {
    /* No CLI args, no interaction: configuration-less defaults above are used. */

    ensure_root_or_exit();

    signal(SIGINT, handle_sigint);
    signal(SIGTERM, handle_sigint);

    char errbuf[256];
    if (!clam_init_engine(errbuf, sizeof(errbuf))) {
        log_append("ClamAV init error: %s", errbuf);
        return 1;
    }

    /* Play startup tone (non-blocking) */
    alsa_alert_startup();

    log_append("Scanner started (automatic, foreground). quarantine=%s interval=%d",
               g_quarantine_dir, g_scan_interval_seconds);

    /* Start background scan thread (automatic) */
    pthread_t bg;
    if (pthread_create(&bg, NULL, main_loop, NULL) != 0) {
        log_append("Failed to start background thread");
        clam_cleanup_engine();
        return 1;
    }

    /* Main thread: periodically update signature database and sleep until termination.
       This keeps the process in foreground and fully automatic. */
    const int freshclam_interval_seconds = 60 * 60; /* hourly */
    int freshclam_counter = 0;
    while (g_running) {
        sleep(1);
        freshclam_counter++;
        if (freshclam_counter >= freshclam_interval_seconds) {
            freshclam_counter = 0;
            run_freshclam_background();
        }
    }

    /* Shutdown */
    log_append("Shutting down (automatic)");
    g_running = 0;
    pthread_join(bg, NULL);
    clam_cleanup_engine();
    log_append("Exited");
    return 0;
}

