# ----------------------------------------------------------------------
# QMake Projektdatei für Simple Earth Viewer
# ----------------------------------------------------------------------

# Definiert den Anwendungstyp
TEMPLATE = app

# Fügt die Haupt-Quelldatei hinzu
SOURCES += earth.cpp

# Fügen Sie alle notwendigen Qt-Module hinzu
# core: Basis-Funktionalität
# gui: Grafische Oberfläche
# opengl: OpenGL-Unterstützung
# network: Netzwerk-Operationen (Downloads)
# widgets: Standard-GUI-Elemente (Dialoge, Buttons)
QT += core gui opengl network widgets concurrent
LIBS += -lGLU
# ----------------------------------------------------------------------
# KONFIGURATION UND DEBUG-FLAGS
# ----------------------------------------------------------------------

# Stellt sicher, dass die Debug-Konfiguration aktiviert wird und Debug-Symbole
# (für den Debugger) erzeugt werden.
CONFIG += debug

# Bedingte Kompilierung: Nur für den Debug-Modus aktiv
debug {
    # Aktiviert das QT_MESSAGELOGCONTEXT-Define. Dies ist entscheidend,
    # damit Ihr customMessageHandler die genauen Quell-Informationen
    # (Datei, Zeile, Funktion) erhält und im Log ausgeben kann.
    DEFINES += QT_MESSAGELOGCONTEXT
    
    # Optional, stellt sicher, dass alle qDebug() Aufrufe beibehalten werden.
    DEFINES += QT_DEBUG
    
    message(QMake: Debugging-Modus ist AKTIVIERT. Detailliertes Logging aktiv.)
}

# ----------------------------------------------------------------------
# PLATTFORM-SPEZIFISCHE EINSTELLUNGEN (OpenGL-Bibliotheken)
# ----------------------------------------------------------------------

# Für Windows
win32 {
    LIBS += -lglu32 -lopengl32
}

# Für Linux/macOS ist es meist nicht nötig, da Qt die Abhängigkeiten verwaltet.
