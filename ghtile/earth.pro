# earth.pro - qmake project file for the single-file Earth viewer (earth.cpp)
#
# Build:
#   qmake earth.pro
#   make
#
# On Windows (MSVC):
#   qmake -spec win32-msvc
#   nmake
#
QT += widgets network opengl
CONFIG += c++17 release
TEMPLATE = app
TARGET = earth

SOURCES += earth.cpp

# If your build system does not automatically run moc for Q_OBJECT in a single-file,
# qmake should handle it. If you see moc-related errors, ensure AUTOMOC is enabled
# in your build environment or split classes into separate header/source files.
