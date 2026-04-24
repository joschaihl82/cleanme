# ----------------------------------------------------------------------
# Qt Projektdatei für den Simple Earth Viewer (Amalgamation)
# ----------------------------------------------------------------------

# Definiert die benötigten Qt-Module
# core: Basis-Funktionalität (QObject, QTimer, etc.)
# gui: GUI-Basis (QImage, QGLWidget)
# widgets: Widgets für die Anwendung (QApplication, QWidget, QProgressDialog, QMessageBox)
# opengl: QGLWidget und OpenGL-Unterstützung
# network: QNetworkAccessManager für Downloads
QT       += core gui widgets opengl network

# Name der ausführbaren Datei
TARGET   = simple_earth_viewer
# Anwendungstyp: Applikation
TEMPLATE = app

# Fügt die Hauptquellcodedatei hinzu
# (Enthält alle Klassen und die main-Funktion)
SOURCES += earth.cpp

# Fügt die GLU-Bibliothek explizit hinzu,
# da die Funktionen gluLookAt, gluSphere, etc. verwendet werden.
LIBS += -lGLU
