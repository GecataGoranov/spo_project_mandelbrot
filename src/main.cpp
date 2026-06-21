#include "mandelbrot/mandelbrot.hpp"

#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <limits>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>

namespace {

using mandelbrot::CalculationResult;
using mandelbrot::Config;
using mandelbrot::Strategy;

struct Options {
    Config config;
    Strategy strategy = Strategy::sequential;
    std::size_t thread_count = 1;
    std::size_t granularity = 1;
    std::size_t repetitions = 1;
    std::string label = "custom";
    std::optional<std::filesystem::path> image_path;
    bool csv = false;
    bool csv_header = true;
    bool debug_stats = false;
};

void print_help(std::ostream& output)
{
    output
        << "Parallel Mandelbrot calculator\n\n"
        << "Usage:\n"
        << "  mandelbrot [options]\n\n"
        << "Calculation options:\n"
        << "  --mode MODE            sequential, static-block, static-cyclic or dynamic\n"
        << "  --threads N            Number of worker threads (default: 1)\n"
        << "  --granularity N        Number of row tasks per thread (default: 1)\n"
        << "  --width N              Image width in pixels (default: 800)\n"
        << "  --height N             Image height in pixels (default: 600)\n"
        << "  --iterations N         Maximum iterations per pixel (default: 256)\n"
        << "  --min-real X           Left boundary of the complex-plane region\n"
        << "  --max-real X           Right boundary of the complex-plane region\n"
        << "  --min-imaginary X      Lower boundary of the complex-plane region\n"
        << "  --max-imaginary X      Upper boundary of the complex-plane region\n"
        << "  --repeat N             Repeat the same calculation N times (default: 1)\n\n"
        << "Output options:\n"
        << "  --label TEXT           Short region label for CSV output\n"
        << "  --csv                  Print one CSV row per repetition\n"
        << "  --no-header            Omit the CSV header\n"
        << "  --write-image PATH     Write the last result as a grayscale PPM file\n"
        << "  --debug-stats          Print per-worker statistics to stderr\n"
        << "  --help                 Show this message\n";
}

std::string next_value(int& index, int argc, char* argv[])
{
    if (index + 1 >= argc) {
        throw std::invalid_argument(std::string("missing value after ")
                                    + argv[index]);
    }

    return argv[++index];
}

std::size_t parse_positive_size(const std::string& text,
                                const std::string& option)
{
    std::size_t parsed_characters = 0;
    unsigned long long value = 0;

    try {
        value = std::stoull(text, &parsed_characters);
    } catch (const std::exception&) {
        throw std::invalid_argument(option + " requires a positive integer");
    }

    if (text.empty() || text.front() == '-' || parsed_characters != text.size()
        || value == 0
        || value > std::numeric_limits<std::size_t>::max()) {
        throw std::invalid_argument(option + " requires a positive integer");
    }

    return static_cast<std::size_t>(value);
}

int parse_positive_int(const std::string& text, const std::string& option)
{
    const std::size_t value = parse_positive_size(text, option);
    if (value > static_cast<std::size_t>(std::numeric_limits<int>::max())) {
        throw std::invalid_argument(option + " value is too large");
    }

    return static_cast<int>(value);
}

double parse_double(const std::string& text, const std::string& option)
{
    std::size_t parsed_characters = 0;
    double value = 0.0;

    try {
        value = std::stod(text, &parsed_characters);
    } catch (const std::exception&) {
        throw std::invalid_argument(option + " requires a number");
    }

    if (parsed_characters != text.size()) {
        throw std::invalid_argument(option + " requires a number");
    }

    return value;
}

Strategy parse_strategy(const std::string& text)
{
    if (text == "sequential") {
        return Strategy::sequential;
    }
    if (text == "static-block") {
        return Strategy::static_block;
    }
    if (text == "static-cyclic") {
        return Strategy::static_cyclic;
    }
    if (text == "dynamic") {
        return Strategy::dynamic;
    }

    throw std::invalid_argument("unknown mode: " + text);
}

Options parse_options(int argc, char* argv[])
{
    Options options;

    for (int index = 1; index < argc; ++index) {
        const std::string argument = argv[index];

        if (argument == "--help") {
            print_help(std::cout);
            std::exit(0);
        } else if (argument == "--mode") {
            options.strategy = parse_strategy(next_value(index, argc, argv));
        } else if (argument == "--threads") {
            options.thread_count =
                parse_positive_size(next_value(index, argc, argv), argument);
        } else if (argument == "--granularity") {
            options.granularity =
                parse_positive_size(next_value(index, argc, argv), argument);
        } else if (argument == "--width") {
            options.config.width =
                parse_positive_size(next_value(index, argc, argv), argument);
        } else if (argument == "--height") {
            options.config.height =
                parse_positive_size(next_value(index, argc, argv), argument);
        } else if (argument == "--iterations") {
            options.config.max_iterations =
                parse_positive_int(next_value(index, argc, argv), argument);
        } else if (argument == "--min-real") {
            options.config.region.min_real =
                parse_double(next_value(index, argc, argv), argument);
        } else if (argument == "--max-real") {
            options.config.region.max_real =
                parse_double(next_value(index, argc, argv), argument);
        } else if (argument == "--min-imaginary") {
            options.config.region.min_imaginary =
                parse_double(next_value(index, argc, argv), argument);
        } else if (argument == "--max-imaginary") {
            options.config.region.max_imaginary =
                parse_double(next_value(index, argc, argv), argument);
        } else if (argument == "--repeat") {
            options.repetitions =
                parse_positive_size(next_value(index, argc, argv), argument);
        } else if (argument == "--label") {
            options.label = next_value(index, argc, argv);
            if (options.label.empty() || options.label.find(',') != std::string::npos) {
                throw std::invalid_argument(
                    "--label must be non-empty and must not contain commas");
            }
        } else if (argument == "--write-image") {
            options.image_path = next_value(index, argc, argv);
        } else if (argument == "--csv") {
            options.csv = true;
        } else if (argument == "--no-header") {
            options.csv_header = false;
        } else if (argument == "--debug-stats") {
            options.debug_stats = true;
        } else {
            throw std::invalid_argument("unknown option: " + argument);
        }
    }

    mandelbrot::validate_config(options.config);
    return options;
}

double milliseconds(std::chrono::nanoseconds duration)
{
    return std::chrono::duration<double, std::milli>(duration).count();
}

void print_csv_header()
{
    std::cout << "label,repetition,mode,threads,granularity,width,height,"
                 "max_iterations,min_real,max_real,min_imaginary,"
                 "max_imaginary,elapsed_ms,checksum\n";
}

void print_csv_row(const Options& options,
                   std::size_t repetition,
                   const CalculationResult& result,
                   std::uint64_t result_checksum)
{
    std::cout << options.label << ',' << repetition << ','
              << mandelbrot::strategy_name(options.strategy) << ','
              << options.thread_count << ',' << options.granularity << ','
              << options.config.width << ',' << options.config.height << ','
              << options.config.max_iterations << ',' << std::defaultfloat
              << std::setprecision(15)
              << options.config.region.min_real << ','
              << options.config.region.max_real << ','
              << options.config.region.min_imaginary << ','
              << options.config.region.max_imaginary << ',' << std::fixed
              << std::setprecision(3) << milliseconds(result.elapsed) << ','
              << result_checksum << '\n';
}

void print_human_result(const Options& options,
                        std::size_t repetition,
                        const CalculationResult& result,
                        std::uint64_t result_checksum)
{
    std::cout << "run=" << repetition
              << " mode=" << mandelbrot::strategy_name(options.strategy)
              << " threads=" << options.thread_count
              << " granularity=" << options.granularity << " size="
              << options.config.width << 'x' << options.config.height
              << " iterations=" << options.config.max_iterations
              << " elapsed_ms=" << std::fixed << std::setprecision(3)
              << milliseconds(result.elapsed) << " checksum=" << result_checksum
              << '\n';
}

void print_worker_stats(std::size_t repetition,
                        const CalculationResult& result)
{
    for (std::size_t worker = 0; worker < result.workers.size(); ++worker) {
        const mandelbrot::WorkerStats& stats = result.workers[worker];
        std::cerr << "worker_stats"
                  << " repetition=" << repetition << " worker=" << worker
                  << " tasks=" << stats.tasks_processed
                  << " rows=" << stats.rows_processed
                  << " pixels=" << stats.pixels_processed
                  << " finished_ms=" << std::fixed << std::setprecision(3)
                  << milliseconds(stats.finished_after_start)
                  << " queue_wait_ms=" << milliseconds(stats.queue_wait_time)
                  << '\n';
    }
}

} // namespace

int main(int argc, char* argv[])
{
    try {
        const Options options = parse_options(argc, argv);
        std::optional<CalculationResult> last_result;

        if (options.csv && options.csv_header) {
            print_csv_header();
        }

        for (std::size_t repetition = 1;
             repetition <= options.repetitions;
             ++repetition) {
            CalculationResult result =
                mandelbrot::calculate(options.config,
                                      options.strategy,
                                      options.thread_count,
                                      options.granularity);
            const std::uint64_t result_checksum =
                mandelbrot::checksum(result.image);

            if (options.csv) {
                print_csv_row(options, repetition, result, result_checksum);
            } else {
                print_human_result(options,
                                   repetition,
                                   result,
                                   result_checksum);
            }
            if (options.debug_stats) {
                print_worker_stats(repetition, result);
            }

            last_result = std::move(result);
        }

        if (options.image_path.has_value()) {
            mandelbrot::write_ppm(last_result->image,
                                  options.config.max_iterations,
                                  *options.image_path);
            std::cerr << "image_written=" << *options.image_path << '\n';
        }

        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << "\n"
                  << "Run with --help to see the available options.\n";
        return 1;
    }
}
