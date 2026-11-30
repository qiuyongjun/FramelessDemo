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

# 共享库构建时，Windows 只在 exe 同目录（及 PATH）里找 DLL，不会去 build/src。
# 不拷贝的话 ctest 与示例会以 0xc0000135（STATUS_DLL_NOT_FOUND）直接失败，
# 看起来像库坏了。每个可执行目标建好后调用一次即可。
function(winframeless_copy_runtime_deps target)
    if(BUILD_SHARED_LIBS)
        add_custom_command(TARGET ${target} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    $<TARGET_FILE:WinFrameless> $<TARGET_FILE_DIR:${target}>
            VERBATIM)
    endif()
endfunction()

# 源码（含示例与测试）里有中文字面量：所有目标统一按 UTF-8 解析。库自身在
# src/CMakeLists.txt 里也带一份，保证被单独 add_subdirectory 时同样正确。
if(MSVC)
    add_compile_options(/utf-8)
elseif(MINGW)
    add_compile_options(-finput-charset=UTF-8 -fexec-charset=UTF-8)
endif()

if(WINFRAMELESS_BUILD_EXAMPLES)
    add_subdirectory(examples/demo)
    add_subdirectory(examples/minimal)
    add_subdirectory(examples/dialog)
endif()

if(WINFRAMELESS_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
