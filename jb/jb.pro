## qmake.pro file for the Offline Browser application

# Define the template type for the project (an application)
TEMPLATE = app

# Define the target executable name
TARGET = OfflineBrowser

# Specify the source files
SOURCES += main.cpp

# --- Required Qt Modules ---
# Your code uses classes from several Qt modules.
# We must explicitly link them here.

# QWidget, QMainWindow, QApplication, etc.
QT += core gui

# QWebEngineView, QWebEngineProfile, QWebEngineUrlSchemeHandler, etc.
QT += webenginewidgets

# QNetworkAccessManager, QNetworkRequest, QNetworkReply, QNetworkProxy, QCryptographicHash
QT += network

# QJsonDocument, QJsonObject, QJsonArray
QT += widgets

# --- Configuration ---
# You can add configuration options here if needed,
# such as C++ standard version or platform-specific settings.

# Use the C++17 standard
CONFIG += c++17
