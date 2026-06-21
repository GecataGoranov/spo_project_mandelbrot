# Generated Results

Generated benchmark artifacts are intentionally separated from source files:

- `raw/`: one CSV row per measured run;
- `processed/`: aggregated values such as minimum time, speedup and efficiency;
- `plots/`: generated charts;
- `images/`: example PPM images for visual verification and the report.

## Included Final Run

The documented final experiment was executed on June 1, 2026. The retained
artifacts are:

- `raw/benchmark_20260601_135326.csv`: 2175 raw measurements;
- `raw/machine_info_20260601_135326.txt`: CPU, memory, OS and compiler details;
- `processed/benchmark_20260601_135326_summary.csv`: best-of-five aggregation;
- `plots/*.svg`: speedup and efficiency charts;
- `images/*.png`: two example application outputs.

PPM files and additional trial runs remain ignored because they are generated
artifacts and can be recreated easily.
