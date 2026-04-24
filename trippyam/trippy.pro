######################################################################
# earth.pro - Qt Project File für das Trippy Geo-Tagging Programm
######################################################################

# Name der ausführbaren Datei
TARGET = earth

# Erforderliche Qt-Module
# core: Basisklassen
# gui: Graphische Klassen (QPixmap, QIcon)
# widgets: Standard-GUI-Widgets (QMainWindow, QListView, etc.)
QT += core gui widgets

# Konfigurationseinstellungen
# console: ermöglicht die Ausgabe auf der Konsole (z.B. qDebug())
# c++11: Aktiviert den C++11-Standard (oder höher, abhängig von Ihrer Qt/Compiler-Version)
CONFIG += console c++11

# Liste der Quelldateien (.cpp)
# Da der gesamte Code in earth.cpp zusammengefasst wurde, ist nur diese Datei notwendig.
SOURCES += \
    earth.cpp

# ====================================================================
# Externe Bibliotheksabhängigkeiten
# ====================================================================

# 1. MARBLE (KDE Mapping Widget)
# Stellt die Verbindung zur Marble-Bibliothek her. 
# Der Name kann je nach System variieren (z.B. -lQt5Marble).
LIBS += -lMarble

# 2. EXIV2 (EXIF Metadata Library)
# Die Verwendung von pkg-config ist die Standardmethode, um die Pfade und Bibliotheksnamen 
# von Exiv2 automatisch zu finden (häufig unter Linux/macOS).
CONFIG += link_pkgconfig
PKGCONFIG += exiv2

# --- Manuelle Alternative (falls pkg-config fehlschlägt) ---
# Falls Exiv2 oder Marble nicht automatisch gefunden werden, können Sie die folgenden 
# Zeilen auskommentieren und die Pfade anpassen:
#LIBS += -lexiv2
INCLUDEPATH += /usr/include/exiv2 # Beispielpfad
INCLUDEPATH += /usr/include/marble # Beispielpfad
