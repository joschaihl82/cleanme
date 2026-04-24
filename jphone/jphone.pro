# jphone.pro - qmake project file for the single-file jphone application
# Build (Linux): qmake && make
# Requires Qt5 (Widgets, Network) and ALSA development libraries

TEMPLATE = app
TARGET = jphone

# Single-source amalgamated file
SOURCES += main.cpp

# Qt modules
QT += widgets network

# C++ standard
CONFIG += c++17

# Enable warnings and release/debug control
QMAKE_CXXFLAGS += -Wall -Wextra -Wpedantic
CONFIG += warn_on

# Link against ALSA (libasound)
unix {
    LIBS += -lasound
}

# If you prefer pkg-config for Qt flags when building manually:
# (Not required for qmake; shown for reference)
# PKGCONFIG += alsa

# Installation (optional)
target.path = /usr/local/bin
INSTALLS += target

# Additional include paths (if you split files later)
# INCLUDEPATH += $$PWD/include

# MOC handling (single-file uses Q_OBJECT macros; ensure moc runs)
# qmake will handle moc automatically for files listed in SOURCES.

# End of jphone.pro

