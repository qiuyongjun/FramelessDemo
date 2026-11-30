cmake_minimum_required(VERSION 3.16)

# 顶层工程：只负责组织子目录，版本号由 src/winframeless.h 提供（单一出处）。
project(WinFrameless LANGUAGES CXX)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(WINFRAMELESS_IS_TOP_LEVEL ON)
else()
    set(WINFRAMELESS_IS_TOP_LEVEL OFF)
endif()

option(WINFRAMELESS_BUILD_EXAMPLES "Build the WinFrameless demo application"
       ${WINFRAMELESS_IS_TOP_LEVEL})
option(WINFRAMELESS_BUILD_TESTS "Build the WinFrameless tests"
       ${WINFRAMELESS_IS_TOP_LEVEL})

add_subdirectory(src)

if(WINFRAMELESS_BUILD_EXAMPLES)
    add_subdirectory(examples/demo)
    add_subdirectory(examples/minimal)
endif()

if(WINFRAMELESS_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
