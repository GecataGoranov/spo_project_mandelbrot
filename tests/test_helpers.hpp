#pragma once

#include "mandelbrot/mandelbrot.hpp"

#include <cstddef>

namespace test_helpers {

inline mandelbrot::Config small_config()
{
    return {41, 29, 96, {-2.0, 1.0, -1.2, 1.2}};
}

inline double reference_coordinate(std::size_t position,
                                   std::size_t size,
                                   double minimum,
                                   double maximum)
{
    if (size == 1) {
        return minimum;
    }

    return minimum
        + static_cast<double>(position) / static_cast<double>(size - 1)
            * (maximum - minimum);
}

inline int reference_iterations(double real,
                                double imaginary,
                                int max_iterations)
{
    double current_real = 0.0;
    double current_imaginary = 0.0;

    for (int iteration = 0; iteration < max_iterations; ++iteration) {
        const double next_real =
            current_real * current_real - current_imaginary * current_imaginary
            + real;
        current_imaginary =
            2.0 * current_real * current_imaginary + imaginary;
        current_real = next_real;

        if (current_real * current_real
                + current_imaginary * current_imaginary
            > 4.0) {
            return iteration + 1;
        }
    }

    return max_iterations;
}

inline mandelbrot::Image reference_image(const mandelbrot::Config& config)
{
    mandelbrot::Image image{
        config.width,
        config.height,
        std::vector<int>(config.width * config.height)
    };

    for (std::size_t row = 0; row < config.height; ++row) {
        const double imaginary =
            reference_coordinate(row,
                                 config.height,
                                 config.region.min_imaginary,
                                 config.region.max_imaginary);
        for (std::size_t column = 0; column < config.width; ++column) {
            const double real =
                reference_coordinate(column,
                                     config.width,
                                     config.region.min_real,
                                     config.region.max_real);
            image.at(row, column) =
                reference_iterations(real, imaginary, config.max_iterations);
        }
    }

    return image;
}

} // namespace test_helpers

