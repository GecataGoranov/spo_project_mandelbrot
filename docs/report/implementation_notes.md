# Implementation Notes

## Purpose

The application calculates a matrix representing a selected region of the
Mandelbrot set. For every pixel it repeatedly evaluates:

```text
z(n + 1) = z(n) * z(n) + c
z(0) = 0
```

The result stored for a pixel is the number of iterations before the absolute
value of `z` exceeds `2`, or the configured maximum if the point remains
bounded.

## Parallel Model

The program uses a shared-memory SPMD model. The image is split into horizontal
row stripes. All worker threads execute the same pixel calculation function and
write to non-overlapping rows in one shared matrix.

The implemented modes are:

| Mode | Description |
|---|---|
| `sequential` | One worker calculates every stripe |
| `static-block` | Each thread receives a neighbouring block of stripes |
| `static-cyclic` | Thread `t` receives stripes `t`, `t + p`, `t + 2p`, ... |
| `dynamic` | Each free worker takes the next stripe from a shared index |

The dynamic mode protects only the shared task index with `std::mutex`. Pixel
calculation happens outside the critical section. The matrix itself does not
need a mutex because different tasks never contain the same rows.

## Granularity

For `p` threads and granularity coefficient `g`, the program creates up to
`p * g` stripes. A larger value can improve load balancing, but excessively
small tasks increase synchronization overhead in the dynamic mode.

## Measurement Scope

The measured duration starts immediately before worker execution and ends after
all worker threads are joined. Preparing the matrix, calculating its checksum,
printing output and writing a PPM image are outside the measured interval.

## Files

- `src/mandelbrot.cpp`: algorithm and parallel strategies;
- `src/main.cpp`: command-line parsing and output;
- `tests/`: correctness, output, timing and CLI checks;
- `benchmarks/performance_tests.cpp`: repeatable scalability guard;
- `scripts/run_benchmarks.sh`: final experiment matrix;
- `scripts/plot_results.py`: aggregation and charts.

