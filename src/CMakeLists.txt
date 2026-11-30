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

add_library(WinFrameless STATIC
    winframeless.cpp
    winframeless.h
    winframeless_titlebar.cpp
    winframeless_titlebar.h
)
add_library(WinFrameless::WinFrameless ALIAS WinFrameless)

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

# 构建树与安装树使用同一个包含写法：#include <winframeless.h>
target_include_directories(WinFrameless PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

install(TARGETS WinFrameless
    EXPORT WinFramelessTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

install(FILES winframeless.h winframeless_titlebar.h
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
