# earth.pro - qmake project for Qt5 (qmake5)
QT       += core gui widgets network

# If you use OpenGL in your code, enable opengl module
QT       += opengl

CONFIG += c++17
CONFIG += release
# Uncomment the next line if you want debug builds sometimes
# CONFIG += debug

TEMPLATE = app
TARGET = earth

# Replace with your actual amalgamated filename if different:
SOURCES += \
    earth.cpp

# If you kept some separate cpp files instead of single amalgam, list them here:
# SOURCES += main.cpp window.cpp trippy.cpp ...

# No HEADERS listed because everything is in the single file.
HEADERS +=

# Resources (if you have .qrc files)
# RESOURCES += resources.qrc

# Ensure we link against system OpenGL libraries where needed:
unix:LIBS += -lGL
win32:LIBS += -lopengl32
macx:LIBS += -framework OpenGL

# Additional libraries you might need; uncomment/adjust as required:
# LIBS += -lssl -lcrypto             # example: openssl
# LIBS += -lboost_system -lboost_filesystem

# Include paths — add if you depend on external headers (usually not needed for amalgam):
# INCLUDEPATH += /usr/include/some_lib

# Compiler flags (tweak if necessary)
QMAKE_CXXFLAGS += -Wall -Wextra -Wno-unused-parameter

# Platform-specific defines (optional)
win32:DEFINES += NOMINMAX
macx:DEFINES += QT_MAC_USE_COCOA

# Installation rules (optional)
# target.path = /usr/local/bin
# INSTALLS += target

# End of file

