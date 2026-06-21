#include "mandelbrot/mandelbrot.hpp"
#include "test_support.hpp"

#include <limits>
#include <stdexcept>

using mandelbrot::calculate_iterations;

TEST_CASE(origin_reaches_iteration_limit,
          "pixel calculation: origin remains bounded")
{
    EXPECT_EQ(calculate_iterations(0.0, 0.0, 100), 100);
}

TEST_CASE(negative_one_reaches_iteration_limit,
          "pixel calculation: c = -1 remains bounded")
{
    EXPECT_EQ(calculate_iterations(-1.0, 0.0, 75), 75);
}

TEST_CASE(real_two_escapes_after_two_iterations,
          "pixel calculation: c = 2 escapes after two iterations")
{
    EXPECT_EQ(calculate_iterations(2.0, 0.0, 100), 2);
}

TEST_CASE(real_one_escapes_after_three_iterations,
          "pixel calculation: c = 1 escapes after three iterations")
{
    EXPECT_EQ(calculate_iterations(1.0, 0.0, 100), 3);
}

TEST_CASE(iteration_limit_is_respected,
          "pixel calculation: maximum iteration limit is respected")
{
    EXPECT_EQ(calculate_iterations(1.0, 0.0, 2), 2);
}

TEST_CASE(pixel_rejects_invalid_iteration_limit,
          "pixel calculation: non-positive limit is rejected")
{
    EXPECT_THROW(calculate_iterations(0.0, 0.0, 0), std::invalid_argument);
    EXPECT_THROW(calculate_iterations(0.0, 0.0, -1), std::invalid_argument);
}

TEST_CASE(pixel_rejects_non_finite_coordinates,
          "pixel calculation: non-finite coordinates are rejected")
{
    const double infinity = std::numeric_limits<double>::infinity();
    const double nan = std::numeric_limits<double>::quiet_NaN();

    EXPECT_THROW(calculate_iterations(infinity, 0.0, 10),
                 std::invalid_argument);
    EXPECT_THROW(calculate_iterations(0.0, -infinity, 10),
                 std::invalid_argument);
    EXPECT_THROW(calculate_iterations(nan, 0.0, 10), std::invalid_argument);
}

