# jmail.pro
# Qt6 project file for the single-file mail client (mail.cpp).
# Adjust QT version, compiler flags, and paths as needed for your environment.

QT       += widgets network sql
CONFIG   += c++17 release
TEMPLATE = app
TARGET   = jmail

SOURCES += main.cpp

# If you split code into headers/sources later, add them here:
# HEADERS += ...
# SOURCES += ...

# Enable MOC for QObject classes in single-file builds
# (Qt's build system will run moc automatically for Q_OBJECT macros)
# Add platform-specific defines if needed
DEFINES += QT_DEPRECATED_WARNINGS

# Compiler flags (optional)
QMAKE_CXXFLAGS += -Wall -Wextra -Wpedantic

# Linker flags (optional)
# QMAKE_LFLAGS +=

# Resources (if you add .qrc later)
# RESOURCES += resources.qrc

# Deployment: include SQL driver plugin if needed on target systems
# For packaging, ensure the Qt SQL driver for SQLite (qsqlite) is available.

# Additional include paths (if you add external libs)
# INCLUDEPATH += /path/to/thirdparty/include
# LIBS += -L/path/to/thirdparty/lib -lthirdpartylib

# For debug builds, switch CONFIG:
# CONFIG += debug
