#!/usr/bin/env python3

import argparse
import csv
import os
import re
from collections import defaultdict
from pathlib import Path

os.environ.setdefault("MPLCONFIGDIR", "/tmp/mandelbrot-matplotlib")
os.environ.setdefault("XDG_CACHE_HOME", "/tmp/mandelbrot-cache")
Path(os.environ["MPLCONFIGDIR"]).mkdir(parents=True, exist_ok=True)
Path(os.environ["XDG_CACHE_HOME"]).mkdir(parents=True, exist_ok=True)

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt


CONFIG_FIELDS = (
    "label",
    "width",
    "height",
    "max_iterations",
    "min_real",
    "max_real",
    "min_imaginary",
    "max_imaginary",
)
GROUP_FIELDS = CONFIG_FIELDS + ("mode", "threads", "granularity")
OUTPUT_FIELDS = GROUP_FIELDS + ("samples", "best_ms", "speedup", "efficiency")
INTEGER_FIELDS = ("threads", "granularity", "width", "height", "max_iterations")
FLOAT_FIELDS = (
    "min_real",
    "max_real",
    "min_imaginary",
    "max_imaginary",
)


def parse_arguments():
    parser = argparse.ArgumentParser(
        description="Aggregate Mandelbrot CSV measurements and create charts."
    )
    parser.add_argument("csv_file", type=Path, help="raw benchmark CSV file")
    parser.add_argument(
        "--processed-dir", type=Path, default=Path("results/processed")
    )
    parser.add_argument("--plots-dir", type=Path, default=Path("results/plots"))
    return parser.parse_args()


def load_rows(path):
    with path.open(newline="", encoding="utf-8") as input_file:
        rows = list(csv.DictReader(input_file))

    if not rows:
        raise ValueError("the input CSV file does not contain measurements")

    required = set(GROUP_FIELDS) | {"elapsed_ms"}
    missing = required - set(rows[0])
    if missing:
        raise ValueError("missing CSV columns: " + ", ".join(sorted(missing)))

    return rows


def best_measurements(rows):
    groups = defaultdict(list)
    for row in rows:
        row = dict(row)
        for field in INTEGER_FIELDS:
            row[field] = str(int(row[field]))
        for field in FLOAT_FIELDS:
            row[field] = f"{float(row[field]):.15g}"
        groups[tuple(row[field] for field in GROUP_FIELDS)].append(
            float(row["elapsed_ms"])
        )

    baselines = {}
    for key, values in groups.items():
        record = dict(zip(GROUP_FIELDS, key))
        if record["mode"] == "sequential":
            config_key = tuple(record[field] for field in CONFIG_FIELDS)
            baselines[config_key] = min(values)

    summary = []
    for key, values in groups.items():
        record = dict(zip(GROUP_FIELDS, key))
        config_key = tuple(record[field] for field in CONFIG_FIELDS)
        if config_key not in baselines:
            raise ValueError(f"missing sequential baseline for {record['label']}")

        best_ms = min(values)
        speedup = baselines[config_key] / best_ms
        threads = int(record["threads"])
        record.update(
            samples=str(len(values)),
            best_ms=f"{best_ms:.3f}",
            speedup=f"{speedup:.3f}",
            efficiency=f"{speedup / threads:.3f}",
        )
        summary.append(record)

    return sorted(
        summary,
        key=lambda row: (
            row["label"],
            row["mode"],
            int(row["granularity"]),
            int(row["threads"]),
        ),
    )


def write_summary(rows, path):
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("w", newline="", encoding="utf-8") as output_file:
        writer = csv.DictWriter(output_file, fieldnames=OUTPUT_FIELDS)
        writer.writeheader()
        writer.writerows(rows)


def safe_filename(text):
    return re.sub(r"[^A-Za-z0-9_-]+", "_", text)


def plot_metric(rows, label, metric, output_path):
    parallel_rows = [
        row
        for row in rows
        if row["label"] == label and row["mode"] != "sequential"
    ]

    grouped = defaultdict(list)
    for row in parallel_rows:
        grouped[(row["mode"], row["granularity"])].append(row)

    plt.figure(figsize=(9, 6))
    for (mode, granularity), points in sorted(grouped.items()):
        points.sort(key=lambda row: int(row["threads"]))
        plt.plot(
            [int(row["threads"]) for row in points],
            [float(row[metric]) for row in points],
            marker="o",
            label=f"{mode}, g={granularity}",
        )

    plt.xlabel("Threads")
    plt.ylabel("Speedup" if metric == "speedup" else "Efficiency")
    plt.title(f"Mandelbrot {metric} for region: {label}")
    plt.grid(True, alpha=0.3)
    plt.legend(fontsize="small")
    plt.tight_layout()
    output_path.parent.mkdir(parents=True, exist_ok=True)
    plt.savefig(output_path)
    plt.close()


def main():
    arguments = parse_arguments()
    rows = best_measurements(load_rows(arguments.csv_file))

    summary_path = arguments.processed_dir / (
        arguments.csv_file.stem + "_summary.csv"
    )
    write_summary(rows, summary_path)

    for label in sorted({row["label"] for row in rows}):
        for metric in ("speedup", "efficiency"):
            plot_metric(
                rows,
                label,
                metric,
                arguments.plots_dir / f"{metric}_{safe_filename(label)}.svg",
            )

    print(f"Processed summary: {summary_path}")
    print(f"Plots directory: {arguments.plots_dir}")


if __name__ == "__main__":
    main()
