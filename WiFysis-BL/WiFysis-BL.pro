#-------------------------------------------------
#
# Project created by QtCreator 2025-11-14T13:38:10
#
#-------------------------------------------------
include (../WiFysis.pri)

QT       += testlib

QT       -= gui

TARGET = WiFysis-BL
TEMPLATE = lib
CONFIG += staticlib c++17

# The following define makes your compiler emit warnings if you use
# any feature of Qt which has been marked as deprecated (the exact warnings
# depend on your compiler). Please consult the documentation of the
# deprecated API in order to know how to port your code away from it.
DEFINES += QT_DEPRECATED_WARNINGS

# You can also make your code fail to compile if you use deprecated APIs.
# In order to do so, uncomment the following line.
# You can also select to disable deprecated APIs only up to a certain version of Qt.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

INCLUDEPATH += $$PWD/include $$PWD/include/$$OS_DIR

# OS-Specific Headers / Sources
SOURCES += $$files($$PWD/src/$$OS_DIR/*.cpp) \
    src/cdevicediscovery.cpp
HEADERS += $$files($$PWD/include/$$OS_DIR/*.h) \
    include/cdevicediscovery.h \
    include/declerations.h \
    include/cfrequencyhelper.h \
    include/linux/wifiinterface.h

# General Headers / Sources
SOURCES += $$files($$PWD/src/*.cpp)
HEADERS += $$files($$PWD/include/*.h)
