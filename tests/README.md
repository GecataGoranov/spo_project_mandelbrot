# Tests

This directory contains automated correctness and short timing tests for:

- known points inside and outside the Mandelbrot set;
- invalid point coordinates and configuration values;
- stripe generation, including remainder rows and excessive task counts;
- identical output from sequential, static and dynamic calculations;
- image dimensions that do not divide evenly into tasks;
- more workers than image rows;
- deterministic repeated calculations;
- equal checksums for all calculation strategies.
- statistics for processed tasks, rows, pixels, completion times and dynamic
  queue access;
- valid PPM output and expected error handling;
- positive measured durations and prompt execution of each mode.

Run the regular suite with:

```bash
ctest --test-dir build --output-on-failure
```

The heavier timing comparisons live in `benchmarks/` because performance
measurements should not make the fast correctness suite sensitive to temporary
machine load. Small test fixtures belong in `data/`.
