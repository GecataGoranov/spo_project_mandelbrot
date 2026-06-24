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

mandelbrot_enable_warnings(mandelbrot_core)

add_executable(mandelbrot
    main.cpp
)

target_link_libraries(mandelbrot
    PRIVATE
        mandelbrot_core
)

mandelbrot_enable_warnings(mandelbrot)
