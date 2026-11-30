cmake_minimum_required(VERSION 3.16)

project(FramelessHelper VERSION 1.0.0 LANGUAGES CXX)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

# 优先使用 Qt 6；没有时回退到 Qt 5.9+，避免依赖 Qt 5.15 才引入的版本无关包名。
# 记录实际选中的主版本：导出目标的 INTERFACE_LINK_LIBRARIES 里写死了 Qt6::Widgets
# 或 Qt5::Widgets，消费端必须按同一版本 find_package，否则会缺目标。
find_package(Qt6 COMPONENTS Widgets QUIET)
if(Qt6_FOUND)
    set(FRAMELESSHELPER_QT_TARGET Qt6::Widgets)
    set(FRAMELESSHELPER_QT_MAJOR 6)
else()
    find_package(Qt5 5.9 REQUIRED COMPONENTS Widgets)
    set(FRAMELESSHELPER_QT_TARGET Qt5::Widgets)
    set(FRAMELESSHELPER_QT_MAJOR 5)
endif()

add_library(FramelessHelper STATIC
    FramelessHelper.cpp
    FramelessHelper.h
)
add_library(FramelessHelper::FramelessHelper ALIAS FramelessHelper)

target_compile_features(FramelessHelper PUBLIC cxx_std_11)
set_target_properties(FramelessHelper PROPERTIES
    CXX_EXTENSIONS OFF
    AUTOMOC ON
)

target_link_libraries(FramelessHelper PUBLIC ${FRAMELESSHELPER_QT_TARGET})

if(WIN32)
    target_link_libraries(FramelessHelper PRIVATE dwmapi user32)
endif()

# 源码含中文注释与字符串，避免 MSVC 按本地代码页解析。
if(MSVC)
    target_compile_options(FramelessHelper PRIVATE /utf-8)
elseif(MINGW)
    target_compile_options(FramelessHelper PRIVATE
        -finput-charset=UTF-8 -fexec-charset=UTF-8)
endif()

target_include_directories(FramelessHelper PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/FramelessHelper>
)

install(TARGETS FramelessHelper
    EXPORT FramelessHelperTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

install(FILES FramelessHelper.h
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/FramelessHelper
)

install(EXPORT FramelessHelperTargets
    FILE FramelessHelperTargets.cmake
    NAMESPACE FramelessHelper::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/FramelessHelper
)

configure_package_config_file(
    FramelessHelperConfig.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/FramelessHelperConfig.cmake
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/FramelessHelper
)

write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/FramelessHelperConfigVersion.cmake
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)

install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/FramelessHelperConfig.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/FramelessHelperConfigVersion.cmake
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/FramelessHelper
)
