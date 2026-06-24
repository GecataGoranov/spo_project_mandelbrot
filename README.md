# Parallel Mandelbrot

Course project for comparing sequential, statically balanced and dynamically
balanced Mandelbrot set calculations in C++.

## Directory layout

```text
.
|-- benchmarks/          Benchmark scenarios and measurement notes
|-- docs/
|   |-- diagrams/        UML diagrams
|   |-- references/      Notes about cited sources
|   `-- report/          Course project documentation
|-- include/mandelbrot/  Public C++ headers
|-- results/
|   |-- images/          Example generated Mandelbrot images
|   |-- plots/           Speedup and efficiency charts
|   |-- processed/       Aggregated benchmark data
|   `-- raw/             Raw CSV measurements
|-- scripts/             Benchmark and chart generation scripts
|-- src/                 Application and algorithm implementation
`-- tests/               Automated tests and small fixtures
```

## Build With Make

```bash
make
make run ARGS="--help"
make test
```

The executable is created at:

```text
build-make/bin/mandelbrot
```

Useful targets:

```bash
make run ARGS="--mode dynamic --threads 8 --granularity 16 --width 1600 --height 1000 --iterations 512"
make performance
make benchmark
make plots CSV=results/raw/benchmark_20260601_135326.csv
make image
make clean
```

`make benchmark` runs the full measurement matrix. It is intentionally long.

## Optional CMake Build

CMake files are still kept for IDEs and Visual Studio:

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build
```

## Windows Quick Start

Install:

- Git;
- CMake;
- Visual Studio 2022 or Visual Studio Build Tools with the **Desktop development
  with C++** workload.

The easiest Windows path for `make` is WSL. Inside Ubuntu/WSL:

```bash
sudo apt update
sudo apt install build-essential make python3 python3-matplotlib imagemagick git
git clone https://github.com/USER/REPOSITORY.git
cd "third try mandelbrot"
make
make test
```

If using Visual Studio directly, use CMake from **Developer PowerShell for VS
2022**:

```powershell
git clone https://github.com/USER/REPOSITORY.git
cd "third try mandelbrot"

cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release

.\build\src\Release\mandelbrot.exe --help
.\build\src\Release\mandelbrot.exe --mode dynamic --threads 8 --granularity 16 --width 1600 --height 1000 --iterations 512
```

Run the C++ tests:

```powershell
ctest --test-dir build -C Release --output-on-failure
```

The shell-based CLI test is enabled only when CMake finds `bash`, for example
from Git Bash or MSYS2. Without Bash, the C++ unit/integration tests still run.

For the full benchmark scripts and Linux machine-info collection, WSL is the
recommended Windows option. The core executable itself does not require WSL.

## Implemented Core

The project provides:

- one-pixel Mandelbrot iteration calculation;
- decomposition into horizontal row stripes;
- sequential, static block, static cyclic and dynamic calculation strategies;
- per-worker statistics and measured calculation duration;
- deterministic result checksums;
- a command-line interface with CSV output;
- optional grayscale PPM output;
- scripts for benchmark collection, machine information and chart generation.

## Run

Build a Release version for meaningful timing measurements:

```bash
make
```

Calculate a dynamic version with eight threads:

```bash
./build-make/bin/mandelbrot \
    --mode dynamic \
    --threads 8 \
    --granularity 16 \
    --width 1600 \
    --height 1000 \
    --iterations 512
```

Generate an image and show per-worker statistics:

```bash
./build-make/bin/mandelbrot \
    --mode dynamic \
    --threads 8 \
    --granularity 16 \
    --write-image results/images/example.ppm \
    --debug-stats
```

Use `./build-make/bin/mandelbrot --help` for all options.

## Tests

The fast suite contains unit, integration and short timing checks:

```bash
make test
```

The heavier Release-mode scalability suite compares representative thread
counts and checks that static cyclic and dynamic balancing achieve a reasonable
speedup:

```bash
make performance
```

See `tests/README.md` and `benchmarks/README.md` for the covered cases and
configurable performance parameters.

## Final Benchmarks

The complete experiment matrix uses three regions, several granularities and
thread counts up to 32:

```bash
make benchmark
```

This is intentionally a longer run. For a quick smoke check:

```bash
MANDELBROT_WIDTH=320 \
MANDELBROT_HEIGHT=180 \
MANDELBROT_ITERATIONS=64 \
MANDELBROT_REPETITIONS=1 \
MANDELBROT_THREADS="1 2 4" \
MANDELBROT_GRANULARITIES="1 4" \
./scripts/run_benchmarks.sh /tmp/mandelbrot_smoke.csv
```

Aggregate the measurements and generate SVG charts:

```bash
make plots CSV=results/raw/benchmark_TIMESTAMP.csv
```

The chart script uses Python 3 and Matplotlib.
