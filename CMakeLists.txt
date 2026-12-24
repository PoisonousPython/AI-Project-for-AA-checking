cmake_minimum_required(VERSION 3.16)
project(aacheck LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(WIN32)
    add_executable(aacheck
        src/main.cpp
        src/aacheck.cpp
        src/process_win32.cpp
        src/gpu_win32.cpp
    )
    target_include_directories(aacheck PRIVATE src)
    target_link_libraries(aacheck PRIVATE dxgi d3d9 d3d11)
    if(MINGW)
        target_compile_options(aacheck PRIVATE -Wall -Wextra -Wpedantic)
        target_link_options(aacheck PRIVATE -static -static-libgcc -static-libstdc++ -municode)
    endif()
else()
    add_executable(aacheck_tests tests/aacheck_tests.cpp src/aacheck.cpp)
    target_include_directories(aacheck_tests PRIVATE src)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(aacheck_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    enable_testing()
    add_test(NAME aacheck_tests COMMAND aacheck_tests)
endif()
