add_executable(mandelbrot_tests
    test_main.cpp
    test_calculation.cpp
    test_output.cpp
    test_pixel.cpp
    test_tasks.cpp
    test_timing.cpp
)

target_link_libraries(mandelbrot_tests
    PRIVATE
        mandelbrot_core
)

target_compile_options(mandelbrot_tests
    PRIVATE
        -Wall
        -Wextra
        -Wpedantic
)

add_test(
    NAME mandelbrot_tests
    COMMAND mandelbrot_tests
)

add_test(
    NAME mandelbrot_cli_tests
    COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/test_cli.sh $<TARGET_FILE:mandelbrot>
)

set_tests_properties(mandelbrot_tests
    PROPERTIES
        LABELS "unit;integration"
        TIMEOUT 30
)

set_tests_properties(mandelbrot_cli_tests
    PROPERTIES
        LABELS "integration"
        TIMEOUT 30
)
