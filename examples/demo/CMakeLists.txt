# 演示程序：CMake 与 qmake（demo.pro）两条构建路径保持等价。
#
# ui_*.h 显式生成，不依赖 AUTOUIC：CMake 4.x 的 AUTOUIC 不再为 Qt 5 目标
# 加入 autogen 包含目录，Qt5 构建会因找不到 ui_mainwindow.h 而失败。
# qt5_wrap_ui / qt6_wrap_ui 在 CMake 3.x 与 4.x 上行为一致。
set(DEMO_UI_FILES
    mainwindow.ui
    dialog.ui
    form.ui
    demodialog.ui
)

if(WINFRAMELESS_QT_MAJOR EQUAL 6)
    # imported target 与 qt6_wrap_ui 都只在本目录的 find_package 之后可见；
    # 库在 src/ 里查找 Qt，这里按同一主版本再查一次（命中缓存，无额外开销）。
    find_package(Qt6 REQUIRED COMPONENTS Widgets)
    qt6_wrap_ui(DEMO_UI_HEADERS ${DEMO_UI_FILES})
else()
    find_package(Qt5 5.9 REQUIRED COMPONENTS Widgets)
    qt5_wrap_ui(DEMO_UI_HEADERS ${DEMO_UI_FILES})
endif()

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC OFF)

add_executable(WinFramelessDemo WIN32
    main.cpp
    mainwindow.cpp
    mainwindow.h
    dialog.cpp
    dialog.h
    form.cpp
    form.h
    demodialog.cpp
    demodialog.h
    ${DEMO_UI_FILES}
    ${DEMO_UI_HEADERS}
)

# qt*_wrap_ui 生成到当前二进制目录，源码里的 #include "ui_*.h" 需要它。
target_include_directories(WinFramelessDemo PRIVATE ${CMAKE_CURRENT_BINARY_DIR})

target_link_libraries(WinFramelessDemo PRIVATE WinFrameless::WinFrameless)

# 共享库构建时把 DLL 拷到 exe 同目录，否则运行即 0xc0000135。
winframeless_copy_runtime_deps(WinFramelessDemo)
