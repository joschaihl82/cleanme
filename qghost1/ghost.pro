TEMPLATE = app
TARGET = ghost
CONFIG += c++11
QT += widgets

SOURCES += main.cpp

DEFINES += _GNU_SOURCE

# Link gegen ALSA und V4L2
unix {
    LIBS += -lasound
}

# Optional: Debug‑Build aktivieren mit
#   qmake CONFIG+=debug
# und dann make

