cmake_minimum_required(VERSION 3.20)

project(mandelbrot_parallel LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

function(mandelbrot_enable_warnings target_name)
    if(MSVC)
        target_compile_options(${target_name} PRIVATE /W4)
    else()
        target_compile_options(${target_name} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

include(CTest)

add_subdirectory(src)
add_subdirectory(benchmarks)

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
