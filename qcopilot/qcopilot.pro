# qcopilot.pro - qmake project for Qt6 port of the Copilot controller + separate browser
# Usage: qmake && make
TEMPLATE = app
TARGET = qcopilot

# Qt modules
QT += widgets webenginewidgets webchannel

# C++ standard
CONFIG += c++17

# Sources / headers
SOURCES += main.cpp

# If you split classes into headers, list them here:
HEADERS +=

# Resources (if any)
RESOURCES +=

# Enable automatic moc, rcc, uic handling (default)
CONFIG += qt warn_on release

# Platform-specific tweaks (optional)
win32:CONFIG += embed_manifest_dll
macx {
    # On macOS you may need to add frameworks or entitlements here
}

# Debugging: enable remote debugging port via environment variable at runtime:
# qputenv("QTWEBENGINE_REMOTE_DEBUGGING", QByteArray("9222")); is used in main.cpp

# If you use CMake instead, prefer:
# find_package(Qt6 REQUIRED COMPONENTS Widgets WebEngineWidgets WebChannel)
