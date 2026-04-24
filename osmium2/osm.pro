QT += core gui widgets
CONFIG += c++17
TEMPLATE = app
TARGET = osm

SOURCES += maps.cpp

# WICHTIG: zlib, bzip2, expat linken
LIBS += -lz -lbz2 -lexpat

