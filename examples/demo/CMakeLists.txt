# 演示程序：CMake 与 qmake（demo.pro）两条构建路径保持等价。
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)

add_executable(WinFramelessDemo WIN32
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    dialog.cpp
    dialog.h
    dialog.ui
    form.cpp
    form.h
    form.ui
    demodialog.cpp
    demodialog.h
    demodialog.ui
)

target_link_libraries(WinFramelessDemo PRIVATE WinFrameless::WinFrameless)
