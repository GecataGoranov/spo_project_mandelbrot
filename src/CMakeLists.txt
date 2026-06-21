find_package(Threads REQUIRED)

add_library(mandelbrot_core
    mandelbrot.cpp
)

target_include_directories(mandelbrot_core
    PUBLIC
        ${PROJECT_SOURCE_DIR}/include
)

target_link_libraries(mandelbrot_core
    PUBLIC
        Threads::Threads
)

target_compile_options(mandelbrot_core
    PRIVATE
        -Wall
        -Wextra
        -Wpedantic
)

add_executable(mandelbrot
    main.cpp
)

target_link_libraries(mandelbrot
    PRIVATE
        mandelbrot_core
)

target_compile_options(mandelbrot
    PRIVATE
        -Wall
        -Wextra
        -Wpedantic
)
