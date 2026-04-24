#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <curl/curl.h>
#include <time.h>

// --- Konfiguration ---
#define MAX_FILES 8                 
#define TABLE_SIZE 1000000          
#define MAX_LINE_LEN 256
#define INPUT_FORMAT "/tmp/socks5_%d"
#define OUTPUT_FILE  "/tmp/unique_socks5.txt"

// --- Globale Datenstrukturen ---

typedef struct Node {
    char *key; 
    struct Node *next;
} Node;

typedef struct {
    Node *table[TABLE_SIZE];
    long unique_count;
    long collisions;
} HashTable;

typedef struct {
    curl_off_t total_size;
    curl_off_t completed_size; 
    int current_file_index;
} ProgressData;


// --- Hash Set Hilfsfunktionen (unverändert) ---

unsigned int hash(const char *key) {
    unsigned long hash = 5381;
    int c;
    while ((c = *key++)) { hash = ((hash << 5) + hash) + c; }
    return hash % TABLE_SIZE;
}

void *safe_malloc(size_t size) {
    void *ptr = malloc(size);
    if (ptr == NULL) {
        fprintf(stderr, "Fataler Fehler: Speicherallokation von %zu Bytes fehlgeschlagen.\n", size);
        exit(EXIT_FAILURE);
    }
    return ptr;
}

char *trim_string(char *s) {
    if (s == NULL) return NULL;
    int len = strlen(s);
    while (len > 0 && isspace((unsigned char)s[len - 1])) { s[--len] = '\0'; }
    char *start = s;
    while (*start != '\0' && isspace((unsigned char)*start)) { start++; }
    if (start != s) { memmove(s, start, len - (start - s) + 1); }
    return s;
}

int insert_to_set(HashTable *ht, const char *key) {
    unsigned int index = hash(key);
    Node *current = ht->table[index];

    if (current != NULL) {
        ht->collisions++;
        while (current != NULL) {
            if (strcmp(current->key, key) == 0) { return 0; }
            current = current->next;
        }
    }

    Node *newNode = (Node *)safe_malloc(sizeof(Node));
    newNode->key = strdup(key); 
    if (newNode->key == NULL) { free(newNode); fprintf(stderr, "Fataler Fehler: Fehler beim Duplizieren des Strings.\n"); exit(EXIT_FAILURE); }
    
    newNode->next = ht->table[index];
    ht->table[index] = newNode;
    ht->unique_count++;
    
    return 1;
}

void free_hash_table(HashTable *ht) {
    for (int i = 0; i < TABLE_SIZE; i++) {
        Node *current = ht->table[i];
        while (current != NULL) {
            Node *temp = current;
            current = current->next;
            free(temp->key);
            free(temp);
        }
    }
}

// --- Libcurl Hilfsfunktionen (unverändert) ---

static size_t write_data(void *ptr, size_t size, size_t nmemb, void *stream) {
    size_t written = fwrite(ptr, size, nmemb, (FILE *)stream);
    return written;
}

static int total_progress_callback(void *clientp, curl_off_t dltotal, curl_off_t dlnow, curl_off_t ultotal, curl_off_t ulnow) {
    ProgressData *data = (ProgressData *)clientp;
    if (data->total_size == 0) return 0;
    curl_off_t current_total_dl = data->completed_size + dlnow; 
    
    double percentage = (double)current_total_dl / data->total_size * 100.0;
    int bar_width = 50;
    int filled = (int)(bar_width * percentage / 100.0);
    
    printf("\r[Download: %d/%d] Gesamt: [", data->current_file_index + 1, MAX_FILES);
    for (int i = 0; i < bar_width; i++) {
        printf(i < filled ? "#" : " ");
    }
    printf("] %5.2f%% (%ld/%ld Bytes)", percentage, (long)current_total_dl, (long)data->total_size);
    fflush(stdout); 
    return 0;
}


// --- AUSGABEFUNKTION (wie gewünscht) ---

/**
 * Schreibt den gesamten Inhalt des Hash Sets in die Ausgabedatei.
 * Gibt 1 bei Erfolg, 0 bei Fehler zurück.
 */
int write_output_file(HashTable *ht) {
    FILE *fp_out = fopen(OUTPUT_FILE, "w");
    if (fp_out == NULL) {
        perror("Fehler beim Öffnen der finalen Ausgabedatei");
        return 0;
    }

    printf("\nPhase 4: Schreibe %ld einzigartige Proxies nach " OUTPUT_FILE "...\n", ht->unique_count);

    // Iteriere über die Hash-Tabelle und schreibe die Einträge
    for (int i = 0; i < TABLE_SIZE; i++) {
        Node *current = ht->table[i];
        while (current != NULL) {
            fprintf(fp_out, "%s\n", current->key);
            current = current->next;
        }
    }
    fclose(fp_out);
    return 1;
}

// --- Hauptprogramm ---

int main(void) {
    clock_t start_time = clock();
    
    const char *urls[MAX_FILES + 1] = {
        "https://raw.githubusercontent.com/TheSpeedX/SOCKS-List/master/socks5.txt",
        "https://raw.githubusercontent.com/hookzof/socks5_list/master/proxy.txt",
        "https://raw.githubusercontent.com/ShiftyTR/Proxy-List/master/socks5.txt",
        "https://raw.githubusercontent.com/monosans/proxy-list/main/proxies/socks5.txt",
        "https://raw.githubusercontent.com/proxifly/free-proxy-list/main/proxies/protocols/socks5/data.txt",
        "https://raw.githubusercontent.com/manuGMG/proxy-365/main/SOCKS5.txt",
        "https://raw.githubusercontent.com/prxchk/proxy-list/main/socks5.txt",
        "https://raw.githubusercontent.com/roosterkid/openproxylist/main/SOCKS5_RAW.txt",
        NULL 
    };

    CURL *curl_handle;
    CURLcode res;
    ProgressData progress = { .total_size = 0, .completed_size = 0, .current_file_index = 0 };
    curl_off_t file_sizes[MAX_FILES] = {0};
    HashTable proxy_set = { .unique_count = 0, .collisions = 0 };
    
    char file_name[256];
    FILE *fp;
    long total_read = 0;
    
    // Initialisierung
    if (curl_global_init(CURL_GLOBAL_DEFAULT) != CURLE_OK) return 1;
    curl_handle = curl_easy_init();
    if (curl_handle == NULL) { curl_global_cleanup(); return 1; }
    
    printf("--- Proxy Set Merger & Downloader V5.0 (Final) ---\n");

    // === PHASE 1: Gesamtgröße bestimmen (HEAD-Requests) ===
    // ... (Logik wie zuvor) ...
    for (int i = 0; i < MAX_FILES; i++) {
        curl_easy_setopt(curl_handle, CURLOPT_URL, urls[i]);
        curl_easy_setopt(curl_handle, CURLOPT_NOBODY, 1L);
        res = curl_easy_perform(curl_handle);

        if (res == CURLE_OK) {
            curl_off_t content_length;
            curl_easy_getinfo(curl_handle, CURLINFO_CONTENT_LENGTH_DOWNLOAD_T, &content_length);
            if (content_length > 0) {
                file_sizes[i] = content_length;
                progress.total_size += content_length;
            }
        }
        curl_easy_reset(curl_handle); 
    }
    printf("Phase 1: Bestimme Gesamtgröße des Downloads... %ld Bytes.\n", (long)progress.total_size);
    if (progress.total_size == 0) { fprintf(stderr, "Fehler: Gesamtgröße ist 0. Abbruch.\n"); goto cleanup; }


    // === PHASE 2: Download und Speicherung ===
    printf("Phase 2: Starte kombinierten Download...\n");
    // ... (Logik wie zuvor) ...
    for (int i = 0; i < MAX_FILES; i++) {
        progress.current_file_index = i;
        snprintf(file_name, sizeof(file_name), INPUT_FORMAT, i);
        
        fp = fopen(file_name, "w");
        if (fp == NULL) { fprintf(stderr, "\nFehler beim Öffnen der Datei %s. Überspringe.\n", file_name); progress.completed_size += file_sizes[i]; continue; }

        curl_easy_setopt(curl_handle, CURLOPT_URL, urls[i]);
        curl_easy_setopt(curl_handle, CURLOPT_NOBODY, 0L);
        curl_easy_setopt(curl_handle, CURLOPT_WRITEFUNCTION, write_data);
        curl_easy_setopt(curl_handle, CURLOPT_WRITEDATA, fp);
        curl_easy_setopt(curl_handle, CURLOPT_NOPROGRESS, 0L);
        curl_easy_setopt(curl_handle, CURLOPT_XFERINFOFUNCTION, total_progress_callback);
        curl_easy_setopt(curl_handle, CURLOPT_XFERINFODATA, &progress); 
        curl_easy_setopt(curl_handle, CURLOPT_FOLLOWLOCATION, 1L);

        res = curl_easy_perform(curl_handle);
        fclose(fp);

        if (res == CURLE_OK) {
            progress.completed_size += file_sizes[i];
            printf("\r[Download: %d/%d] Gesamt: [##################################################] 100.00%% (%ld/%ld Bytes) ✅\n", 
                   i + 1, MAX_FILES, (long)progress.total_size, (long)progress.total_size);
        } else {
            fprintf(stderr, "\n!! Download fehlgeschlagen für Datei %d: %s\n", i, curl_easy_strerror(res));
        }
        curl_easy_reset(curl_handle);
    }

    // === PHASE 3: Merge in Set (De-Duplizierung) ===
    printf("\nPhase 3: Starte Merge und Duplikatentfernung...\n");
    char line[MAX_LINE_LEN];

    for (int i = 0; i < MAX_FILES; i++) {
        snprintf(file_name, sizeof(file_name), INPUT_FORMAT, i);
        fp = fopen(file_name, "r");
        
        if (fp != NULL) {
            printf("-> Lese und duplikatfrei einfügen: %s\n", file_name);
            while (fgets(line, MAX_LINE_LEN, fp) != NULL) {
                total_read++;
                char *trimmed_line = trim_string(line);
                if (strlen(trimmed_line) > 0) {
                    insert_to_set(&proxy_set, trimmed_line);
                }
            }
            fclose(fp);
            
            // Löschen der temporären Datei
            if (remove(file_name) != 0) {
                perror("Fehler beim Löschen der temporären Datei");
            }
        }
    }

    // === PHASE 4: Ausgabe und Zusammenfassung (Verwendet write_output_file) ===
    
    if (proxy_set.unique_count == 0) {
        fprintf(stderr, "\n❌ FEHLER: Keine einzigartigen Proxies gefunden.\n");
        goto cleanup;
    }
    
    // **Aufruf der gewünschten Funktion:**
    if (!write_output_file(&proxy_set)) { 
        goto cleanup; 
    }
    
    long duplicates = total_read - proxy_set.unique_count;
    double load_factor = (double)proxy_set.unique_count / TABLE_SIZE;
    
    printf("\n--- Zusammenfassung ---\n");
    printf("Gesamte Zeilen gelesen: %ld\n", total_read);
    printf("Entfernte Duplikate: %ld\n", duplicates);
    printf("Einzigartige Proxies gesichert: %ld\n", proxy_set.unique_count);
    printf("Hash Table Load Factor: %.6f\n", load_factor);
    printf("Gesamtlaufzeit: %.2f Sekunden\n", (double)(clock() - start_time) / CLOCKS_PER_SEC);
    printf("✅ Operation abgeschlossen.\n");

// Cleanup Label
cleanup:
    free_hash_table(&proxy_set);
    curl_easy_cleanup(curl_handle);
    curl_global_cleanup();

    return 0;
}

