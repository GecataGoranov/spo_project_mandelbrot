#!/usr/bin/env bash

set -euo pipefail

project_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
build_dir="${project_dir}/build-release"
timestamp="$(date +%Y%m%d_%H%M%S)"
output_file="${1:-${project_dir}/results/raw/benchmark_${timestamp}.csv}"
machine_info_file="$(dirname "${output_file}")/machine_info_${timestamp}.txt"

export CCACHE_DISABLE="${CCACHE_DISABLE:-1}"

width="${MANDELBROT_WIDTH:-3840}"
height="${MANDELBROT_HEIGHT:-2160}"
iterations="${MANDELBROT_ITERATIONS:-256}"
repetitions="${MANDELBROT_REPETITIONS:-5}"

read -r -a thread_counts <<<"${MANDELBROT_THREADS:-1 2 4 6 8 10 12 14 16 20 24 32}"
read -r -a granularities <<<"${MANDELBROT_GRANULARITIES:-1 4 16 64}"
read -r -a modes <<<"${MANDELBROT_MODES:-static-block static-cyclic dynamic}"
read -r -a regions <<<"${MANDELBROT_REGIONS:-full boundary exterior}"

mkdir -p "$(dirname "${output_file}")"

if [[ -n "${MANDELBROT_BINARY:-}" ]]; then
    binary="${MANDELBROT_BINARY}"
else
    cmake -S "${project_dir}" -B "${build_dir}" -DCMAKE_BUILD_TYPE=Release
    cmake --build "${build_dir}" --target mandelbrot
    binary="${build_dir}/src/mandelbrot"
fi

"${project_dir}/scripts/collect_machine_info.sh" >"${machine_info_file}"

printf '%s\n' \
    'label,repetition,mode,threads,granularity,width,height,max_iterations,min_real,max_real,min_imaginary,max_imaginary,elapsed_ms,checksum' \
    >"${output_file}"

region_arguments() {
    case "$1" in
        full)
            printf '%s\n' '--min-real' '-2.0' '--max-real' '1.0' \
                '--min-imaginary' '-1.2' '--max-imaginary' '1.2'
            ;;
        boundary)
            printf '%s\n' '--min-real' '-0.80' '--max-real' '-0.70' \
                '--min-imaginary' '0.05' '--max-imaginary' '0.15'
            ;;
        exterior)
            printf '%s\n' '--min-real' '0.50' '--max-real' '1.00' \
                '--min-imaginary' '0.70' '--max-imaginary' '1.20'
            ;;
        *)
            printf 'Unknown benchmark region: %s\n' "$1" >&2
            exit 1
            ;;
    esac
}

run_case() {
    local region="$1"
    local mode="$2"
    local threads="$3"
    local granularity="$4"
    local region_args=()

    mapfile -t region_args < <(region_arguments "${region}")

    "${binary}" \
        --label "${region}" \
        --mode "${mode}" \
        --threads "${threads}" \
        --granularity "${granularity}" \
        --width "${width}" \
        --height "${height}" \
        --iterations "${iterations}" \
        --repeat "${repetitions}" \
        --csv \
        --no-header \
        "${region_args[@]}" \
        >>"${output_file}"
}

for region in "${regions[@]}"; do
    printf 'Running sequential baseline for region=%s\n' "${region}"
    run_case "${region}" sequential 1 1

    for mode in "${modes[@]}"; do
        for threads in "${thread_counts[@]}"; do
            for granularity in "${granularities[@]}"; do
                printf 'Running region=%s mode=%s threads=%s granularity=%s\n' \
                    "${region}" "${mode}" "${threads}" "${granularity}"
                run_case "${region}" "${mode}" "${threads}" "${granularity}"
            done
        done
    done
done

printf '\nRaw measurements: %s\n' "${output_file}"
printf 'Machine information: %s\n' "${machine_info_file}"
printf 'Generate summaries and plots with:\n'
printf '  ./scripts/plot_results.py %q\n' "${output_file}"
