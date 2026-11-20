cmake_minimum_required(VERSION 3.16)

project(FramelessHelperTests LANGUAGES CXX)

add_subdirectory(../FramelessBase ${CMAKE_CURRENT_BINARY_DIR}/FramelessBase)

add_executable(FramelessHelperTests main.cpp)
target_link_libraries(FramelessHelperTests PRIVATE FramelessHelper::FramelessHelper)
