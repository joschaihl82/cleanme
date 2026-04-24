QT += widgets core gui

CONFIG += c++14 release

TARGET = qgpt

SOURCES += \
    main.cpp \
    ggml.c \
    utils.cpp

HEADERS += \
    ggml.h \
    utils.h

# Include paths (adjust if needed)
INCLUDEPATH += $$PWD

# Linker flags (adjust if you build ggml as a library)
unix: LIBS += -lpthread -lm

# Compiler flags
QMAKE_CXXFLAGS += -O3
