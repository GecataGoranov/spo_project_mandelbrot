#!/usr/bin/env bash

set -euo pipefail

project_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
build_dir="${project_dir}/build-release"

export CCACHE_DISABLE="${CCACHE_DISABLE:-1}"

if [[ -n "${MANDELBROT_PERFORMANCE_BINARY:-}" ]]; then
    "${MANDELBROT_PERFORMANCE_BINARY}"
    exit 0
fi

cmake -S "${project_dir}" -B "${build_dir}" -DCMAKE_BUILD_TYPE=Release
cmake --build "${build_dir}" --target mandelbrot_performance_tests

"${build_dir}/benchmarks/mandelbrot_performance_tests"
