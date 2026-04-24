# Project Configuration
TEMPLATE = app
TARGET = ultrasonic_dynamic_stretch
CONFIG += console c++17
CONFIG -= app_bundle

# Include Qt modules
QT += widgets core multimedia datavisualization

# Source and Header Files
SOURCES += \
    ultrasonic3.cpp

# Compiler and Linker Configuration
QMAKE_CXXFLAGS += -Wall -Wextra -O2
QMAKE_LFLAGS += -lm
