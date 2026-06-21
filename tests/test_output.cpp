#include "mandelbrot/mandelbrot.hpp"
#include "test_support.hpp"

#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>

using mandelbrot::Image;
using mandelbrot::write_ppm;

namespace {

std::filesystem::path temporary_file(const std::string& name)
{
    return std::filesystem::temp_directory_path() / name;
}

std::string read_file(const std::filesystem::path& path)
{
    std::ifstream input(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(input),
            std::istreambuf_iterator<char>()};
}

} // namespace

TEST_CASE(ppm_output_contains_header_and_grayscale_pixels,
          "PPM output: binary file has a valid header and expected pixels")
{
    const std::filesystem::path path =
        temporary_file("mandelbrot_parallel_test_output.ppm");
    const Image image{2, 2, {10, 0, 5, 9}};

    write_ppm(image, 10, path);
    const std::string contents = read_file(path);
    std::filesystem::remove(path);

    const std::string header = "P6\n2 2\n255\n";
    EXPECT_EQ(contents.substr(0, header.size()), header);
    EXPECT_EQ(contents.size(), header.size() + std::size_t{12});

    EXPECT_EQ(static_cast<unsigned char>(contents.at(header.size())), 0);
    EXPECT_EQ(static_cast<unsigned char>(contents.at(header.size() + 3)), 255);
    EXPECT_EQ(static_cast<unsigned char>(contents.at(header.size() + 6)), 128);
    EXPECT_EQ(static_cast<unsigned char>(contents.at(header.size() + 9)), 26);
}

TEST_CASE(ppm_output_rejects_malformed_images,
          "PPM output: mismatched dimensions are rejected")
{
    EXPECT_THROW(write_ppm({2, 2, {1, 2}}, 10, temporary_file("unused.ppm")),
                 std::invalid_argument);
}

TEST_CASE(ppm_output_rejects_invalid_iteration_limit,
          "PPM output: non-positive maximum iteration count is rejected")
{
    EXPECT_THROW(write_ppm({1, 1, {0}}, 0, temporary_file("unused.ppm")),
                 std::invalid_argument);
}

TEST_CASE(ppm_output_rejects_invalid_pixel_values,
          "PPM output: values outside the configured range are rejected")
{
    const std::filesystem::path path =
        temporary_file("mandelbrot_parallel_invalid_pixel.ppm");
    EXPECT_THROW(write_ppm({1, 1, {11}}, 10, path), std::invalid_argument);
    std::filesystem::remove(path);
}

TEST_CASE(ppm_output_reports_open_failures,
          "PPM output: an invalid destination path is reported")
{
    EXPECT_THROW(write_ppm({1, 1, {1}},
                           10,
                           temporary_file("missing_directory")
                               / "cannot_write.ppm"),
                 std::runtime_error);
}

