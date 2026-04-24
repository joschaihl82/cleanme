# --------------------------------------------------------------------
# maps.pro: Qt Project File für die amalgamierte Source-Datei
# --------------------------------------------------------------------

# Die Anwendung ist eine GUI-Anwendung
QT += core gui widgets concurrent 

# QMake wird ein ausführbares Programm generieren
TARGET = osm
LIBRARIES += -lz -lxml2
# Die Qt-Version
CONFIG += c++11

# --------------------------------------------------------------------
# Dateinamen
# --------------------------------------------------------------------

# Da alle Inhalte in maps.cpp zusammengeführt wurden, listen wir nur diese Datei.
# Qt's MOC (Meta-Object Compiler) muss maps.cpp scannen, um die
# Q_OBJECT-Definitionen (MainWindow und KelosMapView) zu finden.
SOURCES += osm.cpp

