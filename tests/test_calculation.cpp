#include "mandelbrot/mandelbrot.hpp"
#include "test_helpers.hpp"
#include "test_support.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <stdexcept>
#include <vector>

using mandelbrot::CalculationResult;
using mandelbrot::Config;
using mandelbrot::Image;
using mandelbrot::Strategy;
using mandelbrot::WorkerStats;
using mandelbrot::calculate;
using mandelbrot::checksum;

namespace {

std::size_t total_tasks(const CalculationResult& result)
{
    std::size_t count = 0;
    for (const WorkerStats& worker : result.workers) {
        count += worker.tasks_processed;
    }
    return count;
}

std::size_t total_rows(const CalculationResult& result)
{
    std::size_t count = 0;
    for (const WorkerStats& worker : result.workers) {
        count += worker.rows_processed;
    }
    return count;
}

std::size_t total_pixels(const CalculationResult& result)
{
    std::size_t count = 0;
    for (const WorkerStats& worker : result.workers) {
        count += worker.pixels_processed;
    }
    return count;
}

void expect_same_output_for_all_strategies(const Config& config,
                                           std::size_t thread_count,
                                           std::size_t granularity)
{
    const Image reference = test_helpers::reference_image(config);

    for (const Strategy strategy : {
             Strategy::sequential,
             Strategy::static_block,
             Strategy::static_cyclic,
             Strategy::dynamic
         }) {
        const CalculationResult result =
            calculate(config, strategy, thread_count, granularity);
        EXPECT_EQ(result.image, reference);
    }
}

} // namespace

TEST_CASE(image_access_reads_and_writes_pixels,
          "image: pixel access uses row and column coordinates")
{
    Image image{3, 2, std::vector<int>(6)};
    image.at(1, 2) = 42;

    EXPECT_EQ(image.iterations.at(5), 42);
    EXPECT_EQ(image.at(1, 2), 42);
}

TEST_CASE(image_access_checks_bounds,
          "image: out-of-range pixel access is rejected")
{
    const Image image{3, 2, std::vector<int>(6)};

    EXPECT_THROW(image.at(2, 0), std::out_of_range);
    EXPECT_THROW(image.at(0, 3), std::out_of_range);
}

TEST_CASE(strategy_names_are_stable,
          "strategies: stable names are available for CSV output")
{
    EXPECT_EQ(mandelbrot::strategy_name(Strategy::sequential), "sequential");
    EXPECT_EQ(mandelbrot::strategy_name(Strategy::static_block), "static-block");
    EXPECT_EQ(mandelbrot::strategy_name(Strategy::static_cyclic),
              "static-cyclic");
    EXPECT_EQ(mandelbrot::strategy_name(Strategy::dynamic), "dynamic");
}

TEST_CASE(sequential_output_matches_independent_reference,
          "sequential calculation: full image matches a reference implementation")
{
    const Config config = test_helpers::small_config();
    EXPECT_EQ(calculate(config, Strategy::sequential).image,
              test_helpers::reference_image(config));
}

TEST_CASE(all_strategies_match_reference_for_uneven_dimensions,
          "parallel calculation: strategies cover uneven dimensions correctly")
{
    expect_same_output_for_all_strategies({127, 93, 120, {-2.0, 1.0, -1.2, 1.2}},
                                          4,
                                          16);
}

TEST_CASE(all_strategies_match_for_representative_thread_and_granularity_values,
          "parallel calculation: representative p x g combinations are correct")
{
    const Config config = test_helpers::small_config();
    const Image reference = test_helpers::reference_image(config);

    for (const Strategy strategy : {
             Strategy::static_block,
             Strategy::static_cyclic,
             Strategy::dynamic
         }) {
        for (const std::size_t thread_count :
             std::array<std::size_t, 4>{1, 2, 4, 8}) {
            for (const std::size_t granularity :
                 std::array<std::size_t, 3>{1, 4, 16}) {
                EXPECT_EQ(calculate(config,
                                    strategy,
                                    thread_count,
                                    granularity)
                              .image,
                          reference);
            }
        }
    }
}

TEST_CASE(all_strategies_match_reference_for_single_pixel_dimension,
          "parallel calculation: one-column images are handled correctly")
{
    expect_same_output_for_all_strategies({1, 13, 40, {-2.0, 1.0, -1.2, 1.2}},
                                          4,
                                          4);
}

TEST_CASE(all_strategies_work_with_more_workers_than_rows,
          "parallel calculation: extra workers do not create empty tasks")
{
    expect_same_output_for_all_strategies({11, 7, 50, {-2.0, 1.0, -1.2, 1.2}},
                                          16,
                                          8);
}

TEST_CASE(all_strategies_are_deterministic,
          "parallel calculation: repeated runs produce identical checksums")
{
    const Config config = test_helpers::small_config();

    for (const Strategy strategy : {
             Strategy::sequential,
             Strategy::static_block,
             Strategy::static_cyclic,
             Strategy::dynamic
         }) {
        const std::uint64_t first =
            checksum(calculate(config, strategy, 4, 8).image);
        const std::uint64_t second =
            checksum(calculate(config, strategy, 4, 8).image);
        EXPECT_EQ(first, second);
    }
}

TEST_CASE(checksum_changes_when_a_pixel_changes,
          "checksum: a modified result matrix is detected")
{
    Image image{2, 2, {1, 2, 3, 4}};
    const std::uint64_t original = checksum(image);
    image.at(1, 1) = 5;

    EXPECT_NE(checksum(image), original);
}

TEST_CASE(checksum_rejects_mismatched_dimensions,
          "checksum: malformed images are rejected")
{
    EXPECT_THROW(checksum({3, 2, {1, 2, 3}}), std::invalid_argument);
}

TEST_CASE(sequential_statistics_cover_the_full_image,
          "statistics: sequential calculation reports complete work")
{
    const Config config = test_helpers::small_config();
    const CalculationResult result =
        calculate(config, Strategy::sequential, 1, 4);

    EXPECT_EQ(result.workers.size(), std::size_t{1});
    EXPECT_EQ(total_tasks(result), std::size_t{4});
    EXPECT_EQ(total_rows(result), config.height);
    EXPECT_EQ(total_pixels(result), config.width * config.height);
    EXPECT_TRUE(result.workers.front().finished_after_start <= result.elapsed);
}

TEST_CASE(static_statistics_cover_the_full_image,
          "statistics: static strategies report complete work")
{
    const Config config{80, 32, 100, {-2.0, 1.0, -1.2, 1.2}};

    for (const Strategy strategy : {
             Strategy::static_block,
             Strategy::static_cyclic
         }) {
        const CalculationResult result = calculate(config, strategy, 4, 2);
        EXPECT_EQ(result.workers.size(), std::size_t{4});
        EXPECT_EQ(total_tasks(result), std::size_t{8});
        EXPECT_EQ(total_rows(result), config.height);
        EXPECT_EQ(total_pixels(result), config.width * config.height);

        for (const WorkerStats& worker : result.workers) {
            EXPECT_EQ(worker.tasks_processed, std::size_t{2});
            EXPECT_EQ(worker.rows_processed, std::size_t{8});
            EXPECT_TRUE(worker.finished_after_start <= result.elapsed);
        }
    }
}

TEST_CASE(dynamic_statistics_cover_the_full_image,
          "statistics: dynamic strategy reports queue access and complete work")
{
    const Config config{80, 37, 100, {-2.0, 1.0, -1.2, 1.2}};
    const CalculationResult result = calculate(config, Strategy::dynamic, 4, 4);

    EXPECT_EQ(result.workers.size(), std::size_t{4});
    EXPECT_EQ(total_tasks(result), std::size_t{16});
    EXPECT_EQ(total_rows(result), config.height);
    EXPECT_EQ(total_pixels(result), config.width * config.height);

    for (const WorkerStats& worker : result.workers) {
        EXPECT_TRUE(worker.queue_wait_time.count() >= 0);
        EXPECT_TRUE(worker.finished_after_start <= result.elapsed);
    }
}

TEST_CASE(calculate_rejects_invalid_parallel_parameters,
          "calculation: zero threads and zero granularity are rejected")
{
    const Config config = test_helpers::small_config();

    EXPECT_THROW(calculate(config, Strategy::dynamic, 0, 4),
                 std::invalid_argument);
    EXPECT_THROW(calculate(config, Strategy::dynamic, 4, 0),
                 std::invalid_argument);
}

TEST_CASE(calculate_rejects_unknown_strategy,
          "calculation: an unknown strategy value is rejected")
{
    EXPECT_THROW(calculate(test_helpers::small_config(),
                           static_cast<Strategy>(999),
                           4,
                           4),
                 std::invalid_argument);
}
