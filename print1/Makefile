# Name der ausführbaren Datei
TARGET = print

# Quelldatei
SRC = print.c

# Compiler (GNU C Compiler)
CC = gcc

# Compiler-Flags:
# -Wall: Schaltet alle gängigen Warnungen ein
# -Wextra: Schaltet zusätzliche Warnungen ein
# -O2: Optimierungsstufe 2 für bessere Performance
CFLAGS = -Wall -Wextra -O2

# Linker-Flags:
# Verknüpfung mit den benötigten Bibliotheken
# -lX11: X11-Bibliothek für Display-Verbindung und Bildaufnahme
# -lpng: libpng-Bibliothek für die PNG-Kodierung
LDFLAGS = -lX11 -lpng

# Standard-Ziel: Kompilieren der Anwendung
all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET) $(LDFLAGS)

# Ziel zum Aufräumen (entfernt die kompilierte Datei)
clean:
	rm -f $(TARGET)

# Pseudo-Ziele
.PHONY: all clean
