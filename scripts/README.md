# Scripts

The automation scripts live here:

- `run_performance_tests.sh` builds and executes the scalability checks;
- `run_benchmarks.sh` executes the full final-report benchmark matrix;
- `collect_machine_info.sh` records CPU, memory, operating system and compiler
  information;
- `plot_results.py` selects the best measured duration, calculates speedup and
  efficiency, writes an aggregated CSV file and generates SVG charts.

`run_benchmarks.sh` accepts an optional output path:

```bash
./scripts/run_benchmarks.sh results/raw/my_measurements.csv
```

The recommended project-level entry points are Make targets:

```bash
make performance
make benchmark
make plots CSV=results/raw/my_measurements.csv
```

When called through Make, the scripts reuse the binary built in `build-make/`
and do not start CMake.

Its defaults match the planned final experiment: `3840x2160`, `256`
iterations, five repetitions, three regions, four granularities and thread
counts up to 32. Environment variables can override the defaults for shorter
trial runs. See the root `README.md` for an example.
