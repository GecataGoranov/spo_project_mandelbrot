# Benchmarks

`mandelbrot_performance_tests` is the repeatable scalability check. It compares
the sequential baseline with static block, static cyclic and dynamic balancing.
The parallel modes are measured with representative thread counts up to the
number reported by the machine. The best duration is selected from several
repetitions, matching the course-project measurement rules.

Run it with:

```bash
./scripts/run_performance_tests.sh
```

The executable prints CSV data suitable for `results/raw/`. It checks:

- identical checksums for every measured mode;
- positive durations below a configurable safety limit;
- absence of severe parallel slowdowns;
- at least a modest speedup for static cyclic and dynamic balancing by four
  threads, when the machine exposes at least four logical processors.

The modest enforced threshold detects clear regressions without assuming an
idle machine. The expected result on the target Ryzen 7 5825U is a visibly
stronger improvement up to its eight physical cores and a smaller benefit from
additional logical threads.

Environment variables can adjust the scenario:

| Variable | Default |
|---|---:|
| `MANDELBROT_PERF_WIDTH` | `1600` |
| `MANDELBROT_PERF_HEIGHT` | `1000` |
| `MANDELBROT_PERF_ITERATIONS` | `512` |
| `MANDELBROT_PERF_GRANULARITY` | `16` |
| `MANDELBROT_PERF_REPETITIONS` | `3` |
| `MANDELBROT_PERF_MAX_SECONDS` | `60` |
| `MANDELBROT_PERF_MIN_SPEEDUP` | `1.15` |

For the final report, use five repetitions and save the output in
`results/raw/`. Increase the dimensions or iteration limit if the sequential
baseline is too short to provide stable measurements.

## Final Experiment Matrix

`scripts/run_benchmarks.sh` collects the larger data set for the report:

| Parameter | Default values |
|---|---|
| Image size | `3840x2160` |
| Iterations | `256` |
| Repetitions | `5` |
| Modes | `static-block`, `static-cyclic`, `dynamic` |
| Threads | `1, 2, 4, 6, 8, 10, 12, 14, 16, 20, 24, 32` |
| Granularity | `1, 4, 16, 64` |
| Regions | `full`, `boundary`, `exterior` |

The script also records the machine configuration beside the raw CSV file.
Writing an image is deliberately excluded from measured benchmark runs.
