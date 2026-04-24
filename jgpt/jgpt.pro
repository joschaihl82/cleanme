# jgpt.pro - qmake project file for jgpt (Qt5)
TEMPLATE = app
TARGET = jgpt
CONFIG += c++14 debug
QT += widgets concurrent

# Source files
SOURCES += \
    main.cpp \
    utils.cpp \
    ggml.c

# Header files
HEADERS += \
    utils.h \
    ggml.h

# Include paths (add any additional include dirs here)
INCLUDEPATH += $$PWD

# If you build ggml/llama as a separate library, link it here.
# Example (uncomment and adjust paths/names as needed):
# LIBS += -L$$PWD/thirdparty/ggml/build -lggml

# Platform-specific settings (optional)
win32: DEFINES += WIN32
unix: LIBS += -ldl

QMAKE_CFLAGS += -march=native -mtune=native -O3 -ffast-math -flto
# Additional compiler flags (optional)
QMAKE_CXXFLAGS += -march=native -mtune=native -O3 -ffast-math -flto

# Enable verbose make output for debugging (optional)
# QMAKE_VERBOSE = 1
