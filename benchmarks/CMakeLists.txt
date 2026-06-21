option(
    MANDELBROT_REGISTER_PERFORMANCE_TESTS
    "Register the heavier scalability suite with CTest"
    OFF
)

add_executable(mandelbrot_performance_tests
    performance_tests.cpp
)

target_link_libraries(mandelbrot_performance_tests
    PRIVATE
        mandelbrot_core
)

target_compile_options(mandelbrot_performance_tests
    PRIVATE
        -Wall
        -Wextra
        -Wpedantic
)

if(BUILD_TESTING AND MANDELBROT_REGISTER_PERFORMANCE_TESTS)
    add_test(
        NAME mandelbrot_performance_tests
        COMMAND mandelbrot_performance_tests
    )

    set_tests_properties(mandelbrot_performance_tests
        PROPERTIES
            LABELS "performance"
            TIMEOUT 180
    )
endif()

