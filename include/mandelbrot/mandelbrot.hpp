#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string_view>
#include <vector>

namespace mandelbrot {

enum class Strategy {
    sequential,
    static_block,
    static_cyclic,
    dynamic
};

struct Region {
    double min_real = -2.0;
    double max_real = 1.0;
    double min_imaginary = -1.2;
    double max_imaginary = 1.2;
};

struct Config {
    std::size_t width = 800;
    std::size_t height = 600;
    int max_iterations = 256;
    Region region;
};

struct RowTask {
    std::size_t first_row = 0;
    std::size_t past_last_row = 0;

    bool operator==(const RowTask& other) const;
};

struct Image {
    std::size_t width = 0;
    std::size_t height = 0;
    std::vector<int> iterations;

    int& at(std::size_t row, std::size_t column);
    const int& at(std::size_t row, std::size_t column) const;

    bool operator==(const Image& other) const;
};

struct WorkerStats {
    std::size_t tasks_processed = 0;
    std::size_t rows_processed = 0;
    std::size_t pixels_processed = 0;
    std::chrono::nanoseconds finished_after_start = {};
    std::chrono::nanoseconds queue_wait_time = {};
};

struct CalculationResult {
    Image image;
    std::vector<WorkerStats> workers;
    std::chrono::nanoseconds elapsed = {};
};

std::string_view strategy_name(Strategy strategy);

void validate_config(const Config& config);

int calculate_iterations(double real, double imaginary, int max_iterations);

std::vector<RowTask> make_row_tasks(std::size_t height,
                                    std::size_t requested_task_count);

CalculationResult calculate(const Config& config,
                            Strategy strategy,
                            std::size_t thread_count = 1,
                            std::size_t granularity = 1);

std::uint64_t checksum(const Image& image);

void write_ppm(const Image& image,
               int max_iterations,
               const std::filesystem::path& output_path);

} // namespace mandelbrot
