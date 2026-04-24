# Tiny qmake project for xmpp.cpp (Qt6 + QXmpp + ALSA)
TEMPLATE = app
TARGET = xmpp_voip
CONFIG += c++17 console
QT += widgets network

SOURCES += main.cpp

# Use pkg-config to find qxmpp if available
CONFIG += link_pkgconfig
PKGCONFIG += qxmpp

# Link ALSA
unix {
    LIBS += -lasound
}

# Compiler flags
QMAKE_CXXFLAGS += -std=gnu++17 -Wall -Wextra -Wpedantic

# Include current directory so generated moc files are found
INCLUDEPATH += $$PWD
