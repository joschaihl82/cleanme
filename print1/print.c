#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h> // Für getenv

// X11-Bibliotheken
#include <X11/Xlib.h>
#include <X11/Xutil.h>

// libpng-Bibliotheken
#include <png.h>

/**
 * Speichert die Rohdaten (XImage) als PNG-Datei.
 * Quelle: https://gist.github.com/niw/5963798 (angepasst für XImage)
 */
int save_png(const char *filename, XImage *ximage) {
    FILE *fp = NULL;
    png_structp png_ptr = NULL;
    png_infop info_ptr = NULL;
    png_bytep *row_pointers = NULL;
    int x, y;

    // 1. Datei öffnen
    fp = fopen(filename, "wb");
    if (!fp) {
        fprintf(stderr, "FEHLER: Konnte Datei %s nicht zum Schreiben öffnen.\n", filename);
        return 0;
    }

    // 2. Initialisiere png_ptr
    png_ptr = png_create_write_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
    if (!png_ptr) {
        fprintf(stderr, "FEHLER: Konnte png_ptr nicht initialisieren.\n");
        fclose(fp);
        return 0;
    }

    // 3. Initialisiere info_ptr
    info_ptr = png_create_info_struct(png_ptr);
    if (!info_ptr) {
        fprintf(stderr, "FEHLER: Konnte info_ptr nicht initialisieren.\n");
        png_destroy_write_struct(&png_ptr, NULL);
        fclose(fp);
        return 0;
    }

    // 4. Setze Error-Handling
    if (setjmp(png_jmpbuf(png_ptr))) {
        fprintf(stderr, "FEHLER: Fehler beim PNG-Encoding.\n");
        png_destroy_write_struct(&png_ptr, &info_ptr);
        fclose(fp);
        return 0;
    }

    // 5. Setze I/O
    png_init_io(png_ptr, fp);

    // 6. Setze Header-Informationen
    png_set_IHDR(png_ptr, info_ptr, ximage->width, ximage->height,
                 8, PNG_COLOR_TYPE_RGB, PNG_INTERLACE_NONE,
                 PNG_COMPRESSION_TYPE_BASE, PNG_FILTER_TYPE_BASE);

    png_write_info(png_ptr, info_ptr);

    // 7. Erstelle Zeiger-Array für Zeilen
    // RGB-Daten: 3 Bytes pro Pixel
    row_pointers = (png_bytep *)malloc(sizeof(png_bytep) * ximage->height);
    if (!row_pointers) {
        fprintf(stderr, "FEHLER: Speicherzuweisung für row_pointers fehlgeschlagen.\n");
        png_destroy_write_struct(&png_ptr, &info_ptr);
        fclose(fp);
        return 0;
    }

    for (y = 0; y < ximage->height; y++) {
        png_bytep row = (png_bytep)malloc(3 * ximage->width);
        if (!row) {
             fprintf(stderr, "FEHLER: Speicherzuweisung für Zeile fehlgeschlagen.\n");
             // Cleanup logic is omitted for brevity in this example but required in production code.
             free(row_pointers);
             png_destroy_write_struct(&png_ptr, &info_ptr);
             fclose(fp);
             return 0;
        }

        // Konvertiere die Pixeldaten von XImage in RGB-Format
        for (x = 0; x < ximage->width; x++) {
            unsigned long pixel = XGetPixel(ximage, x, y);

            // Annahme: TrueColor oder DirectColor. 
            // Hier müssten Farbmasken verwendet werden, 
            // aber für die meisten modernen Displays funktioniert die direkte 
            // Abfrage der RGB-Werte aus der 24-Bit- oder 32-Bit-Darstellung.
            row[x * 3 + 0] = (png_byte)((pixel >> 16) & 0xFF); // Rot
            row[x * 3 + 1] = (png_byte)((pixel >> 8) & 0xFF);  // Grün
            row[x * 3 + 2] = (png_byte)(pixel & 0xFF);         // Blau
        }
        row_pointers[y] = row;
    }

    // 8. Schreibe Bilddaten
    png_write_image(png_ptr, row_pointers);
    
    // 9. Ende des Schreibens
    png_write_end(png_ptr, NULL);

    // 10. Aufräumen
    for (y = 0; y < ximage->height; y++) {
        free(row_pointers[y]);
    }
    free(row_pointers);
    png_destroy_write_struct(&png_ptr, &info_ptr);
    fclose(fp);

    return 1;
}

int main() {
    Display *display;
    Window root;
    XImage *ximage;
    char filename[256];
    char filepath[512];
    
    // 1. Verbinde mit dem X-Server
    display = XOpenDisplay(NULL);
    if (display == NULL) {
        fprintf(stderr, "FEHLER: Konnte keine Verbindung zum X-Server herstellen.\n");
        return 1;
    }

    root = DefaultRootWindow(display);

    // 2. Erzeuge Zeitstempel für den Dateinamen
    time_t rawtime;
    struct tm *timeinfo;
    time(&rawtime);
    timeinfo = localtime(&rawtime);
    
    // Format: screenshot-YYYYMMDD-HHMMSS.png
    strftime(filename, sizeof(filename), "screenshot-%Y%m%d-%H%M%S.png", timeinfo);

    // 3. Setze den vollständigen Pfad (~/filename)
    const char *homedir = getenv("HOME");
    if (homedir == NULL) {
        fprintf(stderr, "FEHLER: HOME-Umgebungsvariable nicht gesetzt.\n");
        XCloseDisplay(display);
        return 1;
    }
    snprintf(filepath, sizeof(filepath), "%s/%s", homedir, filename);

    // 4. Hole die Bildschirmabmessungen
    int screen = DefaultScreen(display);
    int width = DisplayWidth(display, screen);
    int height = DisplayHeight(display, screen);

    // 5. Erfasse das Bild vom Root Window
    // XGetImage holt die Pixeldaten vom X-Server
    ximage = XGetImage(display, root, 0, 0, width, height, AllPlanes, ZPixmap);

    if (ximage == NULL) {
        fprintf(stderr, "FEHLER: XGetImage konnte das Bild nicht erfassen.\n");
        XCloseDisplay(display);
        return 1;
    }
    
    // 6. Speichere das XImage als PNG-Datei
    if (save_png(filepath, ximage)) {
        printf("Screenshot erfolgreich gespeichert als:\n%s\n", filepath);
    } else {
        fprintf(stderr, "FEHLER: Speichern der PNG-Datei fehlgeschlagen.\n");
    }

    // 7. Aufräumen
    XDestroyImage(ximage);
    XCloseDisplay(display);

    return 0;
}

