# clamrt.pro
# qmake project for clamrt (Qt6 tray + daemon scanner using libclamav)
# Build:
#   qmake && make
#   sudo ./clamrt --daemon    # run daemon (recommended as root for memory scanning)
#   ./clamrt                  # run tray UI

TEMPLATE = app
TARGET = clamrt
CONFIG += qt warn_on release c++17 thread
QT += widgets core gui

# Sources
SOURCES += \
    clamrt.cpp

# Headers (if you split the single-file later)
# HEADERS += \
#     include/clamengine.h \
#     include/inspector.h

# Resources (optional)
# RESOURCES += resources.qrc

# Use pkg-config to find libclamav where available; fallback to -lclamav
unix {
    PKGCONFIG += libclamav
    LIBS += -lclamav
    LIBS += -pthread
    DEFINES += QCLAMRT_UNIX
}

# Extra include paths (if you add headers)
# INCLUDEPATH += $$PWD/include

# Compiler flags
QMAKE_CXXFLAGS += -Wall -Wextra -Wpedantic

# Linker flags (if needed)
# QMAKE_LFLAGS +=

# Installation (optional; adjust paths for your packaging)
unix {
    target.path = /usr/local/bin
    INSTALLS += target

    desktop.path = /usr/share/applications
    desktop.files = clamrt.desktop
    INSTALLS += desktop

    icons.path = /usr/share/icons/hicolor/48x48/apps
    icons.files = icons/clamrt.png
    INSTALLS += icons
}

# Debug helpers
# CONFIG(debug, debug|release) {
#     message("Building debug")
# }

# End of clamrt.pro

