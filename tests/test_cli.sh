#!/usr/bin/env bash

set -euo pipefail

binary="$1"
temporary_dir="$(mktemp -d)"
trap 'rm -rf "${temporary_dir}"' EXIT

fail() {
    printf 'CLI test failed: %s\n' "$1" >&2
    exit 1
}

help_output="$("${binary}" --help)"
[[ "${help_output}" == *"Parallel Mandelbrot calculator"* ]] \
    || fail "--help does not print the program title"
[[ "${help_output}" == *"--mode MODE"* ]] \
    || fail "--help does not describe calculation modes"

if "${binary}" --mode unknown >"${temporary_dir}/out" 2>"${temporary_dir}/err"; then
    fail "unknown mode was accepted"
fi
grep -q "unknown mode" "${temporary_dir}/err" \
    || fail "unknown mode error was not explained"

if "${binary}" --threads -1 >"${temporary_dir}/out" 2>"${temporary_dir}/err"; then
    fail "negative thread count was accepted"
fi
grep -q "positive integer" "${temporary_dir}/err" \
    || fail "negative thread count error was not explained"

common_options=(
    --width 31
    --height 19
    --iterations 80
    --threads 4
    --granularity 4
    --label cli-test
)

sequential_row="$("${binary}" --mode sequential "${common_options[@]}" --csv --no-header)"
sequential_checksum="$(cut -d, -f14 <<<"${sequential_row}")"
[[ -n "${sequential_checksum}" ]] || fail "CSV checksum is missing"

for mode in static-block static-cyclic dynamic; do
    row="$("${binary}" --mode "${mode}" "${common_options[@]}" --csv --no-header)"
    checksum="$(cut -d, -f14 <<<"${row}")"
    [[ "${checksum}" == "${sequential_checksum}" ]] \
        || fail "${mode} checksum differs from sequential checksum"
done

header_and_rows="$("${binary}" --mode dynamic --repeat 3 "${common_options[@]}" --csv)"
[[ "$(wc -l <<<"${header_and_rows}")" -eq 4 ]] \
    || fail "--repeat 3 did not print one header and three CSV rows"
[[ "${header_and_rows}" == label,repetition,mode,* ]] \
    || fail "CSV header is missing or malformed"

image_path="${temporary_dir}/mandelbrot.ppm"
"${binary}" --mode dynamic "${common_options[@]}" \
    --csv --no-header --write-image "${image_path}" \
    >"${temporary_dir}/csv" 2>"${temporary_dir}/err"
[[ -s "${image_path}" ]] || fail "PPM file was not created"
[[ "$(head -c 2 "${image_path}")" == "P6" ]] || fail "PPM header is invalid"
grep -q "image_written=" "${temporary_dir}/err" \
    || fail "image output was not reported"

"${binary}" --mode dynamic "${common_options[@]}" \
    --csv --no-header --debug-stats \
    >"${temporary_dir}/csv" 2>"${temporary_dir}/stats"
[[ "$(grep -c "^worker_stats " "${temporary_dir}/stats")" -eq 4 ]] \
    || fail "debug statistics do not contain one line per worker"
grep -q "queue_wait_ms=" "${temporary_dir}/stats" \
    || fail "dynamic queue wait time is missing"

printf 'CLI integration checks passed.\n'
