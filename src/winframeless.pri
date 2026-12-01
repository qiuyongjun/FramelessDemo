# WinFrameless 的 qmake 集成入口。
# 用法：在宿主 .pro 中加入
#   include(path/to/src/winframeless.pri)
# 即可自动加入源码、头文件搜索路径与 Windows 系统库依赖。

QT += core gui widgets
# Qt 6 要求 C++17；Qt 5 保持 C++11 以兼容老工具链。写死 c++11 会覆盖
# Qt 6 宿主工程的标准设置。
greaterThan(QT_MAJOR_VERSION, 5): CONFIG += c++17
else: CONFIG += c++11

INCLUDEPATH += $$PWD

HEADERS += $$PWD/winframeless.h $$PWD/winframeless_export.h $$PWD/winframeless_titlebar.h
SOURCES += $$PWD/winframeless.cpp $$PWD/winframeless_titlebar.cpp

win32: LIBS += -ldwmapi -luser32

# 源文件含中文注释与字符串：统一按 UTF-8 解析源码并生成 UTF-8 执行字符集。
win32-msvc*: QMAKE_CXXFLAGS += /utf-8
win32-g++: QMAKE_CXXFLAGS += -finput-charset=UTF-8 -fexec-charset=UTF-8
