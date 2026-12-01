include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

# 版本号从公开头文件解析，避免 CMakeLists 与头文件各写一份导致漂移。
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/winframeless.h" WINFRAMELESS_HEADER)
foreach(_part MAJOR MINOR PATCH)
    string(REGEX MATCH "#define WINFRAMELESS_VERSION_${_part} ([0-9]+)"
           _match "${WINFRAMELESS_HEADER}")
    set(WINFRAMELESS_VERSION_${_part} "${CMAKE_MATCH_1}")
endforeach()
set(WINFRAMELESS_VERSION
    "${WINFRAMELESS_VERSION_MAJOR}.${WINFRAMELESS_VERSION_MINOR}.${WINFRAMELESS_VERSION_PATCH}")

# Qt 主版本选择：优先复用宿主工程已经找到的 Qt。宿主用 Qt 5、机器上又装了
# Qt 6 时，若在这里重新探测，会把两套 Qt 链进同一个二进制。
if(TARGET Qt6::Widgets)
    set(WINFRAMELESS_QT_TARGET Qt6::Widgets)
    set(WINFRAMELESS_QT_MAJOR 6)
elseif(TARGET Qt5::Widgets)
    set(WINFRAMELESS_QT_TARGET Qt5::Widgets)
    set(WINFRAMELESS_QT_MAJOR 5)
else()
    find_package(Qt6 COMPONENTS Widgets QUIET)
    if(Qt6_FOUND)
        set(WINFRAMELESS_QT_TARGET Qt6::Widgets)
        set(WINFRAMELESS_QT_MAJOR 6)
    else()
        find_package(Qt5 5.9 REQUIRED COMPONENTS Widgets)
        set(WINFRAMELESS_QT_TARGET Qt5::Widgets)
        set(WINFRAMELESS_QT_MAJOR 5)
    endif()
endif()

# Qt 的 imported target 只在 find_package 所在的目录可见，示例目录拿不到
# TARGET Qt6::Widgets；用 cache 变量把主版本传出去。
set(WINFRAMELESS_QT_MAJOR ${WINFRAMELESS_QT_MAJOR} CACHE INTERNAL "Qt major version used by WinFrameless" FORCE)

# 安装规则只在顶层工程默认开启：被 add_subdirectory / FetchContent 引入时，
# 消费方的 cmake --install 不应该顺带把本库装进它自己的安装树。
option(WINFRAMELESS_INSTALL "Generate install rules for WinFrameless"
       ${WINFRAMELESS_IS_TOP_LEVEL})

# 不写死 STATIC：尊重标准的 BUILD_SHARED_LIBS，需要 DLL 的接入方无需改源码。
add_library(WinFrameless
    winframeless.cpp
    winframeless.h
    winframeless_export.h
    winframeless_titlebar.cpp
    winframeless_titlebar.h
)
add_library(WinFrameless::WinFrameless ALIAS WinFrameless)

# 动态库需要显式导出符号：PUBLIC 的定义会随导出目标传给消费方，
# 让公开头文件在接入端展开为 Q_DECL_IMPORT。
if(BUILD_SHARED_LIBS)
    target_compile_definitions(WinFrameless PRIVATE WINFRAMELESS_LIBRARY)
    target_compile_definitions(WinFrameless PUBLIC WINFRAMELESS_SHARED)
endif()

target_compile_features(WinFrameless PUBLIC cxx_std_11)
set_target_properties(WinFrameless PROPERTIES
    CXX_EXTENSIONS OFF
    AUTOMOC ON
)

target_link_libraries(WinFrameless PUBLIC ${WINFRAMELESS_QT_TARGET})

if(WIN32)
    target_link_libraries(WinFrameless PRIVATE dwmapi user32)
endif()

# 源码含中文注释与字符串，避免 MSVC 按本地代码页解析。
if(MSVC)
    target_compile_options(WinFrameless PRIVATE /utf-8)
elseif(MINGW)
    target_compile_options(WinFrameless PRIVATE
        -finput-charset=UTF-8 -fexec-charset=UTF-8)
endif()

# 告警只作用于库自身，不污染接入方：Win32 位运算与 DPI 换算是隐式转换问题
# 的高发区，CI 日志里的编译告警是最便宜的防线。
if(MSVC)
    target_compile_options(WinFrameless PRIVATE /W4)
else()
    target_compile_options(WinFrameless PRIVATE -Wall -Wextra)
endif()

# 构建树与安装树使用同一个包含写法：#include <winframeless.h>
target_include_directories(WinFrameless PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

if(WINFRAMELESS_INSTALL)
    install(TARGETS WinFrameless
        EXPORT WinFramelessTargets
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    )

    install(FILES winframeless.h winframeless_export.h winframeless_titlebar.h
        DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
    )

    install(EXPORT WinFramelessTargets
        FILE WinFramelessTargets.cmake
        NAMESPACE WinFrameless::
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/WinFrameless
    )

    configure_package_config_file(
        WinFramelessConfig.cmake.in
        ${CMAKE_CURRENT_BINARY_DIR}/WinFramelessConfig.cmake
        INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/WinFrameless
    )

    write_basic_package_version_file(
        ${CMAKE_CURRENT_BINARY_DIR}/WinFramelessConfigVersion.cmake
        VERSION ${WINFRAMELESS_VERSION}
        COMPATIBILITY SameMajorVersion
    )

    install(FILES
        ${CMAKE_CURRENT_BINARY_DIR}/WinFramelessConfig.cmake
        ${CMAKE_CURRENT_BINARY_DIR}/WinFramelessConfigVersion.cmake
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/WinFrameless
    )

    install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/../LICENSE
        DESTINATION ${CMAKE_INSTALL_DATADIR}/WinFrameless
    )
endif()
