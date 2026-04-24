# -------------------------------------------------
# Project created for Qt5 Mass Mailer Engine
# -------------------------------------------------

QT       += core gui network
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

# Target name for the compiled executable
TARGET = MassMailPro
TEMPLATE = app

# The configuration below ensures that the compiler uses C++11 or higher,
# which is required for the lambda functions used in our signal/slot connections.
CONFIG += c++11

# The main source file containing the UI and SMTP logic
SOURCES += main.cpp

