#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#define MAX_PATH 4096
#define MAX_LINE 8192
#define MAX_FILENAME 1024

/* --- Linked-list node types --- */

typedef struct DefineNode {
    char key[256];
    char value[256];
    struct DefineNode *next;
} DefineNode;

typedef struct PathNode {
    char path[MAX_PATH];
    struct PathNode *next;
} PathNode;

typedef struct HistoryNode {
    char path[MAX_PATH];
    struct HistoryNode *next;
} HistoryNode;

/* --- Amalgamator --- */

typedef struct {
    PathNode *paths;
    DefineNode *defines;
    HistoryNode *history;

    bool verbose;
    bool check_system;
} Amalgamator;

/* --- Utility Functions --- */

void trim(char *s) {
    if (!s) return;
    // remove leading whitespace
    char *p = s;
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
    if (p != s) memmove(s, p, strlen(p) + 1);

    // remove trailing whitespace
    size_t len = strlen(s);
    while (len > 0 && (s[len - 1] == ' ' || s[len - 1] == '\t' || s[len - 1] == '\r' || s[len - 1] == '\n')) {
        s[--len] = '\0';
    }
}

bool starts_with(const char *s, const char *prefix) {
    if (!s || !prefix) return false;
    size_t ps = strlen(prefix);
    size_t ss = strlen(s);
    if (ss < ps) return false;
    return strncmp(s, prefix, ps) == 0;
}

void get_parent_dir(const char *path, char *output, size_t out_size) {
    if (!path || !output || out_size == 0) return;
    char temp[MAX_PATH];
    temp[0] = '\0';
    strncpy(temp, path, sizeof(temp) - 1);
    temp[sizeof(temp) - 1] = '\0';

    char *last_slash = strrchr(temp, '/');
#ifdef _WIN32
    if (!last_slash) last_slash = strrchr(temp, '\\');
#endif
    if (last_slash) {
        *last_slash = '\0';
        strncpy(output, temp, out_size - 1);
        output[out_size - 1] = '\0';
    } else {
        strncpy(output, ".", out_size - 1);
        output[out_size - 1] = '\0';
    }
}

/* --- Linked-list helpers --- */

bool add_search_path(Amalgamator *am, const char *path) {
    if (!am || !path) return false;
    PathNode *node = (PathNode *)malloc(sizeof(PathNode));
    if (!node) return false;
    strncpy(node->path, path, MAX_PATH - 1);
    node->path[MAX_PATH - 1] = '\0';
    node->next = am->paths;
    am->paths = node;
    return true;
}

bool add_define(Amalgamator *am, const char *key, const char *value) {
    if (!am || !key) return false;
    DefineNode *node = (DefineNode *)malloc(sizeof(DefineNode));
    if (!node) return false;
    strncpy(node->key, key, sizeof(node->key) - 1);
    node->key[sizeof(node->key) - 1] = '\0';
    if (value) strncpy(node->value, value, sizeof(node->value) - 1);
    else node->value[0] = '\0';
    node->value[sizeof(node->value) - 1] = '\0';
    node->next = am->defines;
    am->defines = node;
    return true;
}

bool add_history(Amalgamator *am, const char *path) {
    if (!am || !path) return false;
    HistoryNode *node = (HistoryNode *)malloc(sizeof(HistoryNode));
    if (!node) return false;
    strncpy(node->path, path, MAX_PATH - 1);
    node->path[MAX_PATH - 1] = '\0';
    node->next = am->history;
    am->history = node;
    return true;
}

bool is_already_included(Amalgamator *am, const char *path) {
    if (!am || !path) return false;
    for (HistoryNode *h = am->history; h; h = h->next) {
        if (strcmp(h->path, path) == 0) return true;
    }
    return false;
}

void free_paths(Amalgamator *am) {
    if (!am) return;
    PathNode *p = am->paths;
    while (p) {
        PathNode *next = p->next;
        free(p);
        p = next;
    }
    am->paths = NULL;
}

void free_defines(Amalgamator *am) {
    if (!am) return;
    DefineNode *d = am->defines;
    while (d) {
        DefineNode *next = d->next;
        free(d);
        d = next;
    }
    am->defines = NULL;
}

void free_history(Amalgamator *am) {
    if (!am) return;
    HistoryNode *h = am->history;
    while (h) {
        HistoryNode *next = h->next;
        free(h);
        h = next;
    }
    am->history = NULL;
}

/* --- Core Logic --- */

FILE* find_include_file(Amalgamator *am, const char *current_dir, const char *filename, char *found_path, size_t found_path_size) {
    if (!filename || !found_path || found_path_size == 0) return NULL;

    char try_path[MAX_PATH];

    // 1. Check relative to current file
    if (current_dir && current_dir[0] != '\0') {
        int n = snprintf(try_path, sizeof(try_path), "%s/%s", current_dir, filename);
        if (n > 0 && (size_t)n < sizeof(try_path)) {
            FILE *f = fopen(try_path, "r");
            if (f) {
                strncpy(found_path, try_path, found_path_size - 1);
                found_path[found_path_size - 1] = '\0';
                return f;
            }
        }
    }

    // 2. Check search paths (iterate linked list)
    for (PathNode *p = am ? am->paths : NULL; p; p = p->next) {
        int n = snprintf(try_path, sizeof(try_path), "%s/%s", p->path, filename);
        if (n > 0 && (size_t)n < sizeof(try_path)) {
            FILE *f = fopen(try_path, "r");
            if (f) {
                strncpy(found_path, try_path, found_path_size - 1);
                found_path[found_path_size - 1] = '\0';
                return f;
            }
        }
    }

    return NULL;
}

bool process_file(Amalgamator *am, const char *file_path, FILE *out_stream, int level) {
    if (!am || !file_path || !out_stream) return false;

    FILE *in = fopen(file_path, "r");
    if (!in) {
        fprintf(stderr, "Error: Could not open %s\n", file_path);
        return false;
    }

    if (am->verbose) {
        for (int i = 0; i < level * 2; ++i) putchar(' ');
        printf("-> Inlining: %s\n", file_path);
    }

    char line[MAX_LINE];
    char current_dir[MAX_PATH];
    get_parent_dir(file_path, current_dir, sizeof(current_dir));

    while (fgets(line, sizeof(line), in)) {
        char trimmed[MAX_LINE];
        strncpy(trimmed, line, sizeof(trimmed) - 1);
        trimmed[sizeof(trimmed) - 1] = '\0';
        trim(trimmed);

        if (starts_with(trimmed, "//") || strlen(trimmed) == 0) continue;

        if (starts_with(trimmed, "#include")) {
            char filename[MAX_FILENAME];
            filename[0] = '\0';
            char *start = NULL;
            char *end = NULL;

            if ((start = strchr(line, '\"')) && (end = strrchr(line, '\"')) && start != end) {
                size_t len = (size_t)(end - start - 1);
                if (len >= sizeof(filename)) len = sizeof(filename) - 1;
                strncpy(filename, start + 1, len);
                filename[len] = '\0';
            } else if (am->check_system && (start = strchr(line, '<')) && (end = strrchr(line, '>')) && start != end) {
                size_t len = (size_t)(end - start - 1);
                if (len >= sizeof(filename)) len = sizeof(filename) - 1;
                strncpy(filename, start + 1, len);
                filename[len] = '\0';
            }

            if (filename[0] != '\0') {
                char found_path[MAX_PATH];
                FILE *inc_f = find_include_file(am, current_dir, filename, found_path, sizeof(found_path));
                if (inc_f) {
                    fclose(inc_f);
                    if (!is_already_included(am, found_path)) {
                        if (!add_history(am, found_path)) {
                            fprintf(stderr, "Warning: failed to record include history for %s\n", found_path);
                        }
                        fprintf(out_stream, "\n/* Begin: %s */\n", filename);
                        bool ok = process_file(am, found_path, out_stream, level + 1);
                        fprintf(out_stream, "/* End: %s */\n\n", filename);
                        if (!ok) {
                            fprintf(stderr, "Warning: failed to inline %s completely\n", found_path);
                        }
                        continue;
                    } else {
                        // already included: skip
                        continue;
                    }
                } else {
                    if (am->verbose) {
                        for (int i = 0; i < level * 2; ++i) putchar(' ');
                        printf("  (include not found: %s)\n", filename);
                    }
                }
            }
        }

        fputs(line, out_stream);
    }

    fclose(in);
    return true;
}

/* --- Cleanup --- */

void cleanup_amalgamator(Amalgamator *am) {
    if (!am) return;
    free_paths(am);
    free_defines(am);
    free_history(am);
}

/* --- Main --- */

int main(int argc, char *argv[]) {
    Amalgamator am;
    memset(&am, 0, sizeof(am));

    char *input_path = NULL;
    char *output_path = NULL;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-i") == 0) {
            if (i + 1 < argc) {
                if (!add_search_path(&am, argv[++i])) {
                    fprintf(stderr, "Warning: failed to add search path %s\n", argv[i]);
                }
            } else {
                fprintf(stderr, "Error: -i requires a directory argument\n");
                return 1;
            }
        } else if (strcmp(argv[i], "-v") == 0) {
            am.verbose = true;
        } else if (strcmp(argv[i], "-s") == 0) {
            am.check_system = true;
        } else if (argv[i][0] != '-') {
            if (!input_path) input_path = argv[i];
            else if (!output_path) output_path = argv[i];
        } else {
            fprintf(stderr, "Warning: unknown option %s\n", argv[i]);
        }
    }

    if (!input_path || !output_path) {
        fprintf(stderr, "Usage: %s <input> <output> [-i dir] [-v] [-s]\n", argv[0]);
        cleanup_amalgamator(&am);
        return 1;
    }

    FILE *out = fopen(output_path, "w");
    if (!out) {
        perror("Failed to open output file");
        cleanup_amalgamator(&am);
        return 1;
    }

    if (am.verbose) printf("Amalgamating: %s -> %s\n", input_path, output_path);
    bool success = process_file(&am, input_path, out, 0);

    fclose(out);
    cleanup_amalgamator(&am);

    if (success) {
        if (am.verbose) printf("Complete.\n");
        return 0;
    } else {
        fprintf(stderr, "Amalgamation failed.\n");
        return 1;
    }
}

