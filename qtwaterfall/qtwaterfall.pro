TEMPLATE = app
TARGET = waterfall
CONFIG += console c++11
QT += widgets

SOURCES += main.cpp

# Falls du moc-Includes nutzt (Q_OBJECT in single-file example), qmake macht moc automatisch.
# Link gegen ALSA
unix: LIBS += -lasound

# Optional: Debug/Release Ausgaben in separaten Ordnern
DESTDIR = bin
OBJECTS_DIR = build/obj
MOC_DIR = build/moc
RCC_DIR = build/rcc
UI_DIR = build/ui

# Compiler warnings (optional, je nach Compiler)
QMAKE_CXXFLAGS += -Wall -Wextra

# Falls dein System eine spezielle include/lib-Location für ALSA benötigt, passe folgende Pfade an:
# INCLUDEPATH += /usr/include
# LIBS += -L/usr/lib -lasound
