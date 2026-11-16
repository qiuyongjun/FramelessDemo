#-------------------------------------------------
#
# Project created by QtCreator 2023-03-14T10:42:28
#
#-------------------------------------------------

QT       += core gui widgets

TARGET = FramelessDemo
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

# MSVC 默认按系统 ANSI 解析源文件，含中文注释/字符串的无 BOM 文件会报
# C2447/C2001。统一强制以 UTF-8 解析源码与执行字符集，避免编码相关编译错误。
win32-msvc*:QMAKE_CXXFLAGS += /utf-8
win32-g++:QMAKE_CXXFLAGS += -finput-charset=UTF-8 -fexec-charset=UTF-8

SOURCES += \
        main.cpp \
        mainwindow.cpp \
    FramelessBase/FramelessHelper.cpp \
    form.cpp \
    dialog.cpp \
    demodialog.cpp

HEADERS += \
        mainwindow.h \
    FramelessBase/FramelessHelper.h \
    form.h \
    dialog.h \
    demodialog.h

FORMS += \
        mainwindow.ui \
    form.ui \
    dialog.ui \
    demodialog.ui

win32:LIBS += -ldwmapi -luser32

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
