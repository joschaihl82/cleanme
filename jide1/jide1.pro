# jide1.pro

# Definition der benötigten Qt-Module
QT += core gui widgets

# Generelle Projektkonfiguration
TEMPLATE = app
TARGET = jide
CXXFLAGS += -g
# Verwendung des C++17-Standards
CONFIG += c++17

QMAKE_CXXFLAGS += -g
QMAKE_CFLAGS   += -g

# Optional: zusätzliche Warnungen
QMAKE_CXXFLAGS += -Wall -Wextra -Wpedantic

# Hinzufügen der externen QScintilla-Bibliothek (für Code-Completion)
# Der Pfad zur Bibliothek (libqscintilla2_qt5.so.15) wird wie gewünscht angegeben.
LIBS += -g -L/usr/lib/x86_64-linux-gnu -lqscintilla2_qt5

# Die Hauptquellendatei
SOURCES += main.cpp
