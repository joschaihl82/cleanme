// elf_hist_mb.c
#define _XOPEN_SOURCE 700
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include <errno.h>
#include <stdint.h>
#include <inttypes.h>
#include <math.h>

#define ELF_MAGIC "\x7f""ELF"
#define PROG_BAR_WIDTH 40
#define PATH_MAX_LEN 4096
#define MB_DIV (1024.0*1024.0)

static size_t total_files = 0;
static size_t scanned_files = 0;

typedef struct {
    size_t *data;
    size_t count;
    size_t cap;
} size_array;

static void sizes_init(size_array *a) {
    a->cap = 256;
    a->count = 0;
    a->data = malloc(a->cap * sizeof(size_t));
    if (!a->data) { perror("malloc"); exit(1); }
}
static void sizes_push(size_array *a, size_t v) {
    if (a->count >= a->cap) {
        a->cap *= 2;
        a->data = realloc(a->data, a->cap * sizeof(size_t));
        if (!a->data) { perror("realloc"); exit(1); }
    }
    a->data[a->count++] = v;
}
static void sizes_free(size_array *a) { free(a->data); a->data = NULL; a->count = a->cap = 0; }

static void count_files(const char *path) {
    DIR *d = opendir(path);
    if (!d) return;
    struct dirent *e;
    while ((e = readdir(d)) != NULL) {
        if (strcmp(e->d_name, ".") == 0 || strcmp(e->d_name, "..") == 0) continue;
        char full[PATH_MAX_LEN];
        int n = snprintf(full, sizeof(full), "%s/%s", path, e->d_name);
        if (n >= (int)sizeof(full)) continue;
        struct stat st;
        if (lstat(full, &st) != 0) continue;
        if (S_ISDIR(st.st_mode)) {
            count_files(full);
        } else if (S_ISREG(st.st_mode)) {
            total_files++;
        }
    }
    closedir(d);
}

static void draw_progress(size_t done, size_t total) {
    double pct = total ? (100.0 * done / total) : 100.0;
    int filled = (int)((pct / 100.0) * PROG_BAR_WIDTH + 0.5);
    if (filled > PROG_BAR_WIDTH) filled = PROG_BAR_WIDTH;
    printf("\r[");
    for (int i = 0; i < filled; ++i) putchar('#');
    for (int i = filled; i < PROG_BAR_WIDTH; ++i) putchar('-');
    printf("] %6.2f%%  Scanned: %" PRIu64 "/%" PRIu64, pct, (uint64_t)done, (uint64_t)total);
    fflush(stdout);
}

static int is_elf_file(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    unsigned char buf[4];
    size_t r = fread(buf, 1, sizeof(buf), f);
    fclose(f);
    if (r < 4) return 0;
    return memcmp(buf, ELF_MAGIC, 4) == 0;
}

static void scan_dir(const char *path, size_array *sizes) {
    DIR *d = opendir(path);
    if (!d) return;
    struct dirent *e;
    while ((e = readdir(d)) != NULL) {
        if (strcmp(e->d_name, ".") == 0 || strcmp(e->d_name, "..") == 0) continue;
        char full[PATH_MAX_LEN];
        int n = snprintf(full, sizeof(full), "%s/%s", path, e->d_name);
        if (n >= (int)sizeof(full)) continue;
        struct stat st;
        if (lstat(full, &st) != 0) {
            scanned_files++;
            draw_progress(scanned_files, total_files);
            continue;
        }
        if (S_ISDIR(st.st_mode)) {
            scan_dir(full, sizes);
        } else if (S_ISREG(st.st_mode)) {
            scanned_files++;
            draw_progress(scanned_files, total_files);

            const char *ext = strrchr(e->d_name, '.');
            int ext_elf = (ext && strcmp(ext, ".elf") == 0);
            if (ext_elf || 1) {
                if (is_elf_file(full)) {
                    sizes_push(sizes, (size_t)st.st_size);
                }
            }
        } else {
            scanned_files++;
            draw_progress(scanned_files, total_files);
        }
    }
    closedir(d);
}

static int cmp_size(const void *a, const void *b) {
    size_t va = *(const size_t*)a;
    size_t vb = *(const size_t*)b;
    if (va < vb) return -1;
    if (va > vb) return 1;
    return 0;
}

/* Normal (Gaussian) PDF */
static double normal_pdf(double x, double mu, double sigma) {
    if (sigma <= 0.0) return 0.0;
    double z = (x - mu) / sigma;
    return (1.0 / (sigma * sqrt(2.0 * M_PI))) * exp(-0.5 * z * z);
}

/* Binomial PMF using log factorial to avoid overflow for moderate n */
static double log_factorial(size_t n) {
    double s = 0.0;
    for (size_t i = 2; i <= n; ++i) s += log((double)i);
    return s;
}
static double binomial_pmf(size_t n, size_t k, double p) {
    if (p < 0.0 || p > 1.0) return 0.0;
    if (k > n) return 0.0;
    double logC = log_factorial(n) - log_factorial(k) - log_factorial(n - k);
    double logp = k * log(p) + (n - k) * log(1.0 - p);
    return exp(logC + logp);
}

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <directory> [bins] [use_binomial]\n", argv[0]);
        return 2;
    }
    const char *root = argv[1];
    int bins = 20;
    int use_binomial = 0;
    if (argc >= 3) bins = atoi(argv[2]) > 0 ? atoi(argv[2]) : bins;
    if (argc >= 4) use_binomial = atoi(argv[3]) ? 1 : 0;

    total_files = 0;
    count_files(root);
    if (total_files == 0) {
        printf("Keine regulären Dateien gefunden im Verzeichnis: %s\n", root);
        return 0;
    }

    size_array sizes;
    sizes_init(&sizes);
    scanned_files = 0;
    draw_progress(0, total_files);
    scan_dir(root, &sizes);
    draw_progress(scanned_files, total_files);
    putchar('\n');

    printf("Gefundene ELF-Dateien: %zu\n", sizes.count);
    if (sizes.count == 0) {
        sizes_free(&sizes);
        return 0;
    }

    qsort(sizes.data, sizes.count, sizeof(size_t), cmp_size);

    /* compute mean and stddev */
    double sum = 0.0;
    for (size_t i = 0; i < sizes.count; ++i) sum += (double)sizes.data[i];
    double mean = sum / (double)sizes.count;
    double var = 0.0;
    for (size_t i = 0; i < sizes.count; ++i) {
        double d = (double)sizes.data[i] - mean;
        var += d * d;
    }
    var /= (double)sizes.count;
    double sigma = sqrt(var);

    /* histogram bins (linear) */
    size_t minv = sizes.data[0];
    size_t maxv = sizes.data[sizes.count - 1];
    double range = (double)maxv - (double)minv;
    if (range <= 0.0) range = 1.0;
    double binw = range / (double)bins;

    size_t *hist = calloc(bins, sizeof(size_t));
    if (!hist) { perror("calloc"); exit(1); }
    for (size_t i = 0; i < sizes.count; ++i) {
        int b = (int)((sizes.data[i] - minv) / binw);
        if (b < 0) b = 0;
        if (b >= bins) b = bins - 1;
        hist[b]++;
    }

    /* expected counts from normal (approx integral by pdf*binw) */
    double *expected_norm = malloc(bins * sizeof(double));
    for (int i = 0; i < bins; ++i) {
        double center = minv + (i + 0.5) * binw;
        double pdf = normal_pdf(center, mean, sigma);
        expected_norm[i] = pdf * binw * (double)sizes.count; /* expected count in bin */
    }

    /* optional: binomial model across bins (n=bins-1, k=bin index) */
    double *expected_binom = NULL;
    if (use_binomial) {
        expected_binom = malloc(bins * sizeof(double));
        size_t n = (size_t)(bins - 1);
        double p = 0.5; /* symmetric default */
        double totalprob = 0.0;
        for (size_t k = 0; k <= n; ++k) {
            double pmf = binomial_pmf(n, k, p);
            totalprob += pmf;
            if (k < (size_t)bins) expected_binom[k] = pmf * (double)sizes.count;
        }
        for (int i = (int)n + 1; i < bins; ++i) expected_binom[i] = 0.0;
        if (totalprob > 0.0) {
            double scale = (double)sizes.count / totalprob;
            for (int i = 0; i < bins; ++i) expected_binom[i] *= scale;
        }
    }

    /* print summary */
    printf("\nStatistik:\n");
    printf("Anzahl ELF-Dateien: %zu\n", sizes.count);
    printf("Min: %.3f MB, Max: %.3f MB\n", (double)minv / MB_DIV, (double)maxv / MB_DIV);
    printf("Mittelwert: %.3f MB\n", mean / MB_DIV);
    printf("StdDev: %.3f MB\n", sigma / MB_DIV);

    /* print histogram with counts and percentage share; ranges in MB */
    printf("\nHistogramm (bins=%d) - Bereiche in MB:\n", bins);
    printf("%5s %22s %10s %10s %12s %12s\n", "Bin", "Range (MB)", "Count", "Percent", "ExpNorm", "ExpBinom");
    for (int i = 0; i < bins; ++i) {
        double lo_mb = ((double)minv + i * binw) / MB_DIV;
        double hi_mb = ((double)minv + (i + 1) * binw) / MB_DIV;
        double percent = 100.0 * (double)hist[i] / (double)sizes.count;
        double en = expected_norm[i];
        double en_pct = 100.0 * en / (double)sizes.count;
        double eb = use_binomial ? expected_binom[i] : 0.0;
        double eb_pct = use_binomial ? (100.0 * eb / (double)sizes.count) : 0.0;
        printf("%3d  %8.3f - %8.3f  %8zu   %7.3f%%   %10.2f   %7.3f%%\n",
               i+1, lo_mb, hi_mb, hist[i], percent, en, eb_pct);
    }

    free(hist);
    free(expected_norm);
    if (expected_binom) free(expected_binom);
    sizes_free(&sizes);
    return 0;
}

