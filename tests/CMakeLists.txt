# 由根 CMakeLists 通过 add_subdirectory(tests) 引入。
add_executable(WinFramelessTests main.cpp)
target_link_libraries(WinFramelessTests PRIVATE WinFrameless::WinFrameless)
winframeless_copy_runtime_deps(WinFramelessTests)

add_test(NAME winframeless-tests COMMAND WinFramelessTests)
