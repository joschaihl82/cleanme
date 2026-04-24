TEMPLATE = app
TARGET = GoogleEarthDemo
CONFIG += c++17 debug_and_release
QT += core gui widgets

SOURCES += \
earthlib.cpp \
GoogleEarthDemo.cpp \
main.cpp

HEADERS += \
earthlib.h \
GoogleEarthDemo.h

FORMS += GoogleEarthDemo.ui

