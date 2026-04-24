TEMPLATE = app
TARGET = waterfall
CONFIG += console c++11
QT += widgets

SOURCES += main.cpp

unix: LIBS += -lasound

DESTDIR = bin
OBJECTS_DIR = build/obj
MOC_DIR = build/moc
RCC_DIR = build/rcc
UI_DIR = build/ui

QMAKE_CXXFLAGS += -Wall -Wextra
