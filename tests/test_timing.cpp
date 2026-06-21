#include "mandelbrot/mandelbrot.hpp"
#include "test_support.hpp"

#include <array>
#include <chrono>
#include <cstdint>

using mandelbrot::CalculationResult;
using mandelbrot::Config;
using mandelbrot::Strategy;
using mandelbrot::calculate;
using mandelbrot::checksum;

namespace {

using Clock = std::chrono::steady_clock;

constexpr auto smoke_timeout = std::chrono::seconds(5);

} // namespace

TEST_CASE(measured_time_is_positive_and_inside_external_measurement,
          "timing: reported duration measures the calculation interval")
{
    const Config config{320, 240, 128, {-2.0, 1.0, -1.2, 1.2}};
    const Clock::time_point external_start = Clock::now();
    const CalculationResult result =
        calculate(config, Strategy::sequential, 1, 4);
    const auto external_elapsed = Clock::now() - external_start;

    EXPECT_TRUE(result.elapsed.count() > 0);
    EXPECT_TRUE(result.elapsed <= external_elapsed);
    EXPECT_TRUE(result.elapsed < smoke_timeout);
}

TEST_CASE(all_modes_finish_small_timed_workload,
          "timing: every strategy and representative thread count finishes promptly")
{
    const Config config{360, 240, 160, {-2.0, 1.0, -1.2, 1.2}};
    const std::uint64_t expected =
        checksum(calculate(config, Strategy::sequential, 1, 4).image);

    for (const Strategy strategy : {
             Strategy::sequential,
             Strategy::static_block,
             Strategy::static_cyclic,
             Strategy::dynamic
         }) {
        for (const std::size_t thread_count :
             std::array<std::size_t, 3>{1, 2, 4}) {
            const CalculationResult result =
                calculate(config, strategy, thread_count, 8);
            EXPECT_EQ(checksum(result.image), expected);
            EXPECT_TRUE(result.elapsed.count() > 0);
            EXPECT_TRUE(result.elapsed < smoke_timeout);
        }
    }
}
