/* amalgamate.c
 *
 * Einfache Amalgamierungstool in C.
 *
 * Usage:
 *   ./amalgamate [-o output.c] [-I include_dir]... [-s] entry.c
 *
 * - Inlines "..." includes by default.
 * - Use -s to also attempt to inline <...> system includes.
 *
 * Limitations/Notes:
 * - Pfadauflösung: relative includes relativ zur Datei die inkludiert.
 * - Erkennung von Header-Guards: sehr heuristisch (prüft frühe #ifndef/#define).
 * - Versucht doppelte Einbindung anhand kanonischem Pfad zu verhindern.
 *
 */

#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <errno.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <limits.h>
#include <unistd.h>
#include <libgen.h>

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

/* --------------------------- Utilities --------------------------- */

static void die(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    fputc('\n', stderr);
    exit(EXIT_FAILURE);
}

static char *xstrdup(const char *s) {
    if (!s) return NULL;
    char *r = strdup(s);
    if (!r) die("Out of memory");
    return r;
}

/* join dir + filename into allocated string, handling '/' */
static char *path_join(const char *dir, const char *file) {
    if (!dir || dir[0] == '\0') return xstrdup(file);
    size_t n = strlen(dir);
    int needsep = (dir[n-1] != '/');
    size_t len = n + (needsep ? 1 : 0) + strlen(file) + 1;
    char *out = malloc(len);
    if (!out) die("Out of memory");
    snprintf(out, len, "%s%s%s", dir, needsep ? "/" : "", file);
    return out;
}

/* canonicalize path (realpath if possible, else normalize relative components) */
static char *canonicalize(const char *path) {
    if (!path) return NULL;
    char buf[PATH_MAX];
    if (realpath(path, buf)) {
        return xstrdup(buf);
    }
    /* fallback: try to resolve relative components without symlink resolution */
    if (path[0] == '/') {
        return xstrdup(path);
    } else {
        char cwd[PATH_MAX];
        if (!getcwd(cwd, sizeof(cwd))) die("getcwd failed: %s", strerror(errno));
        char *joined = path_join(cwd, path);
        return joined;
    }
}

/* read entire file into allocated buffer (null-terminated) */
static char *read_file_text(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return NULL; }
    long sz = ftell(f);
    if (sz < 0) { fclose(f); return NULL; }
    rewind(f);
    char *buf = malloc((size_t)sz + 1);
    if (!buf) { fclose(f); return NULL; }
    size_t got = fread(buf, 1, (size_t)sz, f);
    fclose(f);
    buf[got] = '\0';
    return buf;
}

/* simple structure to track included files using dynamic array of canonical paths */
typedef struct {
    char **items;
    size_t n, cap;
} strset;

static void strset_init(strset *s) { s->items = NULL; s->n = s->cap = 0; }
static void strset_free(strset *s) {
    for (size_t i=0;i<s->n;i++) free(s->items[i]);
    free(s->items);
    s->items = NULL; s->n = s->cap = 0;
}
static int strset_contains(strset *s, const char *path) {
    for (size_t i=0;i<s->n;i++) if (strcmp(s->items[i], path) == 0) return 1;
    return 0;
}
static void strset_add(strset *s, const char *path) {
    if (strset_contains(s, path)) return;
    if (s->n == s->cap) {
        size_t nc = s->cap ? s->cap*2 : 16;
        s->items = realloc(s->items, nc * sizeof(char*));
        if (!s->items) die("Out of memory");
        s->cap = nc;
    }
    s->items[s->n++] = xstrdup(path);
}

/* ------------------- Header-guard / pragma once detection ------------------- */

/* Try to detect #pragma once anywhere in the first N lines */
static int has_pragma_once(const char *text) {
    const char *p = text;
    int lines = 0;
    while (*p && lines < 200) {
        /* skip leading spaces */
        while (*p == ' ' || *p == '\t') p++;
        if (strncmp(p, "#pragma", 7) == 0) {
            const char *q = p + 7;
            while (*q == ' ' || *q == '\t') q++;
            if (strncmp(q, "once", 4) == 0) return 1;
        }
        /* advance to next line */
        const char *nl = strchr(p, '\n');
        if (!nl) break;
        p = nl + 1;
        lines++;
    }
    return 0;
}

/* Heuristically detect header guard name and positions.
 * If found returns 1 and sets *guard_start, *guard_define_line (line index, 0-based),
 * *guard_end_pos (pointer to final #endif position in text). Also returns name via out_name (allocated).
 *
 * Approach: check first 50 non-empty lines for pattern:
 *   #ifndef NAME
 *   #define NAME
 * then find a corresponding #endif near end.
 */
static int detect_header_guard(const char *text, size_t *guard_ifndef_pos, size_t *guard_define_pos, char **out_name, const char **endif_pos) {
    const char *p = text;
    const char *ifn = NULL;
    const char *defn = NULL;
    char namebuf[256] = {0};
    int found = 0;
    int lines = 0;
    /* search first 200 lines */
    while (*p && lines < 200) {
        /* skip whitespace */
        const char *line = p;
        while (*line == ' ' || *line == '\t') line++;
        if (strncmp(line, "#ifndef", 7) == 0) {
            const char *q = line + 7;
            while (*q == ' ' || *q == '\t') q++;
            /* read token */
            int i=0;
            while ((*q >= 'A' && *q <= 'Z') || (*q >= '0' && *q <= '9') || *q == '_' || (*q >= 'a' && *q <= 'z')) {
                if (i < (int)sizeof(namebuf)-1) namebuf[i++] = *q;
                q++;
            }
            namebuf[i] = '\0';
            ifn = line;
            /* now check next few lines for #define same name */
            const char *r = strchr(line, '\n');
            if (!r) break;
            r++;
            int lookahead = 0;
            while (*r && lookahead < 10) {
                const char *s = r;
                while (*s == ' ' || *s == '\t') s++;
                if (strncmp(s, "#define", 7) == 0) {
                    const char *t = s + 7;
                    while (*t == ' ' || *t == '\t') t++;
                    /* read token */
                    char buf2[256]={0};
                    int j=0;
                    while ((*t >= 'A' && *t <= 'Z') || (*t >= '0' && *t <= '9') || *t == '_' || (*t >= 'a' && *t <= 'z')) {
                        if (j < (int)sizeof(buf2)-1) buf2[j++] = *t;
                        t++;
                    }
                    buf2[j] = '\0';
                    if (strcmp(buf2, namebuf) == 0) {
                        defn = s;
                        found = 1;
                        break;
                    }
                }
                const char *nln = strchr(r, '\n');
                if (!nln) break;
                r = nln + 1;
                lookahead++;
            }
            if (found) break;
        }
        const char *nl = strchr(p, '\n');
        if (!nl) break;
        p = nl + 1;
        lines++;
    }
    if (!found) return 0;
    /* Find final matching #endif roughly at end. We'll search backwards for last "#endif" */
    const char *end = text + strlen(text);
    const char *last_endif = NULL;
    const char *q = end;
    while (q > text) {
        const char *line_start = q;
        /* find start of this line */
        while (line_start > text && *(line_start-1) != '\n') line_start--;
        const char *s = line_start;
        while (*s == ' ' || *s == '\t') s++;
        if (strncmp(s, "#endif", 6) == 0) {
            last_endif = s;
            break;
        }
        if (line_start == text) break;
        q = line_start - 1;
    }
    if (!last_endif) return 0;
    *guard_ifndef_pos = (size_t)(ifn - text);
    *guard_define_pos = (size_t)(defn - text);
    *out_name = xstrdup(namebuf);
    *endif_pos = last_endif;
    return 1;
}

/* Remove the outer header guard (#ifndef/#define ... #endif) from text.
 * Returns newly allocated string with guard removed; caller frees.
 * If no guard found, returns a duplicate of original.
 */
static char *strip_header_guard(const char *text) {
    size_t ifpos, defpos;
    const char *endifpos;
    char *name = NULL;
    if (!detect_header_guard(text, &ifpos, &defpos, &name, &endifpos)) {
        if (name) free(name);
        return xstrdup(text);
    }
    size_t prefix_len = ifpos;
    size_t suffix_len = strlen(endifpos);
    /* Build new string: everything before #ifndef (but often we want code after #define) */
    /* More correctly: include everything AFTER the #define line up to before the final #endif. */
    /* Find end of define line */
    const char *def_line_end = strchr(text + defpos, '\n');
    if (!def_line_end) def_line_end = text + strlen(text);
    else def_line_end++; /* position after newline */
    size_t body_len = (size_t)(endifpos - def_line_end);
    char *out = malloc(body_len + 1);
    if (!out) die("Out of memory");
    memcpy(out, def_line_end, body_len);
    out[body_len] = '\0';
    free(name);
    return out;
}

/* ------------------- Include parsing ------------------- */

/* Try to parse a single include directive from a line.
 * Returns:
 *  - 0 if no include found
 *  - 1 if found and type is " (quoted) => sets *is_quoted=1 and out_name allocated
 *  - 2 if found and type is <...> => sets *is_quoted=0 and out_name allocated
 */
static int parse_include_line(const char *line, int *is_quoted, char **out_name) {
    const char *p = line;
    /* skip leading whitespace */
    while (*p == ' ' || *p == '\t') p++;
    if (*p != '#') return 0;
    p++;
    while (*p == ' ' || *p == '\t') p++;
    if (strncmp(p, "include", 7) != 0) return 0;
    p += 7;
    while (*p == ' ' || *p == '\t') p++;
    if (*p == '\"') {
        p++;
        const char *q = p;
        while (*q && *q != '\"' && *q != '\n' && *q != '\r') q++;
        size_t len = q - p;
        *out_name = malloc(len + 1);
        if (!*out_name) die("Out of memory");
        memcpy(*out_name, p, len);
        (*out_name)[len] = '\0';
        *is_quoted = 1;
        return 1;
    } else if (*p == '<') {
        p++;
        const char *q = p;
        while (*q && *q != '>' && *q != '\n' && *q != '\r') q++;
        size_t len = q - p;
        *out_name = malloc(len + 1);
        if (!*out_name) die("Out of memory");
        memcpy(*out_name, p, len);
        (*out_name)[len] = '\0';
        *is_quoted = 0;
        return 2;
    }
    return 0;
}

/* ------------------- Core processing ------------------- */

typedef struct {
    strset included_files; /* canonical paths */
    strset guard_names;    /* header guard symbols seen to avoid reinserting guarded headers */
    strset pragma_once_files; /* canonical paths that had pragma once */
    int inline_system;     /* -s */
    char **include_paths;  /* array of include dirs from -I */
    size_t include_paths_n;
    FILE *outf;
    int verbose;
} ctx_t;

static void ctx_init(ctx_t *c) {
    strset_init(&c->included_files);
    strset_init(&c->guard_names);
    strset_init(&c->pragma_once_files);
    c->inline_system = 0;
    c->include_paths = NULL;
    c->include_paths_n = 0;
    c->outf = stdout;
    c->verbose = 0;
}
static void ctx_free(ctx_t *c) {
    strset_free(&c->included_files);
    strset_free(&c->guard_names);
    strset_free(&c->pragma_once_files);
    for (size_t i=0;i<c->include_paths_n;i++) free(c->include_paths[i]);
    free(c->include_paths);
}

/* Try to locate include file. For quoted include, first search in dir_of_current, then -I paths, then as given path.
 * For system include (<...>) normally we don't try to inline unless inline_system set; if inline_system, we search -I and maybe /usr/include.
 * Returns allocated canonical path string on success, NULL on not found.
 */
static char *locate_include(ctx_t *c, const char *incname, int is_quoted, const char *current_file) {
    /* If incname is absolute path */
    if (incname[0] == '/') {
        char *canon = canonicalize(incname);
        struct stat st;
        if (canon && stat(canon, &st) == 0) return canon;
        free(canon);
    }
    /* current dir if quoted */
    if (is_quoted && current_file) {
        char curdir[PATH_MAX];
        strncpy(curdir, current_file, sizeof(curdir));
        curdir[sizeof(curdir)-1] = '\0';
        char *d = dirname(curdir);
        char *cand = path_join(d, incname);
        char *canon = canonicalize(cand);
        free(cand);
        if (canon) {
            struct stat st;
            if (stat(canon, &st) == 0) return canon;
            free(canon);
        }
    }
    /* search include paths (-I) */
    for (size_t i=0;i<c->include_paths_n;i++) {
        char *cand = path_join(c->include_paths[i], incname);
        char *canon = canonicalize(cand);
        free(cand);
        if (canon) {
            struct stat st;
            if (stat(canon, &st) == 0) return canon;
            free(canon);
        }
    }
    /* as fallback, try relative to cwd */
    char *canon = canonicalize(incname);
    if (canon) {
        struct stat st; if (stat(canon, &st) == 0) return canon;
        free(canon);
    }
    /* not found */
    return NULL;
}

/* Write a comment marker to output */
static void write_marker(FILE *out, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    fprintf(out, "/* ");
    vfprintf(out, fmt, ap);
    fprintf(out, " */\n");
    va_end(ap);
}

/* Main recursive processor: reads file, writes amalgamated code to ctx->outf.
 * current_file must be canonical path or NULL for stdin.
 */
static void process_file(ctx_t *ctx, const char *current_file) {
    if (!current_file) die("Internal error: current_file NULL");
    if (strset_contains(&ctx->included_files, current_file)) {
        if (ctx->verbose) fprintf(stderr, "skip already included: %s\n", current_file);
        return;
    }
    strset_add(&ctx->included_files, current_file);

    char *text = read_file_text(current_file);
    if (!text) die("failed to read %s: %s", current_file, strerror(errno));
    if (ctx->verbose) fprintf(stderr, "processing: %s\n", current_file);

    int has_once = has_pragma_once(text);
    if (has_once) {
        strset_add(&ctx->pragma_once_files, current_file);
    }

    /* Detect header guard and maybe strip it before printing (we will avoid reinserting guard macros) */
    size_t ifpos=0, defpos=0;
    const char *endifpos = NULL;
    char *guard_name = NULL;
    int found_guard = detect_header_guard(text, &ifpos, &defpos, &guard_name, &endifpos);

    /* If this file has a guard name that we've seen before, skip whole file */
    if (found_guard && guard_name) {
        if (strset_contains(&ctx->guard_names, guard_name)) {
            if (ctx->verbose) fprintf(stderr, "skip guarded header (guard seen): %s (%s)\n", current_file, guard_name);
            free(text);
            free(guard_name);
            return;
        } else {
            strset_add(&ctx->guard_names, guard_name);
        }
    }

    /* Write marker */
    write_marker(ctx->outf, "BEGIN FILE: %s", current_file);

    /* If file had header guard, strip the guard wrappers to avoid nested guards in final result */
    char *to_output = text;
    int stripper_alloced = 0;
    if (found_guard) {
        char *stripped = strip_header_guard(text);
        if (stripped) {
            to_output = stripped;
            stripper_alloced = 1;
        }
    }

    /* Now process file line by line; for each #include decide whether to inline or keep */
    const char *p = to_output;
    char linebuf[8192];
    while (*p) {
        /* read one line */
        const char *nl = strchr(p, '\n');
        size_t linelen;
        if (nl) linelen = (size_t)(nl - p);
        else linelen = strlen(p);
        if (linelen >= sizeof(linebuf)-1) linelen = sizeof(linebuf)-2;
        memcpy(linebuf, p, linelen);
        linebuf[linelen] = '\0';
        /* parse include */
        int is_quoted = 0;
        char *incname = NULL;
        int inc_type = parse_include_line(linebuf, &is_quoted, &incname);
        if (inc_type > 0) {
            /* Decide whether to inline */
            int inline_this = 0;
            if (is_quoted) inline_this = 1;
            else inline_this = ctx->inline_system; /* only if -s */
            if (inline_this) {
                char *found = locate_include(ctx, incname, is_quoted, current_file);
                if (found) {
                    /* if the found file already included, skip the include entirely (do not output include) */
                    if (strset_contains(&ctx->included_files, found)) {
                        if (ctx->verbose) fprintf(stderr, "Skipping already-included file: %s (from %s)\n", found, current_file);
                        /* do nothing (drop the include line) */
                    } else {
                        /* Inline by recursively processing found */
                        process_file(ctx, found);
                    }
                    free(found);
                } else {
                    /* Not found -> keep the include line as-is to allow system compiler to handle */
                    fprintf(ctx->outf, "%s\n", linebuf);
                }
            } else {
                /* not inlining: keep line */
                fprintf(ctx->outf, "%s\n", linebuf);
            }
            free(incname);
        } else {
            /* normal line: output as-is */
            fprintf(ctx->outf, "%s\n", linebuf);
        }
        if (!nl) break;
        p = nl + 1;
    }

    /* close marker */
    write_marker(ctx->outf, "END FILE: %s", current_file);

    if (stripper_alloced) free(to_output);
    free(text);
    if (found_guard && guard_name) free(guard_name);
}

/* ------------------- CLI and main ------------------- */

static void print_usage(const char *prog) {
    fprintf(stderr,
        "Usage: %s [-o output.c] [-I include_dir]... [-s] [-v] entry.c\n"
        "  -o FILE     write output to FILE (default stdout)\n"
        "  -I DIR      add include search directory\n"
        "  -s          also attempt to inline system includes <...>\n"
        "  -v          verbose\n",
        prog);
}

int main(int argc, char **argv) {
    if (argc < 2) { print_usage(argv[0]); return 1; }
    ctx_t ctx;
    ctx_init(&ctx);

    char *outpath = NULL;
    char *entry = NULL;
    for (int i=1;i<argc;i++) {
        if (strcmp(argv[i], "-o") == 0) {
            if (i+1 >= argc) die("-o requires argument");
            outpath = argv[++i];
        } else if (strcmp(argv[i], "-I") == 0) {
            if (i+1 >= argc) die("-I requires argument");
            ctx.include_paths = realloc(ctx.include_paths, (ctx.include_paths_n+1) * sizeof(char*));
            ctx.include_paths[ctx.include_paths_n++] = xstrdup(argv[++i]);
        } else if (strcmp(argv[i], "-s") == 0) {
            ctx.inline_system = 1;
        } else if (strcmp(argv[i], "-v") == 0) {
            ctx.verbose = 1;
        } else if (argv[i][0] == '-') {
            die("unknown option: %s", argv[i]);
        } else {
            if (entry) die("multiple entry files specified");
            entry = argv[i];
        }
    }
    if (!entry) { print_usage(argv[0]); return 1; }

    if (outpath) {
        ctx.outf = fopen(outpath, "wb");
        if (!ctx.outf) die("cannot open output %s: %s", outpath, strerror(errno));
    } else {
        ctx.outf = stdout;
    }

    /* canonicalize entry path */
    char *entry_can = canonicalize(entry);
    if (!entry_can) die("entry file not found: %s", entry);

    /* start processing */
    write_marker(ctx.outf, "AMALGAMATED OUTPUT START (entry: %s)", entry_can);
    process_file(&ctx, entry_can);
    write_marker(ctx.outf, "AMALGAMATED OUTPUT END (entry: %s)", entry_can);

    if (ctx.outf != stdout) fclose(ctx.outf);

    free(entry_can);
    ctx_free(&ctx);
    return 0;
}

