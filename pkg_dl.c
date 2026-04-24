/*
 * ghostbsd_fetch_deps_progress.c
 * Build: cc -O2 ghostbsd_fetch_deps_progress.c -o ghostbsd_fetch_deps_progress
 */

#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#define BASE_INDEX_URL "https://pkg.ghostbsd.org/stable/FreeBSD:13:amd64/latest/All/?wrap=1"
#define BASE_ALL_URL   "https://pkg.ghostbsd.org/stable/FreeBSD:13:amd64/latest/All/"
#define DOWNLOAD_DIR   "ghostbsd_pkgs"

typedef struct Node { char *s; struct Node *next; } Node;
typedef struct Dep  { char *name; char *version; struct Dep *next; } Dep;

static int ensure_dir(const char *path) {
    struct stat st;
    if (stat(path, &st) == 0) {
        if (S_ISDIR(st.st_mode)) return 0;
        fprintf(stderr, "Path exists and is not a directory: %s\n", path);
        return -1;
    }
    if (mkdir(path, 0755) == 0) return 0;
    perror("mkdir");
    return -1;
}

static int endswith(const char *s, const char *suffix) {
    size_t ls = strlen(s), lsf = strlen(suffix);
    return ls >= lsf && strcmp(s + ls - lsf, suffix) == 0;
}
static int startswith(const char *s, const char *prefix) {
    size_t lp = strlen(prefix);
    return strncmp(s, prefix, lp) == 0;
}

/* Prefer wget with bar, fallback to curl/fetch */
static int download_url_with_progress(const char *url, const char *out_path) {
    char cmd[4096];
    snprintf(cmd, sizeof(cmd),
             "if command -v wget >/dev/null 2>&1; then "
             "  WGET_PROGRESS=bar:force:noscroll wget --no-verbose --show-progress -O '%s' '%s'; "
             "elif command -v curl >/dev/null 2>&1; then "
             "  curl -fSL --progress-bar '%s' -o '%s'; "
             "elif command -v fetch >/dev/null 2>&1; then "
             "  fetch -o '%s' '%s'; "
             "else "
             "  echo 'No downloader (wget/curl/fetch) found.' >&2; exit 127; "
             "fi",
             out_path, url, url, out_path, out_path, url);
    int r = system(cmd);
    if (r != 0) { fprintf(stderr, "Failed to download: %s\n", url); return -1; }
    return 0;
}

static int download_url_quiet(const char *url, const char *out_path) {
    char cmd[4096];
    snprintf(cmd, sizeof(cmd),
             "if command -v wget >/dev/null 2>&1; then "
             "  wget -q -O '%s' '%s'; "
             "elif command -v curl >/dev/null 2>&1; then "
             "  curl -fsSL '%s' -o '%s'; "
             "elif command -v fetch >/dev/null 2>&1; then "
             "  fetch -qo '%s' '%s'; "
             "else "
             "  echo 'No downloader (wget/curl/fetch) found.' >&2; exit 127; "
             "fi",
             out_path, url, url, out_path, out_path, url);
    int r = system(cmd);
    return r == 0 ? 0 : -1;
}

/* Extract +MANIFEST (GNU tar usually auto-detects xz). Fallback uses xz | tar. */
static char *read_file(const char *path) {
    FILE *f = fopen(path, "rb"); if (!f) return NULL;
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return NULL; }
    long n = ftell(f); if (n < 0) { fclose(f); return NULL; }
    rewind(f);
    char *buf = (char*)malloc((size_t)n + 1); if (!buf) { fclose(f); return NULL; }
    size_t rd = fread(buf, 1, (size_t)n, f);
    fclose(f);
    buf[rd] = '\0';
    return buf;
}

static char *extract_manifest(const char *pkg_path) {
    char cmd[2048];
    snprintf(cmd, sizeof(cmd), "tar -xO -f '%s' '+MANIFEST' 2>/dev/null > manifest.tmp", pkg_path);
    int r = system(cmd);
    if (r != 0) {
        snprintf(cmd, sizeof(cmd), "xz -dc '%s' | tar -xO -f - '+MANIFEST' 2>/dev/null > manifest.tmp", pkg_path);
        r = system(cmd);
    }
    if (r != 0) { fprintf(stderr, "Could not extract +MANIFEST from %s\n", pkg_path); return NULL; }
    char *m = read_file("manifest.tmp");
    unlink("manifest.tmp");
    return m;
}

/* Parse .txz OR .pkg links from HTML */
static Node *parse_pkg_filenames_from_html(const char *html) {
    Node *head = NULL;
    const char *p = html;
    while ((p = strstr(p, "href=\"")) != NULL) {
        p += 6;
        const char *q = strchr(p, '"');
        if (!q) break;
        size_t len = (size_t)(q - p);
        if (len < 5) continue;
        char *link = (char*)malloc(len + 1);
        memcpy(link, p, len); link[len] = '\0';

        if (endswith(link, ".txz") || endswith(link, ".pkg")) {
            const char *fname = strrchr(link, '/');
            fname = fname ? fname + 1 : link;
            Node *n = (Node*)calloc(1, sizeof(Node));
            n->s = strdup(fname);
            n->next = head;
            head = n;
        }
        free(link);
    }
    return head;
}

/* Split name/version from "<name>-<version>.txz" or ".pkg" */
static int split_name_version_any(const char *filename, char **name_out, char **ver_out) {
    size_t len = strlen(filename);
    if (!(endswith(filename, ".txz") || endswith(filename, ".pkg"))) return -1;
    size_t base_len = len - (endswith(filename, ".txz") ? 4 : 4); /* both suffix length 4 */
    ssize_t i = (ssize_t)base_len - 1;
    while (i >= 0 && filename[i] != '-') i--;
    if (i < 0) return -1;
    const char *ver_start = filename + i + 1;
    if (!isdigit((unsigned char)ver_start[0])) {
        ssize_t j = i - 1;
        while (j >= 0 && filename[j] != '-') j--;
        if (j < 0) return -1;
        ver_start = filename + j + 1;
        if (!isdigit((unsigned char)ver_start[0])) return -1;
        i = j;
    }
    size_t name_len = (size_t)i;
    char *name = (char*)malloc(name_len + 1);
    memcpy(name, filename, name_len); name[name_len] = '\0';
    size_t ver_len = base_len - (size_t)(i + 1);
    char *ver = (char*)malloc(ver_len + 1);
    memcpy(ver, ver_start, ver_len); ver[ver_len] = '\0';
    *name_out = name; *ver_out = ver;
    return 0;
}

static int set_has(Node *set, const char *s) { for (Node *n = set; n; n = n->next) if (strcmp(n->s, s) == 0) return 1; return 0; }
static void set_add(Node **set, const char *s) { if (!set_has(*set, s)) { Node *n = (Node*)calloc(1, sizeof(Node)); n->s = strdup(s); n->next = *set; *set = n; } }
static void free_list(Node *n) { while (n) { Node *t = n->next; free(n->s); free(n); n = t; } }
static void free_deps(Dep *d) { while (d) { Dep *t = d->next; free(d->name); free(d->version); free(d); d = t; } }

/* Minimal deps parser (UCL/YAML-ish) */
static Dep *parse_deps(const char *m) {
    const char *p = strstr(m, "deps");
    if (!p) return NULL;
    Dep *head = NULL, *tail = NULL;

    const char *cur = p;
    while (*cur && *cur != '{' && *cur != '\n' && *cur != ':') cur++;
    if (*cur == '{') cur++;
    else if (*cur == ':') cur++;

    while (*cur) {
        while (*cur && (isspace((unsigned char)*cur) || *cur == ',')) cur++;
        if (!*cur || *cur == '}') break;

        const char *name_start = NULL, *name_end = NULL;
        if (*cur == '"' || *cur == '\'') {
            char quote = *cur++;
            name_start = cur;
            while (*cur && *cur != quote) cur++;
            name_end = cur;
            if (*cur == quote) cur++;
        } else {
            name_start = cur;
            while (*cur && !isspace((unsigned char)*cur) && *cur != ':' && *cur != '=' && *cur != '{') cur++;
            name_end = cur;
        }
        if (!name_start || !name_end || name_end <= name_start) break;

        while (*cur && *cur != '{' && *cur != '\n' && *cur != '=') cur++;
        if (*cur == '=') { cur++; while (*cur && *cur != '{') cur++; }
        if (!*cur) break;

        const char *block_start = NULL, *block_end = NULL;
        if (*cur == '{') {
            int depth = 0; block_start = cur++; depth++;
            while (*cur && depth > 0) { if (*cur == '{') depth++; else if (*cur == '}') depth--; cur++; }
            block_end = cur;
        } else {
            block_start = cur;
            while (*cur && *cur != '\n') cur++;
            const char *scan = cur;
            while (*scan) {
                const char *nl = scan; if (*nl == '\n') nl++;
                const char *ind = nl;
                int spaces = 0; while (*ind == ' ' || *ind == '\t') { ind++; spaces++; }
                if (spaces == 0) { block_end = scan; break; }
                scan = ind; while (*scan && *scan != '\n') scan++;
            }
            if (!block_end) block_end = cur;
        }

        const char *version = NULL; const char *bp = block_start;
        while (bp < block_end) {
            if (strncmp(bp, "version", 7) == 0) {
                const char *v = bp + 7;
                while (v < block_end && (isspace((unsigned char)*v) || *v == ':' || *v == '=')) v++;
                if (v >= block_end) break;
                if (*v == '"' || *v == '\'') {
                    char quote = *v++; const char *vs = v;
                    while (v < block_end && *v != quote) v++;
                    size_t vl = (size_t)(v - vs);
                    char *vv = (char*)malloc(vl + 1); memcpy(vv, vs, vl); vv[vl] = '\0'; version = vv; break;
                } else {
                    const char *vs = v;
                    while (v < block_end && !isspace((unsigned char)*v) && *v != ',' && *v != '}') v++;
                    size_t vl = (size_t)(v - vs);
                    char *vv = (char*)malloc(vl + 1); memcpy(vv, vs, vl); vv[vl] = '\0'; version = vv; break;
                }
            }
            bp++;
        }

        size_t nl = (size_t)(name_end - name_start);
        char *name = (char*)malloc(nl + 1); memcpy(name, name_start, nl); name[nl] = '\0';
        for (size_t i = 0; i < nl; i++) if (isspace((unsigned char)name[i])) { name[i] = '\0'; break; }

        if (version) {
            Dep *d = (Dep*)calloc(1, sizeof(Dep));
            d->name = name; d->version = (char*)version; d->next = NULL;
            if (!head) head = d; else tail->next = d; tail = d;
        } else {
            free(name);
        }
    }
    return head;
}

static const char *find_filename(Node *files, const char *name, const char *version) {
    for (Node *n = files; n; n = n->next) {
        char *nf = NULL, *vf = NULL;
        if (split_name_version_any(n->s, &nf, &vf) == 0) {
            int ok = strcmp(nf, name) == 0 && strcmp(vf, version) == 0;
            free(nf); free(vf);
            if (ok) return n->s;
        }
    }
    return NULL;
}

static const char *choose_by_prefix(Node *files, const char *prefix) {
    const char *best = NULL;
    for (Node *n = files; n; n = n->next) {
        char *nf = NULL, *vf = NULL;
        if (split_name_version_any(n->s, &nf, &vf) == 0) {
            if (startswith(nf, prefix)) best = n->s;
        }
        free(nf); free(vf);
    }
    return best;
}

static int download_pkg(const char *filename, size_t done, size_t total) {
    char url[1024], out[1024];
    snprintf(url, sizeof(url), "%s%s", BASE_ALL_URL, filename);
    snprintf(out, sizeof(out), "%s/%s", DOWNLOAD_DIR, filename);
    struct stat st;
    if (stat(out, &st) == 0 && st.st_size > 0) {
        printf("[%zu/%zu] Already have %s\n", done, total, filename);
        return 0;
    }
    printf("[%zu/%zu] Downloading %s\n", done, total, filename);
    return download_url_with_progress(url, out);
}

static int process_pkg_recursive(Node *files, const char *filename, Node **downloaded, size_t *done, size_t total) {
    if (set_has(*downloaded, filename)) return 0;
    if (download_pkg(filename, *done + 1, total) != 0) return -1;
    set_add(downloaded, filename);
    (*done)++;

    char path[1024];
    snprintf(path, sizeof(path), "%s/%s", DOWNLOAD_DIR, filename);
    char *manifest = extract_manifest(path);
    if (!manifest) { fprintf(stderr, "Failed to read manifest from %s\n", filename); return -1; }
    Dep *deps = parse_deps(manifest);
    free(manifest);

    for (Dep *d = deps; d; d = d->next) {
        const char *depfile = find_filename(files, d->name, d->version);
        if (!depfile) {
            fprintf(stderr, "Warning: missing in index: %s-%s\n", d->name, d->version);
            continue;
        }
        if (process_pkg_recursive(files, depfile, &*downloaded, done, total) != 0) {
            fprintf(stderr, "Failed dependency: %s-%s\n", d->name, d->version);
        }
    }
    free_deps(deps);
    return 0;
}

/* Estimate total count as starting packages; counter increments as we go */
static size_t estimate_total(const char **starts, size_t nstarts) { return nstarts; }

int main(int argc, char **argv) {
    const char *default_prefixes[] = {
        /* Common dev tool names; adjust per actual repo contents */
        "gcc", "gcc12", "gcc13",
        "llvm", "clang",
        "gmake", "cmake", "ninja",
        "binutils", "gdb", "pkgconf",
        "autoconf", "automake", "libtool"
    };
    const char **prefixes = NULL; size_t prefix_count = 0;

    if (argc > 1) { prefixes = (const char**)&argv[1]; prefix_count = (size_t)(argc - 1); }
    else { prefixes = default_prefixes; prefix_count = sizeof(default_prefixes) / sizeof(default_prefixes[0]); }

    if (ensure_dir(DOWNLOAD_DIR) != 0) return 1;

    if (download_url_quiet(BASE_INDEX_URL, "index.html") != 0) { fprintf(stderr, "Failed to fetch index page.\n"); return 1; }
    char *html = read_file("index.html"); unlink("index.html");
    if (!html) { fprintf(stderr, "Failed to read index HTML.\n"); return 1; }

    Node *files = parse_pkg_filenames_from_html(html); free(html);
    if (!files) { fprintf(stderr, "No package files (.txz/.pkg) found.\n"); return 1; }

    /* Optional: print a few parsed filenames to verify */
    {
        int shown = 0;
        for (Node *n = files; n && shown < 10; n = n->next, shown++) {
            printf("Found: %s\n", n->s);
        }
        if (shown == 0) printf("Parsed index but found zero entries.\n");
    }

    Node *downloaded = NULL;
    const char **starts = (const char**)calloc(prefix_count, sizeof(char*));
    size_t nstarts = 0;
    for (size_t i = 0; i < prefix_count; i++) {
        const char *start = choose_by_prefix(files, prefixes[i]);
        if (!start) {
            fprintf(stderr, "Note: no package for '%s'\n", prefixes[i]);
            continue;
        }
        starts[nstarts++] = start;
    }

    size_t total = estimate_total(starts, nstarts), done = 0;
    for (size_t i = 0; i < nstarts; i++) {
        const char *start = starts[i];
        printf("Start: %s\n", start);
        if (process_pkg_recursive(files, start, &downloaded, &done, total) != 0) {
            fprintf(stderr, "Failed processing %s\n", start);
        }
    }

    size_t count = 0; for (Node *n = downloaded; n; n = n->next) count++;
    printf("\nDownloaded %zu packages into ./%s\n", count, DOWNLOAD_DIR);

    free(starts);
    free_list(downloaded);
    free_list(files);
    return 0;
}
