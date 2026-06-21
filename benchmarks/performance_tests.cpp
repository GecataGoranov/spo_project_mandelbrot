#include "mandelbrot/mandelbrot.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

namespace {

using mandelbrot::CalculationResult;
using mandelbrot::Config;
using mandelbrot::Strategy;

struct Measurement {
    Strategy strategy;
    std::size_t thread_count;
    double milliseconds;
    double speedup;
};

std::size_t size_from_environment(const char* name, std::size_t fallback)
{
    const char* value = std::getenv(name);
    if (value == nullptr) {
        return fallback;
    }

    const std::string text(value);
    std::size_t parsed_characters = 0;
    const unsigned long long parsed = std::stoull(text, &parsed_characters);
    if (parsed_characters != text.size() || parsed == 0) {
        throw std::invalid_argument(std::string(name)
                                    + " must be a positive integer");
    }

    return static_cast<std::size_t>(parsed);
}

double double_from_environment(const char* name, double fallback)
{
    const char* value = std::getenv(name);
    if (value == nullptr) {
        return fallback;
    }

    const std::string text(value);
    std::size_t parsed_characters = 0;
    const double parsed = std::stod(text, &parsed_characters);
    if (parsed_characters != text.size() || !std::isfinite(parsed)
        || parsed <= 0.0) {
        throw std::invalid_argument(std::string(name)
                                    + " must be a positive number");
    }

    return parsed;
}

std::vector<std::size_t> representative_thread_counts()
{
    const unsigned int reported_count = std::thread::hardware_concurrency();
    const std::size_t available_threads =
        reported_count == 0 ? 4 : reported_count;

    std::vector<std::size_t> counts;
    for (const std::size_t candidate :
         std::array<std::size_t, 5>{1, 2, 4, 8, 16}) {
        if (candidate <= available_threads) {
            counts.push_back(candidate);
        }
    }

    if (counts.back() != available_threads) {
        counts.push_back(available_threads);
    }

    return counts;
}

double run_best_of(const Config& config,
                   Strategy strategy,
                   std::size_t thread_count,
                   std::size_t granularity,
                   std::size_t repetitions,
                   std::uint64_t expected_checksum)
{
    double best_milliseconds = std::numeric_limits<double>::infinity();

    for (std::size_t repetition = 0; repetition < repetitions; ++repetition) {
        const CalculationResult result =
            mandelbrot::calculate(config, strategy, thread_count, granularity);
        if (mandelbrot::checksum(result.image) != expected_checksum) {
            throw std::runtime_error("calculation checksum changed");
        }

        const double milliseconds =
            std::chrono::duration<double, std::milli>(result.elapsed).count();
        if (!(milliseconds > 0.0)) {
            throw std::runtime_error("measured duration is not positive");
        }

        best_milliseconds = std::min(best_milliseconds, milliseconds);
    }

    return best_milliseconds;
}

const Measurement& measurement_for(const std::vector<Measurement>& measurements,
                                   Strategy strategy,
                                   std::size_t thread_count)
{
    const auto found =
        std::find_if(measurements.begin(),
                     measurements.end(),
                     [=](const Measurement& measurement) {
                         return measurement.strategy == strategy
                             && measurement.thread_count == thread_count;
                     });
    if (found == measurements.end()) {
        throw std::runtime_error("required measurement is missing");
    }

    return *found;
}

void require(bool condition, std::string message)
{
    if (!condition) {
        throw std::runtime_error(std::move(message));
    }
}

} // namespace

int main()
{
    try {
        const std::size_t width =
            size_from_environment("MANDELBROT_PERF_WIDTH", 1600);
        const std::size_t height =
            size_from_environment("MANDELBROT_PERF_HEIGHT", 1000);
        const std::size_t max_iterations =
            size_from_environment("MANDELBROT_PERF_ITERATIONS", 512);
        const std::size_t granularity =
            size_from_environment("MANDELBROT_PERF_GRANULARITY", 16);
        const std::size_t repetitions =
            size_from_environment("MANDELBROT_PERF_REPETITIONS", 3);
        const double maximum_seconds =
            double_from_environment("MANDELBROT_PERF_MAX_SECONDS", 60.0);
        const double minimum_target_speedup =
            double_from_environment("MANDELBROT_PERF_MIN_SPEEDUP", 1.15);

        require(max_iterations
                    <= static_cast<std::size_t>(
                        std::numeric_limits<int>::max()),
                "MANDELBROT_PERF_ITERATIONS is too large");

        const Config config{
            width,
            height,
            static_cast<int>(max_iterations),
            {-2.0, 1.0, -1.2, 1.2}
        };
        const std::vector<std::size_t> thread_counts =
            representative_thread_counts();

        const CalculationResult reference =
            mandelbrot::calculate(config, Strategy::sequential, 1, 1);
        const std::uint64_t expected_checksum =
            mandelbrot::checksum(reference.image);
        const double baseline =
            run_best_of(config,
                        Strategy::sequential,
                        1,
                        1,
                        repetitions,
                        expected_checksum);

        require(baseline < maximum_seconds * 1000.0,
                "sequential baseline exceeded the configured time limit");

        std::vector<Measurement> measurements = {
            {Strategy::sequential, 1, baseline, 1.0}
        };

        for (const Strategy strategy : {
                 Strategy::static_block,
                 Strategy::static_cyclic,
                 Strategy::dynamic
             }) {
            for (const std::size_t thread_count : thread_counts) {
                const double milliseconds =
                    run_best_of(config,
                                strategy,
                                thread_count,
                                granularity,
                                repetitions,
                                expected_checksum);
                require(milliseconds < maximum_seconds * 1000.0,
                        std::string(mandelbrot::strategy_name(strategy))
                            + " exceeded the configured time limit");
                require(milliseconds <= baseline * 3.0,
                        std::string(mandelbrot::strategy_name(strategy))
                            + " is unexpectedly slower than sequential");

                measurements.push_back(
                    {strategy, thread_count, milliseconds, baseline / milliseconds});
            }
        }

        std::cout << "strategy,threads,width,height,max_iterations,granularity,"
                     "repetitions,best_ms,speedup\n";
        std::cout << std::fixed << std::setprecision(3);
        for (const Measurement& measurement : measurements) {
            std::cout << mandelbrot::strategy_name(measurement.strategy) << ','
                      << measurement.thread_count << ',' << width << ','
                      << height << ',' << max_iterations << ',' << granularity
                      << ',' << repetitions << ',' << measurement.milliseconds
                      << ',' << measurement.speedup << '\n';
        }

        const std::size_t target_threads =
            std::min(std::size_t{4}, thread_counts.back());
        if (target_threads > 1) {
            for (const Strategy strategy : {
                     Strategy::static_cyclic,
                     Strategy::dynamic
                 }) {
                const Measurement& target =
                    measurement_for(measurements, strategy, target_threads);
                require(target.speedup >= minimum_target_speedup,
                        std::string(mandelbrot::strategy_name(strategy))
                            + " did not reach the minimum expected speedup of "
                            + std::to_string(minimum_target_speedup) + " at "
                            + std::to_string(target_threads) + " threads");
            }
        }

        std::cout << "\nPerformance expectations satisfied.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Performance test failed: " << error.what() << '\n';
        return 1;
    }
}
