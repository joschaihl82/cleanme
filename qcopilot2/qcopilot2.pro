# qcopilot.pro
TEMPLATE = app
TARGET = qcopilot
SOURCES += main.cpp

# --- this is the critical section ---
QT += core gui widgets webenginewidgets
# ------------------------------------

CONFIG += c++17 debug_and_release
# ... rest of your file
