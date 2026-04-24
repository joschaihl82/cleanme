TEMPLATE = app
TARGET = waterfall
CONFIG += console c++11
QT += widgets

SOURCES += main.cpp

unix: LIBS += -lasound

DESTDIR = bin
OBJECTS_DIR = build/obj
MOC_DIR = build/moc

QMAKE_CXXFLAGS += -Wall -Wextra
