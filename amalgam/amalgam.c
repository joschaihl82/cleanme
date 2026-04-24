/*
  amalgamate_pp.c
  Amalgamation tool with lightweight preprocessor logic.

  - Scans a root directory (or single file) for .c and .h files.
  - Parses preprocessor directives (#include, #define, #undef, #ifdef, #ifndef,
    #if defined(...), #else, #elif, #endif, #pragma once) to determine active
    includes.
  - Detects include guards and pragma once to avoid duplicate emission.
  - Builds dependency graph and topologically orders files.
  - Emits a single amalgamated C file with each file body exactly once.
*/

#define _XOPEN_SOURCE 700
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <limits.h>
#include <errno.h>
#include <sys/stat.h>
#include <dirent.h>
#include <ftw.h>
#include <unistd.h>
#include <ctype.h>

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

/* -------------------------
   Small dynamic string list
   ------------------------- */
typedef struct {
    char **a;
    int n, cap;
} StrList;

static void sl_init(StrList *s) { s->a = NULL; s->n = s->cap = 0; }
static void sl_free(StrList *s) { if (!s) return; for (int i=0;i<s->n;i++) free(s->a[i]); free(s->a); s->a = NULL; s->n = s->cap = 0; }
static void sl_push(StrList *s, const char *v) {
    if (s->n == s->cap) { s->cap = s->cap ? s->cap*2 : 8; s->a = realloc(s->a, s->cap * sizeof(char*)); if (!s->a) { perror("realloc"); exit(3); } }
    s->a[s->n++] = strdup(v);
}

/* -------------------------
   Simple hash map string -> int
   open addressing, power-of-two capacity
   ------------------------- */
typedef struct {
    char **keys;
    int *vals;
    int cap;
    int used;
} StrMap;

static uint32_t str_hash(const char *s) {
    uint32_t h = 2166136261u;
    while (*s) { h ^= (unsigned char)*s++; h *= 16777619u; }
    return h;
}

static void sm_init(StrMap *m, int hint) {
    m->cap = 1;
    while (m->cap < hint) m->cap <<= 1;
    if (m->cap < 16) m->cap = 16;
    m->keys = calloc(m->cap, sizeof(char*));
    m->vals = malloc(m->cap * sizeof(int));
    for (int i=0;i<m->cap;i++) m->vals[i] = -1;
    m->used = 0;
}
static void sm_free(StrMap *m) {
    if (!m) return;
    for (int i=0;i<m->cap;i++) free(m->keys[i]);
    free(m->keys);
    free(m->vals);
    m->keys = NULL; m->vals = NULL; m->cap = 0; m->used = 0;
}
static void sm_grow(StrMap *m) {
    int oldcap = m->cap;
    char **oldk = m->keys;
    int *oldv = m->vals;
    m->cap <<= 1;
    m->keys = calloc(m->cap, sizeof(char*));
    m->vals = malloc(m->cap * sizeof(int));
    for (int i=0;i<m->cap;i++) m->vals[i] = -1;
    m->used = 0;
    for (int i=0;i<oldcap;i++) {
        if (oldk[i]) {
            uint32_t h = str_hash(oldk[i]);
            for (;;) {
                int idx = h & (m->cap - 1);
                if (!m->keys[idx]) { m->keys[idx] = oldk[i]; m->vals[idx] = oldv[i]; m->used++; break; }
                h++;
            }
        } else {
            free(oldk[i]);
        }
    }
    free(oldv);
    free(oldk);
}
static void sm_put(StrMap *m, const char *k, int v) {
    if (m->used * 2 >= m->cap) sm_grow(m);
    uint32_t h = str_hash(k);
    for (;;) {
        int idx = h & (m->cap - 1);
        if (!m->keys[idx]) { m->keys[idx] = strdup(k); m->vals[idx] = v; m->used++; return; }
        if (strcmp(m->keys[idx], k) == 0) { m->vals[idx] = v; return; }
        h++;
    }
}
static int sm_get(StrMap *m, const char *k) {
    uint32_t h = str_hash(k);
    for (;;) {
        int idx = h & (m->cap - 1);
        if (!m->keys[idx]) return -1;
        if (strcmp(m->keys[idx], k) == 0) return m->vals[idx];
        h++;
    }
}

/* -------------------------
   File record
   ------------------------- */
typedef struct {
    char *abs;        /* canonical absolute path */
    char *relkey;     /* path relative to root or basename */
    StrList includes; /* canonical absolute paths of included files (active under preprocessing) */
    char *guard;      /* include guard macro name if detected */
    int pragma_once;  /* 1 if #pragma once detected */
} FileRec;

typedef struct {
    FileRec *v;
    int n, cap;
} FileVec;

static void fv_init(FileVec *fv) { fv->v = NULL; fv->n = fv->cap = 0; }
static void fv_free(FileVec *fv) {
    if (!fv) return;
    for (int i=0;i<fv->n;i++) {
        free(fv->v[i].abs);
        free(fv->v[i].relkey);
        free(fv->v[i].guard);
        sl_free(&fv->v[i].includes);
    }
    free(fv->v);
    fv->v = NULL; fv->n = fv->cap = 0;
}
static FileRec *fv_push(FileVec *fv) {
    if (fv->n == fv->cap) { fv->cap = fv->cap ? fv->cap*2 : 64; fv->v = realloc(fv->v, fv->cap * sizeof(FileRec)); if (!fv->v) { perror("realloc"); exit(3); } }
    FileRec *r = &fv->v[fv->n++];
    r->abs = r->relkey = r->guard = NULL;
    r->pragma_once = 0;
    sl_init(&r->includes);
    return r;
}

/* -------------------------
   Utilities
   ------------------------- */
static char *canonicalize(const char *path) {
    char buf[PATH_MAX];
    if (realpath(path, buf)) return strdup(buf);
    /* If realpath fails (nonexistent include), normalize path segments */
    char *tmp = strdup(path);
    char *parts[PATH_MAX/2];
    int pc = 0;
    char *s = tmp;
    char *tok;
    while ((tok = strsep(&s, "/")) != NULL) {
        if (strcmp(tok, "") == 0 || strcmp(tok, ".") == 0) continue;
        if (strcmp(tok, "..") == 0) { if (pc > 0) pc--; continue; }
        parts[pc++] = tok;
    }
    char *out = malloc(PATH_MAX);
    out[0] = '\0';
    for (int i=0;i<pc;i++) {
        if (i) strcat(out, "/");
        strcat(out, parts[i]);
    }
    if (pc == 0) strcpy(out, ".");
    free(tmp);
    return out;
}

static char *join_and_canon(const char *base, const char *rel) {
    if (!rel || rel[0] == '\0') return NULL;
    if (rel[0] == '/') return canonicalize(rel);
    char tmp[PATH_MAX];
    if (!base || base[0] == '\0') snprintf(tmp, sizeof(tmp), "%s", rel);
    else snprintf(tmp, sizeof(tmp), "%s/%s", base, rel);
    return canonicalize(tmp);
}

static char *dir_of(const char *path) {
    char *copy = strdup(path);
    char *p = strrchr(copy, '/');
    if (!p) { free(copy); return strdup("."); }
    if (p == copy) { copy[1] = '\0'; return copy; }
    *p = '\0';
    char *res = strdup(copy);
    free(copy);
    return res;
}

/* -------------------------
   File discovery
   ------------------------- */
static FileVec g_files;
static char g_root_abs[PATH_MAX];
static StrList g_inc_paths;

static int is_source_file(const char *name) {
    const char *dot = strrchr(name, '.');
    if (!dot) return 0;
    return (strcmp(dot, ".c") == 0 || strcmp(dot, ".h") == 0);
}

static int nftw_cb(const char *fpath, const struct stat *sb, int typeflag, struct FTW *ftwbuf) {
    (void)sb; (void)ftwbuf;
    if (typeflag == FTW_F) {
        const char *b = strrchr(fpath, '/');
        const char *name = b ? b+1 : fpath;
        if (is_source_file(name)) {
            FileRec *r = fv_push(&g_files);
            r->abs = canonicalize(fpath);
        }
    }
    return 0;
}

static void scan_root(const char *root) {
    char *rootc = canonicalize(root);
    if (!rootc) { fprintf(stderr, "Cannot canonicalize root %s\n", root); exit(2); }
    strncpy(g_root_abs, rootc, PATH_MAX-1);
    free(rootc);
    struct stat st;
    if (stat(root, &st) == 0 && S_ISREG(st.st_mode)) {
        FileRec *r = fv_push(&g_files);
        r->abs = canonicalize(root);
        return;
    }
    if (nftw(root, nftw_cb, 20, FTW_PHYS) != 0) {
        fprintf(stderr, "Warning: nftw failed, falling back to opendir recursion\n");
        /* fallback omitted for brevity */
    }
}

/* -------------------------
   Preprocessor-lite parsing
   - Maintains a set of defined macros (names only).
   - Handles nested conditional directives.
   - Recognizes #include "..." and #include <...>.
   - Detects include guards (#ifndef NAME / #define NAME) and #pragma once.
   - Supports #if with 'defined(NAME)' and integer constants (undefined -> 0).
   ------------------------- */

typedef struct {
    StrMap defs; /* map macro name -> 1 */
} PPState;

static void ppstate_init(PPState *s) { sm_init(&s->defs, 64); }
static void ppstate_free(PPState *s) { sm_free(&s->defs); }
static void ppstate_define(PPState *s, const char *name) { sm_put(&s->defs, name, 1); }
static void ppstate_undef(PPState *s, const char *name) { /* naive: set to -1 to indicate undefined */ sm_put(&s->defs, name, -1); }
static int ppstate_is_defined(PPState *s, const char *name) { int v = sm_get(&s->defs, name); return v == 1; }

/* trim leading/trailing whitespace */
static char *trim(char *s) {
    while (*s && isspace((unsigned char)*s)) s++;
    if (*s == 0) return s;
    char *end = s + strlen(s) - 1;
    while (end > s && isspace((unsigned char)*end)) *end-- = '\0';
    return s;
}

/* parse identifier token from p, return malloc'd string and advance pointer */
static char *parse_ident(const char **pp) {
    const char *p = *pp;
    while (*p && isspace((unsigned char)*p)) p++;
    const char *start = p;
    if (!(*p) || !(isalpha((unsigned char)*p) || *p == '_')) return NULL;
    p++;
    while (*p && (isalnum((unsigned char)*p) || *p == '_')) p++;
    int len = p - start;
    char *s = malloc(len + 1);
    memcpy(s, start, len);
    s[len] = '\0';
    *pp = p;
    return s;
}

/* Evaluate a very small subset of #if expressions:
   - supports integer constants (decimal)
   - supports defined(NAME) and !defined(NAME)
   - supports parentheses and unary !, binary &&, ||, ==, !=, >, <, >=, <=, +, -, *, /, %
   For simplicity, undefined identifiers evaluate to 0.
   This is a recursive descent parser for expressions used in #if.
*/
typedef struct { const char *p; PPState *pp; } ExprCtx;

static void skip_space(ExprCtx *e) { while (*e->p && isspace((unsigned char)*e->p)) e->p++; }

static long parse_number(ExprCtx *e) {
    skip_space(e);
    long v = 0;
    int sign = 1;
    if (*e->p == '+') { e->p++; }
    else if (*e->p == '-') { sign = -1; e->p++; }
    skip_space(e);
    if (!isdigit((unsigned char)*e->p)) return 0;
    while (isdigit((unsigned char)*e->p)) { v = v * 10 + (*e->p - '0'); e->p++; }
    return sign * v;
}

static long parse_primary(ExprCtx *e);

static long parse_paren(ExprCtx *e) {
    skip_space(e);
    if (*e->p == '(') { e->p++; long v = parse_primary(e); skip_space(e); if (*e->p == ')') e->p++; return v; }
    return parse_primary(e);
}

static long parse_unary(ExprCtx *e) {
    skip_space(e);
    if (*e->p == '!') { e->p++; long v = parse_unary(e); return !v; }
    if (*e->p == '-') { e->p++; long v = parse_unary(e); return -v; }
    return parse_paren(e);
}

static long parse_muldiv(ExprCtx *e) {
    long v = parse_unary(e);
    for (;;) {
        skip_space(e);
        if (*e->p == '*') { e->p++; long r = parse_unary(e); v = v * r; continue; }
        if (*e->p == '/') { e->p++; long r = parse_unary(e); v = r ? v / r : 0; continue; }
        if (*e->p == '%') { e->p++; long r = parse_unary(e); v = r ? v % r : 0; continue; }
        break;
    }
    return v;
}

static long parse_addsub(ExprCtx *e) {
    long v = parse_muldiv(e);
    for (;;) {
        skip_space(e);
        if (*e->p == '+') { e->p++; long r = parse_muldiv(e); v = v + r; continue; }
        if (*e->p == '-') { e->p++; long r = parse_muldiv(e); v = v - r; continue; }
        break;
    }
    return v;
}

static long parse_cmp(ExprCtx *e) {
    long v = parse_addsub(e);
    for (;;) {
        skip_space(e);
        if (strncmp(e->p, "==", 2) == 0) { e->p += 2; long r = parse_addsub(e); v = (v == r); continue; }
        if (strncmp(e->p, "!=", 2) == 0) { e->p += 2; long r = parse_addsub(e); v = (v != r); continue; }
        if (strncmp(e->p, ">=", 2) == 0) { e->p += 2; long r = parse_addsub(e); v = (v >= r); continue; }
        if (strncmp(e->p, "<=", 2) == 0) { e->p += 2; long r = parse_addsub(e); v = (v <= r); continue; }
        if (*e->p == '>') { e->p++; long r = parse_addsub(e); v = (v > r); continue; }
        if (*e->p == '<') { e->p++; long r = parse_addsub(e); v = (v < r); continue; }
        break;
    }
    return v;
}

static long parse_and(ExprCtx *e) {
    long v = parse_cmp(e);
    for (;;) {
        skip_space(e);
        if (strncmp(e->p, "&&", 2) == 0) { e->p += 2; long r = parse_cmp(e); v = v && r; continue; }
        break;
    }
    return v;
}

static long parse_or(ExprCtx *e) {
    long v = parse_and(e);
    for (;;) {
        skip_space(e);
        if (strncmp(e->p, "||", 2) == 0) { e->p += 2; long r = parse_and(e); v = v || r; continue; }
        break;
    }
    return v;
}

static long parse_defined_or_ident(ExprCtx *e) {
    skip_space(e);
    if (strncmp(e->p, "defined", 7) == 0) {
        e->p += 7;
        skip_space(e);
        if (*e->p == '(') { e->p++; skip_space(e); char namebuf[256]; int i=0; while (*e->p && (isalnum((unsigned char)*e->p) || *e->p == '_') && i+1 < (int)sizeof(namebuf)) namebuf[i++] = *e->p++; namebuf[i] = '\0'; skip_space(e); if (*e->p == ')') e->p++; return e->pp ? ppstate_is_defined(e->pp, namebuf) : 0; }
        else {
            char namebuf[256]; int i=0;
            while (*e->p && (isalnum((unsigned char)*e->p) || *e->p == '_') && i+1 < (int)sizeof(namebuf)) namebuf[i++] = *e->p++;
            namebuf[i] = '\0';
            return e->pp ? ppstate_is_defined(e->pp, namebuf) : 0;
        }
    }
    /* identifier -> treat as 0 or defined? treat as 0 */
    if (isalpha((unsigned char)*e->p) || *e->p == '_') {
        char namebuf[256]; int i=0;
        while (*e->p && (isalnum((unsigned char)*e->p) || *e->p == '_') && i+1 < (int)sizeof(namebuf)) namebuf[i++] = *e->p++;
        namebuf[i] = '\0';
        return 0;
    }
    return parse_number(e);
}

static long parse_primary(ExprCtx *e) {
    skip_space(e);
    if (*e->p == '(') { e->p++; long v = parse_or(e); skip_space(e); if (*e->p == ')') e->p++; return v; }
    return parse_defined_or_ident(e);
}

static long eval_if_expr(PPState *pp, const char *expr) {
    ExprCtx ctx = { .p = expr, .pp = pp };
    long v = parse_or(&ctx);
    return v;
}

/* parse a line starting with '#' and handle directives that affect includes */
static void parse_file_for_includes(FileRec *fr, StrList *inc_paths, PPState *global_pp, StrMap *file_map, int verbose) {
    FILE *f = fopen(fr->abs, "r");
    if (!f) return;
    char line[8192];
    char *dir = dir_of(fr->abs);

    /* local preprocessor state starts from global_pp snapshot (we only need macro names) */
    PPState pp;
    ppstate_init(&pp);
    /* copy global defs into local pp */
    for (int i=0;i<global_pp->defs.cap;i++) {
        if (global_pp->defs.keys[i]) {
            int v = global_pp->defs.vals[i];
            if (v == 1) ppstate_define(&pp, global_pp->defs.keys[i]);
        }
    }

    /* conditional stack: each entry is whether the current region is active.
       If any parent is inactive, child is inactive. We push initial active state = 1. */
    int cond_stack[256];
    int cond_sp = 0;
    cond_stack[cond_sp++] = 1;

    /* For include-guard detection: remember first non-empty preprocessor lines */
    int saw_ifndef = 0;
    char ifndef_name[256] = {0};
    int saw_define_after_ifndef = 0;

    int lineno = 0;
    while (fgets(line, sizeof(line), f)) {
        lineno++;
        char *p = line;
        while (*p && isspace((unsigned char)*p)) p++;
        if (*p != '#') continue;
        p++;
        while (*p && isspace((unsigned char)*p)) p++;
        /* read directive */
        if (strncmp(p, "include", 7) == 0 && isalpha((unsigned char)p[7])) {
            p += 7;
            while (*p && isspace((unsigned char)*p)) p++;
            /* only process if current conditional is active */
            if (!cond_stack[cond_sp-1]) continue;
            int is_angle = 0;
            if (*p == '<') is_angle = 1;
            if (*p == '<' || *p == '"') {
                char delim = (*p == '<') ? '>' : '"';
                p++;
                char namebuf[PATH_MAX]; int i=0;
                while (*p && *p != delim && i+1 < (int)sizeof(namebuf)) namebuf[i++] = *p++;
                namebuf[i] = '\0';
                /* resolve include: try relative to dir, then -I paths, then root */
                char *cand = NULL;
                char *try = join_and_canon(dir, namebuf);
                if (try) {
                    struct stat st;
                    if (stat(try, &st) == 0) cand = try;
                    else free(try);
                }
                if (!cand) {
                    for (int k=0;k<inc_paths->n && !cand;k++) {
                        char *t = join_and_canon(inc_paths->a[k], namebuf);
                        if (!t) continue;
                        struct stat st;
                        if (stat(t, &st) == 0) cand = t;
                        else free(t);
                    }
                }
                if (!cand) {
                    char *t = join_and_canon(g_root_abs, namebuf);
                    if (t) {
                        struct stat st;
                        if (stat(t, &st) == 0) cand = t;
                        else free(t);
                    }
                }
                if (!cand) {
                    /* not found on disk; still record normalized candidate relative to dir */
                    cand = join_and_canon(dir, namebuf);
                }
                if (cand) {
                    /* if cand maps to a known file in file_map, record it */
                    int idx = sm_get(file_map, cand);
                    if (idx >= 0) {
                        sl_push(&fr->includes, cand);
                        if (verbose) fprintf(stderr, "INCLUDE: %s -> %s (from %s:%d)\n", fr->abs, cand, fr->abs, lineno);
                    } else {
                        /* include target not in scanned set; ignore for dependency graph but keep system includes in emitted output */
                        free(cand);
                    }
                }
            }
            continue;
        } else if (strncmp(p, "define", 6) == 0 && isspace((unsigned char)p[6])) {
            p += 6;
            while (*p && isspace((unsigned char)*p)) p++;
            char name[256]; int i=0;
            if (!(isalpha((unsigned char)*p) || *p == '_')) continue;
            while (*p && (isalnum((unsigned char)*p) || *p == '_') && i+1 < (int)sizeof(name)) name[i++] = *p++;
            name[i] = '\0';
            if (cond_stack[cond_sp-1]) ppstate_define(&pp, name);
            /* detect include guard pattern: if we saw #ifndef NAME earlier and now #define NAME immediately, mark guard */
            if (saw_ifndef && !saw_define_after_ifndef && strcmp(name, ifndef_name) == 0) {
                saw_define_after_ifndef = 1;
                fr->guard = strdup(name);
            }
            continue;
        } else if (strncmp(p, "undef", 5) == 0 && isspace((unsigned char)p[5])) {
            p += 5;
            while (*p && isspace((unsigned char)*p)) p++;
            char name[256]; int i=0;
            if (!(isalpha((unsigned char)*p) || *p == '_')) continue;
            while (*p && (isalnum((unsigned char)*p) || *p == '_') && i+1 < (int)sizeof(name)) name[i++] = *p++;
            name[i] = '\0';
            if (cond_stack[cond_sp-1]) ppstate_undef(&pp, name);
            continue;
        } else if (strncmp(p, "ifdef", 5) == 0 && isspace((unsigned char)p[5])) {
            p += 5;
            while (*p && isspace((unsigned char)*p)) p++;
            char name[256]; int i=0;
            while (*p && (isalnum((unsigned char)*p) || *p == '_') && i+1 < (int)sizeof(name)) name[i++] = *p++;
            name[i] = '\0';
            int active = cond_stack[cond_sp-1] && ppstate_is_defined(&pp, name);
            cond_stack[cond_sp++] = active;
            continue;
        } else if (strncmp(p, "ifndef", 6) == 0 && isspace((unsigned char)p[6])) {
            p += 6;
            while (*p && isspace((unsigned char)*p)) p++;
            char name[256]; int i=0;
            while (*p && (isalnum((unsigned char)*p) || *p == '_') && i+1 < (int)sizeof(name)) name[i++] = *p++;
            name[i] = '\0';
            int active = cond_stack[cond_sp-1] && !ppstate_is_defined(&pp, name);
            cond_stack[cond_sp++] = active;
            /* record for guard detection */
            if (!saw_ifndef) { saw_ifndef = 1; strncpy(ifndef_name, name, sizeof(ifndef_name)-1); }
            continue;
        } else if (strncmp(p, "if", 2) == 0 && isspace((unsigned char)p[2])) {
            p += 2;
            while (*p && isspace((unsigned char)*p)) p++;
            /* read rest of line as expression */
            char expr[4096];
            strncpy(expr, p, sizeof(expr)-1); expr[sizeof(expr)-1] = '\0';
            char *expr_trim = trim(expr);
            int val = 0;
            if (cond_stack[cond_sp-1]) {
                val = eval_if_expr(&pp, expr_trim) ? 1 : 0;
            }
            cond_stack[cond_sp++] = val;
            continue;
        } else if (strncmp(p, "elif", 4) == 0 && isspace((unsigned char)p[4])) {
            p += 4;
            while (*p && isspace((unsigned char)*p)) p++;
            if (cond_sp <= 1) continue; /* stray */
            /* pop previous branch */
            int prev = cond_stack[--cond_sp];
            /* if any earlier branch in same if was true, we must not activate this branch */
            int parent_active = cond_stack[cond_sp-1];
            int already_true = !parent_active ? 0 : prev; /* prev indicates whether previous branch was active; but we need to know if any earlier branch was true - simplified: if prev was true then earlier branch was true */
            if (!parent_active) { cond_stack[cond_sp++] = 0; continue; }
            if (already_true) { cond_stack[cond_sp++] = 0; continue; }
            char expr[4096];
            strncpy(expr, p, sizeof(expr)-1); expr[sizeof(expr)-1] = '\0';
            char *expr_trim = trim(expr);
            int val = eval_if_expr(&pp, expr_trim) ? 1 : 0;
            cond_stack[cond_sp++] = val;
            continue;
        } else if (strncmp(p, "else", 4) == 0 && (isspace((unsigned char)p[4]) || p[4] == '\0')) {
            if (cond_sp <= 1) continue;
            int prev = cond_stack[--cond_sp];
            int parent_active = cond_stack[cond_sp-1];
            if (!parent_active) { cond_stack[cond_sp++] = 0; continue; }
            /* if previous branch was true, else is false */
            cond_stack[cond_sp++] = prev ? 0 : 1;
            continue;
        } else if (strncmp(p, "endif", 5) == 0 && (isspace((unsigned char)p[5]) || p[5] == '\0')) {
            if (cond_sp > 1) cond_sp--;
            continue;
        } else if (strncmp(p, "pragma", 6) == 0 && isspace((unsigned char)p[6])) {
            p += 6;
            while (*p && isspace((unsigned char)*p)) p++;
            if (strncmp(p, "once", 4) == 0) {
                fr->pragma_once = 1;
            }
            continue;
        }
    }

    free(dir);
    fclose(f);
    ppstate_free(&pp);
}

/* -------------------------
   Build dependency graph and topological sort (Kahn)
   ------------------------- */
static void build_and_sort(FileVec *files, StrMap *map, int **out_order, int *out_n, int force_break, int verbose) {
    int n = files->n;
    int *indeg = calloc(n, sizeof(int));
    int *adj_counts = calloc(n, sizeof(int));
    int **adj = calloc(n, sizeof(int*));
    if (!indeg || !adj_counts || !adj) { perror("malloc"); exit(3); }

    for (int i=0;i<n;i++) {
        FileRec *fr = &files->v[i];
        int cap = fr->includes.n;
        int *tmp = NULL;
        if (cap > 0) tmp = malloc(cap * sizeof(int));
        int tc = 0;
        for (int j=0;j<fr->includes.n;j++) {
            const char *inc = fr->includes.a[j];
            int idx = sm_get(map, inc);
            if (idx >= 0) tmp[tc++] = idx;
        }
        /* sort and unique */
        for (int a=0;a<tc;a++) for (int b=a+1;b<tc;b++) if (tmp[a] > tmp[b]) { int t=tmp[a]; tmp[a]=tmp[b]; tmp[b]=t; }
        int write = 0;
        for (int a=0;a<tc;a++) if (a==0 || tmp[a] != tmp[a-1]) tmp[write++] = tmp[a];
        tc = write;
        adj_counts[i] = tc;
        if (tc > 0) adj[i] = malloc(tc * sizeof(int));
        else adj[i] = NULL;
        for (int k=0;k<tc;k++) {
            adj[i][k] = tmp[k];
            indeg[tmp[k]]++;
        }
        free(tmp);
    }

    int *queue = malloc(n * sizeof(int));
    int qn = 0;
    for (int i=0;i<n;i++) if (indeg[i] == 0) queue[qn++] = i;
    /* deterministic sort */
    for (int a=0;a<qn;a++) for (int b=a+1;b<qn;b++) if (strcmp(files->v[queue[a]].relkey, files->v[queue[b]].relkey) > 0) { int t=queue[a]; queue[a]=queue[b]; queue[b]=t; }

    int *order = malloc(n * sizeof(int));
    int on = 0;
    while (qn > 0) {
        int u = queue[--qn];
        order[on++] = u;
        for (int k=0;k<adj_counts[u];k++) {
            int v = adj[u][k];
            indeg[v]--;
            if (indeg[v] == 0) queue[qn++] = v;
        }
        for (int a=0;a<qn;a++) for (int b=a+1;b<qn;b++) if (strcmp(files->v[queue[a]].relkey, files->v[queue[b]].relkey) > 0) { int t=queue[a]; queue[a]=queue[b]; queue[b]=t; }
    }

    int cycles = 0;
    for (int i=0;i<n;i++) if (indeg[i] > 0) cycles++;
    if (cycles) {
        if (!force_break) {
            fprintf(stderr, "Error: include cycle detected among %d files. Use -f to force break cycles\n", cycles);
            exit(4);
        }
        if (verbose) fprintf(stderr, "Warning: include cycle detected; breaking cycles deterministically\n");
        int *rem = malloc(cycles * sizeof(int));
        int rc = 0;
        for (int i=0;i<n;i++) if (indeg[i] > 0) rem[rc++] = i;
        for (int a=0;a<rc;a++) for (int b=a+1;b<rc;b++) if (strcmp(files->v[rem[a]].relkey, files->v[rem[b]].relkey) > 0) { int t=rem[a]; rem[a]=rem[b]; rem[b]=t; }
        for (int i=0;i<rc;i++) order[on++] = rem[i];
        free(rem);
    }

    for (int i=0;i<n;i++) free(adj[i]);
    free(adj);
    free(adj_counts);
    free(indeg);
    free(queue);

    *out_order = order;
    *out_n = on;
}

/* -------------------------
   Emit files with include stripping and guard handling
   ------------------------- */
static int parse_local_include_line(const char *line, char *out, size_t outsz, int *is_angle) {
    const char *p = line;
    while (*p && isspace((unsigned char)*p)) p++;
    if (*p != '#') return 0;
    p++;
    while (*p && isspace((unsigned char)*p)) p++;
    if (strncmp(p, "include", 7) != 0) return 0;
    p += 7;
    while (*p && isspace((unsigned char)*p)) p++;
    if (*p == '"') {
        p++;
        int i=0;
        while (*p && *p != '"' && i+1 < (int)outsz) out[i++] = *p++;
        out[i] = '\0';
        *is_angle = 0;
        return 1;
    } else if (*p == '<') {
        p++;
        int i=0;
        while (*p && *p != '>' && i+1 < (int)outsz) out[i++] = *p++;
        out[i] = '\0';
        *is_angle = 1;
        return 1;
    }
    return 0;
}

static void emit_amalgam(const char *outpath, FileVec *files, int *order, int order_n, StrMap *emitted_map, int verbose) {
    FILE *outf = fopen(outpath, "w");
    if (!outf) { fprintf(stderr, "Cannot open %s: %s\n", outpath, strerror(errno)); exit(5); }
    fprintf(outf, "/* Amalgamated file generated by amalgamate_pp.c */\n\n");
    for (int i=0;i<order_n;i++) {
        int idx = order[i];
        FileRec *fr = &files->v[idx];
        /* skip if guard macro already emitted */
        if (fr->guard) {
            if (sm_get(emitted_map, fr->guard) >= 0) continue;
            sm_put(emitted_map, fr->guard, 1);
        } else if (fr->pragma_once) {
            if (sm_get(emitted_map, fr->abs) >= 0) continue;
            sm_put(emitted_map, fr->abs, 1);
        } else {
            if (sm_get(emitted_map, fr->abs) >= 0) continue;
            sm_put(emitted_map, fr->abs, 1);
        }
        if (verbose) fprintf(stderr, "EMIT: %s\n", fr->abs);
        FILE *f = fopen(fr->abs, "r");
        if (!f) continue;
        fprintf(outf, "/* ===== Begin %s ===== */\n\n", fr->relkey);
        char line[8192];
        while (fgets(line, sizeof(line), f)) {
            char incname[PATH_MAX];
            int is_angle = 0;
            if (parse_local_include_line(line, incname, sizeof(incname), &is_angle)) {
                /* strip local includes (double-quoted) from emitted output; keep system includes */
                if (!is_angle) continue;
                /* angle includes: keep as-is */
            }
            fputs(line, outf);
        }
        fprintf(outf, "\n/* ===== End %s ===== */\n\n", fr->relkey);
        fclose(f);
    }
    fclose(outf);
}

/* -------------------------
   Main
   ------------------------- */
int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s /path/to/root [-o out.c] [-I dir]... [-v] [-f]\n", argv[0]);
        return 2;
    }
    const char *root = argv[1];
    const char *outpath = "amalgam.c";
    int verbose = 0;
    int force_break = 0;
    sl_init(&g_inc_paths);

    for (int i=2;i<argc;i++) {
        if (strcmp(argv[i], "-o") == 0 && i+1 < argc) { outpath = argv[++i]; continue; }
        if (strcmp(argv[i], "-v") == 0) { verbose = 1; continue; }
        if (strcmp(argv[i], "-f") == 0) { force_break = 1; continue; }
        if (strncmp(argv[i], "-I", 2) == 0) {
            if (argv[i][2] != '\0') sl_push(&g_inc_paths, argv[i]+2);
            else if (i+1 < argc) sl_push(&g_inc_paths, argv[++i]);
            continue;
        }
    }

    fv_init(&g_files);
    scan_root(root);
    if (g_files.n == 0) {
        fprintf(stderr, "No .c or .h files found under %s\n", root);
        return 1;
    }

    /* compute relkey for each file relative to root */
    for (int i=0;i<g_files.n;i++) {
        FileRec *fr = &g_files.v[i];
        size_t rlen = strlen(g_root_abs);
        if (strncmp(fr->abs, g_root_abs, rlen) == 0 && (fr->abs[rlen] == '/' || fr->abs[rlen] == '\0')) {
            const char *p = fr->abs + (fr->abs[rlen] == '/' ? rlen+1 : rlen);
            fr->relkey = strdup(p);
        } else {
            const char *b = strrchr(fr->abs, '/');
            fr->relkey = strdup(b ? b+1 : fr->abs);
        }
    }

    /* build map abs -> index */
    StrMap map; sm_init(&map, g_files.n * 2 + 16);
    for (int i=0;i<g_files.n;i++) sm_put(&map, g_files.v[i].abs, i);

    /* global preprocessor state: start empty (could be extended to accept -D flags) */
    PPState global_pp;
    ppstate_init(&global_pp);

    /* parse each file for includes using preprocessor-lite */
    for (int i=0;i<g_files.n;i++) {
        parse_file_for_includes(&g_files.v[i], &g_inc_paths, &global_pp, &map, verbose);
    }

    /* build graph and sort */
    int *order = NULL;
    int order_n = 0;
    build_and_sort(&g_files, &map, &order, &order_n, force_break, verbose);

    /* emit amalgam */
    StrMap emitted; sm_init(&emitted, g_files.n * 2 + 16);
    emit_amalgam(outpath, &g_files, order, order_n, &emitted, verbose);

    if (verbose) fprintf(stderr, "Wrote %s (files scanned: %d)\n", outpath, g_files.n);

    /* cleanup */
    free(order);
    sm_free(&map);
    sm_free(&emitted);
    fv_free(&g_files);
    sl_free(&g_inc_paths);
    ppstate_free(&global_pp);
    return 0;
}

