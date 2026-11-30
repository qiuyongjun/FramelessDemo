#-------------------------------------------------
#
# Project created by QtCreator 2023-03-14T10:42:28
#
#-------------------------------------------------

QT       += core gui widgets

TARGET = WinFramelessDemo
TEMPLATE = app

# The following define makes your compiler emit warnings if you use
# any feature of Qt which has been marked as deprecated (the exact warnings
# depend on your compiler). Please consult the documentation of the
# deprecated API in order to know how to port your code away from it.
DEFINES += QT_DEPRECATED_WARNINGS

# You can also make your code fail to compile if you use deprecated APIs.
# In order to do so, uncomment the following line.
# You can also select to disable deprecated APIs only up to a certain version of Qt.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

# Qt 6 要求 C++17；Qt 5 分支保持 C++11 以兼容 MSVC 2015 等老工具链。
greaterThan(QT_MAJOR_VERSION, 5): CONFIG += c++17
else: CONFIG += c++11

# WinFrameless 的源码、包含路径、系统库与 UTF-8 编译选项统一由 winframeless.pri
# 维护，避免与 CMakeLists 各写一份导致漂移。
include(../../src/winframeless.pri)

SOURCES += \
        main.cpp \
        mainwindow.cpp \
        form.cpp \
        dialog.cpp \
        demodialog.cpp

HEADERS += \
        mainwindow.h \
        form.h \
        dialog.h \
        demodialog.h

FORMS += \
        mainwindow.ui \
    form.ui \
    dialog.ui \
    demodialog.ui

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
