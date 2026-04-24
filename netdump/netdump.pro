# netdump.pro - qmake project for the single-file netdump C program
TEMPLATE = app
TARGET = netdump

# Use C (not C++) and set flags
CONFIG += no_keywords
QMAKE_CC = gcc
QMAKE_CFLAGS += -std=c11 -O2

# Sources
SOURCES += netdump.c

# Link against libpcap and pthread. Prefer pkg-config if available.
CONFIG += link_pkgconfig
PKGCONFIG += libpcap

# Fallback linker flags (used if pkg-config not available)
unix {
    LIBS += -lpthread
    # If your environment doesn't provide libpcap via pkg-config, uncomment the next line:
    # LIBS += -lpcap
}

# Optional install target
target.path = /usr/local/bin
INSTALLS += target

# Debug/Release convenience
CONFIG(debug, debug|release) {
    QMAKE_CFLAGS += -g
} else {
    QMAKE_CFLAGS += -s
}

# Extra include/library paths (uncomment and edit if needed)
# INCLUDEPATH += /usr/include
# LIBS += -L/usr/lib -lpcap

# Notes:
# Build with:
#   qmake netdump.pro
#   make
#
# If pkg-config is not available in your qmake setup, remove "CONFIG += link_pkgconfig"
# and ensure LIBS contains -lpcap and any required -L/-I paths.

