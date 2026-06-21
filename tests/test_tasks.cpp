#include "mandelbrot/mandelbrot.hpp"
#include "test_support.hpp"

#include <limits>
#include <stdexcept>
#include <vector>

using mandelbrot::Config;
using mandelbrot::RowTask;
using mandelbrot::make_row_tasks;
using mandelbrot::validate_config;

TEST_CASE(tasks_divide_even_height,
          "task generation: divisible image height produces equal stripes")
{
    const std::vector<RowTask> expected = {{0, 3}, {3, 6}, {6, 9}, {9, 12}};
    EXPECT_EQ(make_row_tasks(12, 4), expected);
}

TEST_CASE(tasks_distribute_remainder,
          "task generation: remainder rows are distributed without gaps")
{
    const std::vector<RowTask> expected = {{0, 4}, {4, 7}, {7, 10}};
    EXPECT_EQ(make_row_tasks(10, 3), expected);
}

TEST_CASE(task_count_is_capped_by_height,
          "task generation: there are no empty stripes")
{
    const std::vector<RowTask> expected = {
        {0, 1}, {1, 2}, {2, 3}, {3, 4}, {4, 5}
    };
    EXPECT_EQ(make_row_tasks(5, 20), expected);
}

TEST_CASE(tasks_cover_every_row_exactly_once,
          "task generation: uneven decomposition covers every row once")
{
    const std::vector<RowTask> tasks = make_row_tasks(127, 12);
    std::vector<int> coverage(127);

    for (const RowTask& task : tasks) {
        EXPECT_TRUE(task.first_row < task.past_last_row);
        for (std::size_t row = task.first_row; row < task.past_last_row; ++row) {
            ++coverage.at(row);
        }
    }

    for (const int covered : coverage) {
        EXPECT_EQ(covered, 1);
    }
}

TEST_CASE(tasks_reject_invalid_arguments,
          "task generation: zero rows and zero tasks are rejected")
{
    EXPECT_THROW(make_row_tasks(0, 1), std::invalid_argument);
    EXPECT_THROW(make_row_tasks(1, 0), std::invalid_argument);
}

TEST_CASE(valid_config_is_accepted,
          "configuration validation: a normal region is accepted")
{
    validate_config({800, 600, 256, {-2.0, 1.0, -1.2, 1.2}});
}

TEST_CASE(config_rejects_zero_dimensions,
          "configuration validation: zero dimensions are rejected")
{
    EXPECT_THROW(validate_config({0, 10, 10, {-2.0, 1.0, -1.0, 1.0}}),
                 std::invalid_argument);
    EXPECT_THROW(validate_config({10, 0, 10, {-2.0, 1.0, -1.0, 1.0}}),
                 std::invalid_argument);
}

TEST_CASE(config_rejects_invalid_iteration_limit,
          "configuration validation: non-positive iteration limit is rejected")
{
    EXPECT_THROW(validate_config({10, 10, 0, {-2.0, 1.0, -1.0, 1.0}}),
                 std::invalid_argument);
}

TEST_CASE(config_rejects_invalid_regions,
          "configuration validation: bounds must be finite and increasing")
{
    const double infinity = std::numeric_limits<double>::infinity();

    EXPECT_THROW(validate_config({10, 10, 10, {1.0, 1.0, -1.0, 1.0}}),
                 std::invalid_argument);
    EXPECT_THROW(validate_config({10, 10, 10, {2.0, 1.0, -1.0, 1.0}}),
                 std::invalid_argument);
    EXPECT_THROW(validate_config({10, 10, 10, {-2.0, 1.0, 1.0, -1.0}}),
                 std::invalid_argument);
    EXPECT_THROW(validate_config({10, 10, 10, {-infinity, 1.0, -1.0, 1.0}}),
                 std::invalid_argument);
}

TEST_CASE(config_rejects_pixel_count_overflow,
          "configuration validation: overflowing dimensions are rejected")
{
    const std::size_t maximum = std::numeric_limits<std::size_t>::max();
    EXPECT_THROW(validate_config({maximum, 2, 10, {-2.0, 1.0, -1.0, 1.0}}),
                 std::invalid_argument);
}

