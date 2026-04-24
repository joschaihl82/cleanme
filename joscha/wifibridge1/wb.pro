# wb.pro - qmake6 project for building wb.c (C11) using pkg-config and explicit include paths
TEMPLATE = app
CONFIG += console
CONFIG -= qt

TARGET = wifibridge_linux

# Quelldatei anpassen falls nötig
SOURCES += wb.c

# Compiler / Flags
QMAKE_CC = gcc
QMAKE_CFLAGS += -std=c11 -O2 -Wall -Wextra -Wno-unused-parameter -D_GNU_SOURCE

# Verwende pkg-config für libnl-3, libnl-genl-3 und libnl-route-3
PKG_CFLAGS = $$system(pkg-config --cflags libnl-3 libnl-genl-3 libnl-route-3 2>/dev/null)
PKG_LIBS   = $$system(pkg-config --libs   libnl-3 libnl-genl-3 libnl-route-3 2>/dev/null)

!isEmpty(PKG_CFLAGS) {
    QMAKE_CFLAGS += $$PKG_CFLAGS
    PKG_INCLUDES = $$system(pkg-config --cflags-only-I libnl-3 libnl-genl-3 libnl-route-3 2>/dev/null | sed -e 's/-I/ /g' | xargs)
    !isEmpty(PKG_INCLUDES) {
        INCLUDEPATH += $$PKG_INCLUDES
    }
}

!isEmpty(PKG_LIBS) {
    LIBS += $$PKG_LIBS
}

# Explizite Include-Pfade als Fallback (Debian/Ubuntu üblich)
INCLUDEPATH += /usr/include/libnl3 /usr/include/libnl3/netlink /usr/local/include

# Fallback libs (falls pkg-config nicht liefert)
LIBS += -lnl-3 -lnl-genl-3 -lnl-route-3

# Install target (optional)
target.path = /usr/local/sbin
INSTALLS += target

# Debug/Release
CONFIG(debug, debug|release) {
    QMAKE_CFLAGS += -g
} else {
    QMAKE_CFLAGS += -s
}

