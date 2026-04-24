# cia-antivirus.pro
# qmake project file for single-file Qt5 + libclamav example
# Build: qmake && make
QT += widgets
CONFIG += c++17 release
TEMPLATE = app
TARGET = cia-antivirus

# Single-source amalgamated file
SOURCES += cia-antivirus.cpp

# Include paths (adjust if libclamav headers are in non-standard location)
INCLUDEPATH += /usr/include

# Link against libclamav on Unix-like systems
unix: LIBS += -lclamav

# Compiler flags (ensure C++17)
QMAKE_CXXFLAGS += -std=c++17

# Installation (optional)
target.path = /usr/local/bin
INSTALLS += target

# Packaging metadata (optional)
VERSION = 0.1
AUTHOR = "LAPD and CIA Chief Josh Ricky <joshricky73@gmail.com>"
DESCRIPTION = "CIA Antivirus Qt frontend using libclamav"

# Prevent automatic moc include scanning for single-file builds if moc is handled separately
# (If using cia-antivirus.moc at the end of the source file, qmake will run moc automatically.)

