# qclamrt.pro
# qmake project for qclamrt (Qt6 tray + daemon scanner using libclamav)
# Usage:
#   qmake && make
#   sudo ./qclamrt --daemon    # run daemon (recommended as root for memory scanning)
#   ./qclamrt                  # run tray UI

TEMPLATE = app
TARGET = qclamrt
CONFIG += qt warn_on release c++17 thread
QT += widgets core gui network

# Source and headers
SOURCES += \
    main.cpp

# If you split into multiple files, add them here:
# SOURCES += src/daemon.cpp src/tray.cpp src/clamengine.cpp
# HEADERS += include/clamengine.h include/inspector.h

# Resources (optional)
# RESOURCES += resources.qrc

# Use pkg-config to find libclamav where available
unix {
    PKGCONFIG += libclamav
    # Fallback if pkg-config not available or lib not found
    LIBS += -lclamav
    LIBS += -pthread
    DEFINES += QCLAMRT_UNIX
}

# macOS / Windows guards (adjust if you plan cross-platform)
macx {
    # macOS specific flags (if ported)
}
win32 {
    # Windows specific flags (libclamav on Windows requires different setup)
}

# Include paths (add if you have local headers)
# INCLUDEPATH += $$PWD/include

# Compiler flags (extra warnings)
QMAKE_CXXFLAGS += -Wall -Wextra -Wpedantic

# Installation targets (optional)
# Install binary to /usr/local/bin and desktop file to applications (adjust as needed)
unix {
    target.path = /usr/local/bin
    INSTALLS += target

    desktop.path = /usr/share/applications
    desktop.files = qclamrt.desktop
    INSTALLS += desktop

    icons.path = /usr/share/icons/hicolor/48x48/apps
    icons.files = icons/qclamrt.png
    INSTALLS += icons
}

# Debugging helpers
# CONFIG(debug, debug|release) {
#     message("Building debug")
# }

# Custom clean rules (if you generate files)
# QMAKE_CLEAN += generated_file.h

# End of qclamrt.pro
