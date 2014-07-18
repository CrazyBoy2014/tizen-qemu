#-------------------------------------------------
#
# Project created by QtCreator 2014-06-19T16:25:10
#
#-------------------------------------------------

QT       += opengl core gui qml

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = widgets_app
#TEMPLATE = app

HEADERS  += mainwindow.h \
    menu/contextmenu.h \
    menu/detailedinfodialog.h \
    skinbezelitem.h \
    displaywidget.h \
    skinview.h \
    uiinformation.h \
    skinlayout.h \
    uistate.h \
    menu/aboutdialog.h \
    hardwarekey.h \
    xml/hardwarekeytype.h \
    xml/keylisttype.h \
    skinkeyitem.h \
    skincontrollerview.h \
    controllerlayout.h \
    xml/regiontype.h \
    xml/layouttype.h
SOURCES += main.cpp\
        mainwindow.cpp \
    menu/contextmenu.cpp \
    menu/detailedinfodialog.cpp \
    skinbezelitem.cpp \
    displaywidget.cpp \
    skinview.cpp \
    uiinformation.cpp \
    skinlayout.cpp \
    uistate.cpp \
    menu/aboutdialog.cpp \
    hardwarekey.cpp \
    xml/keylisttype.cpp \
    xml/hardwarekeytype.cpp \
    skinkeyitem.cpp \
    skincontrollerview.cpp \
    controllerlayout.cpp \
    xml/regiontype.cpp \
    xml/layouttype.cpp

RESOURCES += \
    resource/resource.qrc

OTHER_FILES += \
    #resource/wearable-320x320-1btn/layout.qml
