/*
  amalgamate_regex.c
  Compile: cc -std=c99 -Wall -O2 amalgamate_regex.c -o amalgamate
  Usage:   ./amalgamate <root.c> <amalgam.c>
*/

#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <regex.h>
#include <limits.h>
#include <unistd.h>
#include <errno.h>

#define INITIAL_CAP 128

/* Dynamic set of visited canonical paths */
typedef struct {
    char **items;
    size_t count;
    size_t cap;
} strset_t;

static void set_init(strset_t *s) {
    s->items = malloc(sizeof(char*) * INITIAL_CAP);
    s->count = 0;
    s->cap = (s->items ? INITIAL_CAP : 0);
}

static void set_free(strset_t *s) {
    if (!s) return;
    for (size_t i = 0; i < s->count; ++i) free(s->items[i]);
    free(s->items);
    s->items = NULL;
    s->count = s->cap = 0;
}

static bool set_contains(strset_t *s, const char *path) {
    for (size_t i = 0; i < s->count; ++i) {
        if (strcmp(s->items[i], path) == 0) return true;
    }
    return false;
}

static bool set_add(strset_t *s, const char *path) {
    if (set_contains(s, path)) return false;
    if (s->count + 1 > s->cap) {
        size_t ncap = s->cap ? s->cap * 2 : INITIAL_CAP;
        char **tmp = realloc(s->items, sizeof(char*) * ncap);
        if (!tmp) return false;
        s->items = tmp;
        s->cap = ncap;
    }
    s->items[s->count++] = strdup(path);
    return true;
}

/* Regex patterns */
static const char *local_pat = "^[[:space:]]*#[[:space:]]*include[[:space:]]*\"([^\"]+)\"";
static const char *system_pat = "^[[:space:]]*#[[:space:]]*include[[:space:]]*<([^>]+)>";

/* Helper: get directory name of a path (not using strchr) */
static void get_dirname(const char *path, char *out, size_t out_sz) {
    /* copy path then find last slash using manual loop from end */
    size_t len = strlen(path);
    if (len == 0) {
        out[0] = '\0';
        return;
    }
    ssize_t i;
    for (i = (ssize_t)len - 1; i >= 0; --i) {
        if (path[i] == '/' || path[i] == '\\') break;
    }
    if (i < 0) {
        out[0] = '\0';
    } else {
        size_t copy_len = (size_t)i;
        if (copy_len >= out_sz) copy_len = out_sz - 1;
        memcpy(out, path, copy_len);
        out[copy_len] = '\0';
    }
}

/* Resolve include relative to current_dir; returns malloc'd canonical path or NULL */
static char *resolve_include(const char *current_dir, const char *include) {
    char candidate[PATH_MAX];
    if (current_dir[0] == '\0') {
        if (strlen(include) >= PATH_MAX) return NULL;
        strncpy(candidate, include, PATH_MAX);
    } else {
        /* join current_dir + "/" + include */
        size_t dlen = strlen(current_dir);
        size_t ilen = strlen(include);
        if (dlen + 1 + ilen >= PATH_MAX) return NULL;
        memcpy(candidate, current_dir, dlen);
        candidate[dlen] = '/';
        memcpy(candidate + dlen + 1, include, ilen);
        candidate[dlen + 1 + ilen] = '\0';
    }

    char *real = realpath(candidate, NULL);
    if (!real) {
        /* try include as absolute or relative without realpath (fallback) */
        if (access(candidate, R_OK) == 0) {
            return strdup(candidate);
        }
        return NULL;
    }
    return real;
}

/* Process a file recursively */
static void process_file(const char *path, FILE *out, regex_t *re_local, regex_t *re_system, strset_t *visited) {
    char *canonical = realpath(path, NULL);
    if (!canonical) {
        /* If realpath fails, try using path as-is if readable */
        if (access(path, R_OK) != 0) {
            fprintf(stderr, "Warning: cannot open %s: %s\n", path, strerror(errno));
            return;
        }
        canonical = strdup(path);
        if (!canonical) return;
    }

    if (set_contains(visited, canonical)) {
        free(canonical);
        return;
    }
    set_add(visited, canonical);

    FILE *f = fopen(canonical, "r");
    if (!f) {
        fprintf(stderr, "Warning: cannot open %s: %s\n", canonical, strerror(errno));
        free(canonical);
        return;
    }

    char *line = NULL;
    size_t n = 0;
    ssize_t len;

    char curdir[PATH_MAX];
    get_dirname(canonical, curdir, sizeof(curdir));

    while ((len = getline(&line, &n, f)) != -1) {
        /* Check system include first */
        regmatch_t m_system[2];
        if (regexec(re_system, line, 2, m_system, 0) == 0) {
            /* system include: copy verbatim */
            fputs(line, out);
            continue;
        }

        /* Check local include */
        regmatch_t m_local[2];
        if (regexec(re_local, line, 2, m_local, 0) == 0) {
            /* extract filename from capture group */
            int start = (int)m_local[1].rm_so;
            int end = (int)m_local[1].rm_eo;
            int flen = end - start;
            if (flen <= 0) continue;
            char *incname = malloc((size_t)flen + 1);
            if (!incname) continue;
            memcpy(incname, line + start, (size_t)flen);
            incname[flen] = '\0';

            char *resolved = resolve_include(curdir, incname);
            free(incname);
            if (!resolved) {
                fprintf(stderr, "Warning: included file not found: %s (included from %s)\n", line + start, canonical);
                continue;
            }
            process_file(resolved, out, re_local, re_system, visited);
            free(resolved);
            continue;
        }

        /* otherwise copy line */
        fputs(line, out);
    }

    free(line);
    fclose(f);
    free(canonical);
}

int main(int argc, char **argv) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <root.c> <amalgam.c>\n", argv[0]);
        return 1;
    }

    const char *root = argv[1];
    const char *outpath = argv[2];

    regex_t re_local, re_system;
    if (regcomp(&re_local, local_pat, REG_EXTENDED | REG_NEWLINE) != 0) {
        fprintf(stderr, "Failed to compile local include regex\n");
        return 2;
    }
    if (regcomp(&re_system, system_pat, REG_EXTENDED | REG_NEWLINE) != 0) {
        fprintf(stderr, "Failed to compile system include regex\n");
        regfree(&re_local);
        return 2;
    }

    FILE *out = fopen(outpath, "w");
    if (!out) {
        fprintf(stderr, "Error: cannot open output %s: %s\n", outpath, strerror(errno));
        regfree(&re_local);
        regfree(&re_system);
        return 1;
    }

    strset_t visited;
    set_init(&visited);

    process_file(root, out, &re_local, &re_system, &visited);

    set_free(&visited);
    fclose(out);
    regfree(&re_local);
    regfree(&re_system);

    printf("Amalgamation complete -> %s\n", outpath);
    return 0;
}

