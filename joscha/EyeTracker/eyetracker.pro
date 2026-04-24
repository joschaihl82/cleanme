# eyetracker.pro - qmake6 project for EyeTracker (adjusted to your layout)
TEMPLATE = app
CONFIG += console
CONFIG += c++17
QT -= gui

TARGET = eyetracker

# Project subdirs
SRCDIR = $$PWD/EyeTracker
GEN_DIR = $$SRCDIR/generated
MODEL_DIR = $$SRCDIR/models
PROTO_DIR = $$SRCDIR/Proto

# Sources and headers (paths point into EyeTracker/)
SOURCES += \
    $$SRCDIR/EyeTracker.cpp \
    $$GEN_DIR/eye_tracker.pb.cc \
    $$GEN_DIR/eye_tracker.grpc.pb.cc

HEADERS += \
    $$GEN_DIR/eye_tracker.pb.h \
    $$GEN_DIR/eye_tracker.grpc.pb.h

# Non-source files to distribute
DISTFILES += \
    $$MODEL_DIR/shape_predictor_68_face_landmarks.dat \
    $$PROTO_DIR/eye_tracker.proto

# Include paths
INCLUDEPATH += $$GEN_DIR
unix:INCLUDEPATH += /usr/include/opencv4

# Use pkg-config on Unix to find OpenCV; link grpc and protobuf explicitly
unix {
    CONFIG += link_pkgconfig
    PKGCONFIG += opencv4
    LIBS += -lgrpc++ -lgrpc -lprotobuf
}

# Windows (vcpkg) fallback - adjust if you use vcpkg
win32 {
    INCLUDEPATH += C:/vcpkg/installed/x64-windows/include
    LIBS += -LC:/vcpkg/installed/x64-windows/lib \
            -lopencv_core4 -lopencv_imgproc4 -lopencv_highgui4 -lopencv_videoio4 \
            -lgrpc++ -lgrpc -lprotobuf
    DEFINES += WIN32 _CONSOLE
}

# Optional: automatic generation from .proto if protoc and grpc_cpp_plugin are available
PROTOC = $$system(which protoc 2>/dev/null)
GRPC_PLUGIN = $$system(which grpc_cpp_plugin 2>/dev/null)

isEmpty(PROTOC) {
    message("Note: protoc not found in PATH; using existing generated files in EyeTracker/generated.")
} else {
    proto.input = $$PROTO_DIR/eye_tracker.proto
    proto.output = $$GEN_DIR/eye_tracker.pb.cc $$GEN_DIR/eye_tracker.pb.h
    proto.commands = $$PROTOC -I$$PROTO_DIR --cpp_out=$$GEN_DIR $$PROTO_DIR/eye_tracker.proto
    proto.variable_out = SOURCES HEADERS
    QMAKE_EXTRA_COMPILERS += proto
}

isEmpty(GRPC_PLUGIN) {
    message("Note: grpc_cpp_plugin not found in PATH; grpc sources won't be auto-generated.")
} else {
    grpc.input = $$PROTO_DIR/eye_tracker.proto
    grpc.output = $$GEN_DIR/eye_tracker.grpc.pb.cc $$GEN_DIR/eye_tracker.grpc.pb.h
    grpc.commands = $$PROTOC -I$$PROTO_DIR --grpc_out=$$GEN_DIR --plugin=protoc-gen-grpc=$$GRPC_PLUGIN $$PROTO_DIR/eye_tracker.proto
    grpc.variable_out = SOURCES HEADERS
    QMAKE_EXTRA_COMPILERS += grpc
}

# Compiler flags
QMAKE_CXXFLAGS += -Wall -Wextra -O2

# Install target (optional)
target.path = $$OUT_PWD/bin
INSTALLS += target

