#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Definition der Bytes für den Non-Breaking Space (U+00A0).
// 0xA0 ist das Zeichen in ISO-8859-1.
// 0xC2 ist das erste Byte der UTF-8-Sequenz 0xC2 0xA0.
#define NBSP_BYTE_1 0xA0
#define UTF8_NBSP_PREFIX 0xC2

/**
 * Liest den gesamten Inhalt einer Datei in einen dynamisch allozierten Puffer.
 *
 * @param filename Der Pfad zur Datei.
 * @param size Pointer auf size_t, um die Größe des gelesenen Inhalts zu speichern.
 * @return Der dynamisch alloziierte Puffer oder NULL bei Fehler.
 */
char* read_file_to_buffer(const char *filename, size_t *size) {
    FILE *file = fopen(filename, "rb");
    if (file == NULL) {
        perror("Fehler beim Öffnen der Datei zum Lesen");
        return NULL;
    }

    // Dateigröße bestimmen
    fseek(file, 0, SEEK_END);
    long file_size_long = ftell(file);
    if (file_size_long < 0) {
        perror("Fehler beim Bestimmen der Dateigröße");
        fclose(file);
        return NULL;
    }
    size_t file_size = (size_t)file_size_long;
    rewind(file);

    // Puffer allozieren
    char *buffer = (char *)malloc(file_size + 1); // +1 für Sicherheit
    if (buffer == NULL) {
        fprintf(stderr, "Fehler: Speicherallokation fehlgeschlagen.\n");
        fclose(file);
        return NULL;
    }

    // Inhalt lesen
    size_t bytes_read = fread(buffer, 1, file_size, file);
    fclose(file);

    if (bytes_read != file_size) {
        fprintf(stderr, "Warnung: Nur %zu von %zu Bytes gelesen. Fortfahren...\n", bytes_read, file_size);
    }
    
    *size = bytes_read;
    return buffer;
}

/**
 * Verarbeitet den Puffer und ersetzt Non-Breaking Spaces durch reguläre Leerzeichen.
 * Die Verarbeitung erfolgt im Originalpuffer. Die neue Größe wird zurückgegeben.
 *
 * @param buffer Der Puffer, der verarbeitet wird (In-Place).
 * @param input_size Die ursprüngliche Größe des Puffers.
 * @return Die neue, bereinigte Größe des Puffers.
 */
size_t process_buffer(char *buffer, size_t input_size) {
    size_t input_index = 0;
    size_t output_index = 0;

    while (input_index < input_size) {
        unsigned char current_byte = (unsigned char)buffer[input_index];

        // Fall 1: ISO-8859-1 Non-Breaking Space (einzelnes Byte 0xA0)
        if (current_byte == NBSP_BYTE_1) {
            buffer[output_index++] = ' '; // Ersetzen durch reguläres Leerzeichen (0x20)
            input_index++;
        }
        // Fall 2: UTF-8 Non-Breaking Space (Sequenz 0xC2 0xA0)
        else if (current_byte == UTF8_NBSP_PREFIX) {
            // Prüfen, ob das nächste Byte 0xA0 ist
            if (input_index + 1 < input_size && (unsigned char)buffer[input_index + 1] == NBSP_BYTE_1) {
                // Sequenz 0xC2 0xA0 gefunden -> durch ein einzelnes Leerzeichen ersetzen
                buffer[output_index++] = ' ';
                input_index += 2; // Überspringe beide Bytes
            } else {
                // 0xC2, aber keine NBSP-Sequenz. Byte kopieren und fortfahren.
                buffer[output_index++] = current_byte;
                input_index++;
            }
        }
        // Fall 3: Reguläres Zeichen
        else {
            buffer[output_index++] = current_byte;
            input_index++;
        }
    }

    return output_index; // Dies ist die neue, bereinigte Größe
}

/**
 * Schreibt den bereinigten Puffer zurück in die Originaldatei.
 *
 * @param filename Der Pfad zur Datei.
 * @param buffer Der Puffer mit dem bereinigten Inhalt.
 * @param size Die Größe des bereinigten Inhalts.
 * @return 0 bei Erfolg, 1 bei Fehler.
 */
int write_buffer_to_file(const char *filename, const char *buffer, size_t size) {
    // 'wb' (write binary) löscht den vorhandenen Inhalt und schreibt neu
    FILE *file = fopen(filename, "wb");
    if (file == NULL) {
        perror("Fehler beim Öffnen der Datei zum Schreiben");
        return 1;
    }

    size_t bytes_written = fwrite(buffer, 1, size, file);
    fclose(file);

    if (bytes_written != size) {
        fprintf(stderr, "Fehler: Konnte nicht alle bereinigten Bytes zurückschreiben.\n");
        return 1;
    }

    return 0;
}


int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Verwendung: %s <Dateiname>\n", argv[0]);
        fprintf(stderr, "Das Programm entfernt alle U+00A0 (Non-Breaking Spaces) aus der angegebenen Datei und überschreibt sie mit dem bereinigten Inhalt.\n");
        return 1;
    }

    const char *filename = argv[1];
    char *buffer = NULL;
    size_t input_size = 0;
    size_t output_size = 0;

    printf("Starte Bereinigung der Datei: '%s'\n", filename);

    // 1. Datei komplett in den Speicher lesen
    buffer = read_file_to_buffer(filename, &input_size);
    if (buffer == NULL) {
        return 1;
    }

    // 2. Puffer verarbeiten (NBSP ersetzen durch Leerzeichen)
    output_size = process_buffer(buffer, input_size);

    if (output_size == input_size) {
        printf("Die Datei war bereits sauber. Keine Änderungen vorgenommen.\n");
        free(buffer);
        return 0;
    }
    
    // 3. Bereinigten Inhalt zurück in die Originaldatei schreiben
    if (write_buffer_to_file(filename, buffer, output_size) != 0) {
        free(buffer);
        return 1;
    }

    printf("Bereinigung erfolgreich. Die Datei '%s' wurde überschrieben.\n", filename);
    printf("Bytes vor der Bereinigung: %zu\n", input_size);
    printf("Bytes nach der Bereinigung: %zu\n", output_size);

    // Speicher freigeben
    free(buffer);
    
    return 0;
}
