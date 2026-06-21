#include "mandelbrot/mandelbrot.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <limits>
#include <mutex>
#include <stdexcept>
#include <thread>

namespace mandelbrot {

namespace {

using Clock = std::chrono::steady_clock;

std::size_t checked_pixel_count(const Image& image)
{
    if (image.height != 0
        && image.width > std::numeric_limits<std::size_t>::max() / image.height) {
        throw std::invalid_argument("image dimensions are too large");
    }

    return image.width * image.height;
}

double coordinate(std::size_t position,
                  std::size_t size,
                  double minimum,
                  double maximum)
{
    if (size == 1) {
        return minimum;
    }

    const double ratio =
        static_cast<double>(position) / static_cast<double>(size - 1);
    return minimum + ratio * (maximum - minimum);
}

void calculate_task(const Config& config,
                    const RowTask& task,
                    Image& image,
                    WorkerStats& stats)
{
    for (std::size_t row = task.first_row; row < task.past_last_row; ++row) {
        const double imaginary = coordinate(row,
                                            config.height,
                                            config.region.min_imaginary,
                                            config.region.max_imaginary);

        for (std::size_t column = 0; column < config.width; ++column) {
            const double real = coordinate(column,
                                           config.width,
                                           config.region.min_real,
                                           config.region.max_real);
            image.at(row, column) =
                calculate_iterations(real, imaginary, config.max_iterations);
        }
    }

    ++stats.tasks_processed;
    stats.rows_processed += task.past_last_row - task.first_row;
    stats.pixels_processed +=
        (task.past_last_row - task.first_row) * config.width;
}

void finish_worker(WorkerStats& stats, Clock::time_point start)
{
    stats.finished_after_start =
        std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now() - start);
}

} // namespace

bool RowTask::operator==(const RowTask& other) const
{
    return first_row == other.first_row
        && past_last_row == other.past_last_row;
}

int& Image::at(std::size_t row, std::size_t column)
{
    if (row >= height || column >= width) {
        throw std::out_of_range("pixel coordinates are outside the image");
    }

    return iterations.at(row * width + column);
}

const int& Image::at(std::size_t row, std::size_t column) const
{
    if (row >= height || column >= width) {
        throw std::out_of_range("pixel coordinates are outside the image");
    }

    return iterations.at(row * width + column);
}

bool Image::operator==(const Image& other) const
{
    return width == other.width
        && height == other.height
        && iterations == other.iterations;
}

std::string_view strategy_name(Strategy strategy)
{
    switch (strategy) {
    case Strategy::sequential:
        return "sequential";
    case Strategy::static_block:
        return "static-block";
    case Strategy::static_cyclic:
        return "static-cyclic";
    case Strategy::dynamic:
        return "dynamic";
    }

    throw std::invalid_argument("unknown calculation strategy");
}

void validate_config(const Config& config)
{
    if (config.width == 0 || config.height == 0) {
        throw std::invalid_argument("image dimensions must be positive");
    }
    if (config.height > std::numeric_limits<std::size_t>::max() / config.width) {
        throw std::invalid_argument("image dimensions are too large");
    }
    if (config.max_iterations <= 0) {
        throw std::invalid_argument("maximum iteration count must be positive");
    }

    const Region& region = config.region;
    if (!std::isfinite(region.min_real)
        || !std::isfinite(region.max_real)
        || !std::isfinite(region.min_imaginary)
        || !std::isfinite(region.max_imaginary)) {
        throw std::invalid_argument("region bounds must be finite");
    }
    if (region.min_real >= region.max_real
        || region.min_imaginary >= region.max_imaginary) {
        throw std::invalid_argument("region bounds must be increasing");
    }
}

int calculate_iterations(double real, double imaginary, int max_iterations)
{
    if (!std::isfinite(real) || !std::isfinite(imaginary)) {
        throw std::invalid_argument("point coordinates must be finite");
    }
    if (max_iterations <= 0) {
        throw std::invalid_argument("maximum iteration count must be positive");
    }

    double current_real = 0.0;
    double current_imaginary = 0.0;
    int iteration = 0;

    while (iteration < max_iterations
           && current_real * current_real
                   + current_imaginary * current_imaginary
               <= 4.0) {
        const double next_real =
            current_real * current_real - current_imaginary * current_imaginary
            + real;
        current_imaginary =
            2.0 * current_real * current_imaginary + imaginary;
        current_real = next_real;
        ++iteration;
    }

    return iteration;
}

std::vector<RowTask> make_row_tasks(std::size_t height,
                                    std::size_t requested_task_count)
{
    if (height == 0) {
        throw std::invalid_argument("image height must be positive");
    }
    if (requested_task_count == 0) {
        throw std::invalid_argument("task count must be positive");
    }

    const std::size_t task_count = std::min(height, requested_task_count);
    const std::size_t minimum_rows_per_task = height / task_count;
    const std::size_t longer_task_count = height % task_count;

    std::vector<RowTask> tasks;
    tasks.reserve(task_count);

    std::size_t first_row = 0;
    for (std::size_t index = 0; index < task_count; ++index) {
        const std::size_t row_count =
            minimum_rows_per_task + (index < longer_task_count ? 1 : 0);
        tasks.push_back({first_row, first_row + row_count});
        first_row += row_count;
    }

    return tasks;
}

CalculationResult calculate(const Config& config,
                            Strategy strategy,
                            std::size_t thread_count,
                            std::size_t granularity)
{
    validate_config(config);
    static_cast<void>(strategy_name(strategy));
    if (thread_count == 0) {
        throw std::invalid_argument("thread count must be positive");
    }
    if (granularity == 0) {
        throw std::invalid_argument("granularity must be positive");
    }

    std::size_t requested_task_count = config.height;
    if (granularity <= std::numeric_limits<std::size_t>::max() / thread_count) {
        requested_task_count = granularity * thread_count;
    }
    const std::vector<RowTask> tasks =
        make_row_tasks(config.height, requested_task_count);

    CalculationResult result;
    result.image = {config.width,
                    config.height,
                    std::vector<int>(config.width * config.height)};

    const std::size_t worker_count =
        strategy == Strategy::sequential ? 1 : thread_count;
    result.workers.resize(worker_count);

    const Clock::time_point start = Clock::now();

    if (strategy == Strategy::sequential) {
        for (const RowTask& task : tasks) {
            calculate_task(config, task, result.image, result.workers.front());
        }
        finish_worker(result.workers.front(), start);
    } else {
        std::vector<std::thread> threads;
        threads.reserve(thread_count);

        std::mutex next_task_mutex;
        std::size_t next_task_index = 0;

        for (std::size_t worker_index = 0;
             worker_index < thread_count;
             ++worker_index) {
            threads.emplace_back([&, worker_index] {
                WorkerStats& stats = result.workers[worker_index];

                if (strategy == Strategy::static_block) {
                    const std::size_t first_task =
                        worker_index * tasks.size() / thread_count;
                    const std::size_t past_last_task =
                        (worker_index + 1) * tasks.size() / thread_count;

                    for (std::size_t task_index = first_task;
                         task_index < past_last_task;
                         ++task_index) {
                        calculate_task(config,
                                       tasks[task_index],
                                       result.image,
                                       stats);
                    }
                } else if (strategy == Strategy::static_cyclic) {
                    for (std::size_t task_index = worker_index;
                         task_index < tasks.size();
                         task_index += thread_count) {
                        calculate_task(config,
                                       tasks[task_index],
                                       result.image,
                                       stats);
                    }
                } else if (strategy == Strategy::dynamic) {
                    while (true) {
                        std::size_t task_index = 0;
                        const Clock::time_point wait_start = Clock::now();
                        {
                            const std::lock_guard<std::mutex> lock(next_task_mutex);
                            stats.queue_wait_time +=
                                std::chrono::duration_cast<std::chrono::nanoseconds>(
                                    Clock::now() - wait_start);

                            if (next_task_index >= tasks.size()) {
                                break;
                            }
                            task_index = next_task_index++;
                        }

                        calculate_task(config,
                                       tasks[task_index],
                                       result.image,
                                       stats);
                    }
                } else {
                    throw std::invalid_argument("unknown calculation strategy");
                }

                finish_worker(stats, start);
            });
        }

        for (std::thread& thread : threads) {
            thread.join();
        }
    }

    result.elapsed =
        std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now() - start);
    return result;
}

std::uint64_t checksum(const Image& image)
{
    if (checked_pixel_count(image) != image.iterations.size()) {
        throw std::invalid_argument("image dimensions do not match pixel data");
    }

    constexpr std::uint64_t offset_basis = 1469598103934665603ULL;
    constexpr std::uint64_t prime = 1099511628211ULL;

    std::uint64_t value = offset_basis;
    const auto mix = [&](std::uint64_t part, std::uint64_t& state) {
        state ^= part;
        state *= prime;
    };

    mix(image.width, value);
    mix(image.height, value);
    for (const int iteration_count : image.iterations) {
        mix(static_cast<std::uint64_t>(iteration_count), value);
    }

    return value;
}

void write_ppm(const Image& image,
               int max_iterations,
               const std::filesystem::path& output_path)
{
    if (checked_pixel_count(image) != image.iterations.size()) {
        throw std::invalid_argument("image dimensions do not match pixel data");
    }
    if (max_iterations <= 0) {
        throw std::invalid_argument("maximum iteration count must be positive");
    }

    std::ofstream output(output_path, std::ios::binary);
    if (!output) {
        throw std::runtime_error("could not open output image");
    }

    output << "P6\n" << image.width << ' ' << image.height << "\n255\n";

    for (const int iteration_count : image.iterations) {
        if (iteration_count < 0 || iteration_count > max_iterations) {
            throw std::invalid_argument("pixel iteration count is invalid");
        }

        const unsigned char shade =
            iteration_count == max_iterations
                ? 0
                : static_cast<unsigned char>(
                      255 - (iteration_count * 255 / max_iterations));
        const char pixel[] = {
            static_cast<char>(shade),
            static_cast<char>(shade),
            static_cast<char>(shade)
        };
        output.write(pixel, sizeof(pixel));
    }

    if (!output) {
        throw std::runtime_error("could not write output image");
    }
}

} // namespace mandelbrot
