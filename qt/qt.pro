# qt.pro - qmake project file for dj.cpp (Qt5 + libmpg123 + ALSA)

QT       += widgets
CONFIG   += c++11 release
TEMPLATE = app
TARGET   = dj

SOURCES += main.cpp

# If you need to add extra include paths or libs manually, uncomment and edit:
INCLUDEPATH += /usr/include/mpg123 /usr/include/alsa
LIBS += -lmpg123 -lasound

# Ensure moc runs for Q_OBJECT usage (qmake handles this automatically)
# Deployment notes: ensure libmpg123-dev and libasound2-dev are installed on build machine.
