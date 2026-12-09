#!/usr/bin/env python3
"""Plot measured benchmark medians and interquartile ranges from raw repetitions."""

import argparse
import csv
from collections import defaultdict
import math
from pathlib import Path
from statistics import median, quantiles


def summarize(values):
    if not values or not all(math.isfinite(value) and value > 0 for value in values):
        raise ValueError("Expected positive finite benchmark values")
    middle = median(values)
    if len(values) == 1:
        return middle, middle, middle
    lower, _, upper = quantiles(values, n=4, method="inclusive")
    return middle, lower, upper


def read_baseline(path):
    with path.open(newline="") as source:
        rows = [row for row in csv.DictReader(source)
                if row["valid"] == "true" and row["scenario"] == "free_gaussian"
                and row["precision"] == "fp32" and row["width"] == row["height"]]
    fingerprints = {(row["hardware_id"], row["revision"]) for row in rows}
    if len(fingerprints) != 1:
        raise ValueError("Plot one hardware and source combination at a time")
    return rows


def calibrate(rows, threads):
    groups = defaultdict(list)
    for row in rows:
        backend = row["backend"]
        if backend == "openmp" and int(row["threads_actual"]) != threads:
            continue
        if backend == "cuda" and (row["block_x"], row["block_y"]) != ("16", "16"):
            continue
        size = int(row["width"])
        groups[(backend, size, int(row["steps"]), int(row["warmup"]))].append(float(row["wall_seconds"]))
    workload_by_size = defaultdict(set)
    for _, size, steps, warmup in groups:
        workload_by_size[size].add((steps, warmup))
    if any(len(settings) != 1 for settings in workload_by_size.values()):
        raise ValueError("Plot smoke and main runs separately")
    return groups


def charts(rows, output, threads):
    import matplotlib
    matplotlib.use("Agg")
    import matplotlib.pyplot as plt

    output.mkdir(parents=True, exist_ok=True)
    groups = calibrate(rows, threads)
    labels = {"serial": "Serial", "openmp": f"OpenMP ({threads} threads)", "cuda": "CUDA (16×16)"}
    colors = {"serial": "#325f8e", "openmp": "#c65e20", "cuda": "#2b7a60"}
    fig, axes = plt.subplots(1, 2, figsize=(10.2, 4.2), layout="constrained")
    for backend, label in labels.items():
        keys = sorted(key for key in groups if key[0] == backend)
        if not keys:
            continue
        sizes = [key[1] for key in keys]
        throughput = []
        for key in keys:
            _, size, steps, _ = key
            throughput.append(summarize([size * size * steps / (time * 1e6) for time in groups[key]]))
        center, lower, upper = map(list, zip(*throughput))
        axes[0].plot(sizes, center, "o-", color=colors[backend], label=label)
        axes[0].fill_between(sizes, lower, upper, color=colors[backend], alpha=0.18)

        matching = [key for key in keys if ("serial", *key[1:]) in groups]
        factors = [median(groups[("serial", *key[1:])]) / median(groups[key]) for key in matching]
        axes[1].plot([key[1] for key in matching], factors, "o-", color=colors[backend], label=label)
    cuda_keys = [key for key in sorted(groups)
                 if key[0] == "cuda" and ("openmp", *key[1:]) in groups]
    if cuda_keys:
        axes[1].plot([key[1] for key in cuda_keys],
                     [median(groups[("openmp", *key[1:])]) / median(groups[key]) for key in cuda_keys],
                     "s--", color="#754c8c", label="CUDA vs OpenMP")
    axes[0].set(title="Throughput (median and IQR)", ylabel="Nominal million cell updates/s")
    axes[1].set(title="Speedup from median synchronized wall time", ylabel="Speedup (×)")
    sizes = sorted({key[1] for key in groups})
    for axis in axes:
        axis.set_xscale("log", base=2)
        axis.set_xticks(sizes, [f"{size}²" for size in sizes])
        axis.set_xlabel("Grid samples")
        axis.grid(alpha=0.24)
        axis.legend()
    fig.savefig(output / "throughput.png", dpi=160)
    plt.close(fig)

    scaling = defaultdict(list)
    for row in rows:
        if row["backend"] == "openmp":
            key = (int(row["width"]), int(row["threads_actual"]))
            scaling[key].append(float(row["mcups"]))
    if scaling:
        fig, axis = plt.subplots(figsize=(6.6, 4.3), layout="constrained")
        for size in sorted({size for size, _ in scaling}):
            teams = sorted(team for extent, team in scaling if extent == size)
            center, lower, upper = map(list, zip(*(summarize(scaling[size, team]) for team in teams)))
            axis.plot(teams, center, "o-", label=f"{size}²")
            axis.fill_between(teams, lower, upper, alpha=0.16)
        teams = sorted({team for _, team in scaling})
        axis.set_xscale("log", base=2)
        axis.set_xticks(teams, [str(team) for team in teams])
        axis.set(title="OpenMP scaling (median and IQR)", xlabel="Actual OpenMP team size",
                 ylabel="Nominal million cell updates/s")
        axis.grid(alpha=0.24)
        axis.legend()
        fig.savefig(output / "openmp-scaling.png", dpi=160)
        plt.close(fig)


def tuning_charts(path, accuracy_path, output):
    import matplotlib
    matplotlib.use("Agg")
    import matplotlib.pyplot as plt

    output.mkdir(parents=True, exist_ok=True)
    groups = defaultdict(list)
    with path.open(newline="") as source:
        for row in csv.DictReader(source):
            if row["valid"] == "true":
                groups[row["configuration"], int(row["width"])].append(float(row["wall_seconds"]))
    fig, axes = plt.subplots(1, 2, figsize=(9.8, 4.2), layout="constrained")
    for axis, comparison, caption in zip(
        axes, ("column_fp32", "row_fp64"), ("Traversal order (FP32)", "Precision (row traversal)")
    ):
        for key in ("row_fp32", comparison):
            sizes = sorted(size for candidate, size in groups if candidate == key)
            center, lower, upper = map(list, zip(*(summarize(groups[key, size]) for size in sizes)))
            axis.plot(sizes, center, "o-", label=key.replace("_", " ").upper())
            axis.fill_between(sizes, lower, upper, alpha=0.18)
        axis.set_xscale("log", base=2)
        axis.set_yscale("log")
        axis.set_xticks(sizes, [f"{size}²" for size in sizes])
        axis.set(title=caption, xlabel="Grid samples", ylabel="Wall time for 200 steps (s)")
        axis.grid(alpha=0.24)
        axis.legend()
    fig.savefig(output / "cpu-tuning.png", dpi=160)
    plt.close(fig)

    shapes = ("8x8", "16x8", "16x16", "32x8", "32x16")
    cuda_sizes = sorted({size for name, size in groups if name.startswith("cuda_")})
    if cuda_sizes:
        fig, axis = plt.subplots(figsize=(6.6, 4.3), layout="constrained")
        for size in cuda_sizes:
            measured = [shape for shape in shapes if (f"cuda_{shape}", size) in groups]
            positions = [shapes.index(shape) for shape in measured]
            stats = [summarize([time * 1000 for time in groups[f"cuda_{shape}", size]])
                     for shape in measured]
            center, lower, upper = map(list, zip(*stats))
            axis.errorbar(positions, center, fmt="o-", capsize=3, label=f"{size}²",
                          yerr=[[value - bound for value, bound in zip(center, lower)],
                                [bound - value for value, bound in zip(center, upper)]])
        axis.set_xticks(range(len(shapes)), [shape.replace("x", "×") for shape in shapes])
        axis.set(title="CUDA block shapes (median and IQR)", xlabel="Threads per block (x × y)",
                 ylabel="Synchronized wall time (ms)")
        axis.grid(alpha=0.24)
        axis.legend()
        fig.savefig(output / "cuda-block-shapes.png", dpi=160)
        plt.close(fig)

    if accuracy_path:
        with accuracy_path.open(newline="") as source:
            accuracy = list(csv.DictReader(source))
        fig, axis = plt.subplots(figsize=(6.6, 4.2), layout="constrained")
        for precision in ("fp32", "fp64"):
            points = sorted((int(row["width"]), float(row["relative_l2"]))
                            for row in accuracy if row["precision"] == precision)
            sizes, errors = zip(*points)
            axis.plot(sizes, errors, "o-" if precision == "fp64" else "x--", label=precision.upper())
        axis.set_yscale("log")
        axis.set_xticks(sizes, [f"{size}²" for size in sizes])
        axis.set(title="Standing-mode error at 0.25 s", xlabel="Grid samples", ylabel="Relative L2 error")
        axis.grid(alpha=0.24)
        axis.legend()
        fig.savefig(output / "precision-accuracy.png", dpi=160)
        plt.close(fig)

    block_groups = {key: values for key, values in groups.items() if key[0].startswith("cuda_")}
    if block_groups:
        fig, axis = plt.subplots(figsize=(6.6, 4.2), layout="constrained")
        for size in sorted({size for _, size in block_groups}):
            labels = [label for label in ("cuda_8x8", "cuda_16x8", "cuda_16x16", "cuda_32x8", "cuda_32x16")
                      if (label, size) in block_groups]
            center, lower, upper = map(list, zip(*(summarize(groups[key, size]) for key in labels)))
            axis.plot([label[5:] for label in labels], center, "o-", label=f"{size}²")
            axis.fill_between([label[5:] for label in labels], lower, upper, alpha=0.18)
        axis.set(title="CUDA block shapes (median and IQR)", xlabel="Block dimensions",
                 ylabel="Synchronized wall time for 1000 steps (s)")
        axis.grid(alpha=0.24)
        axis.legend()
        fig.savefig(output / "cuda-block-shapes.png", dpi=160)
        plt.close(fig)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--input", type=Path)
    parser.add_argument("--tuning", type=Path)
    parser.add_argument("--accuracy", type=Path)
    parser.add_argument("--output-dir", type=Path, default=Path("results/figures"))
    parser.add_argument("--main-threads", type=int, default=4)
    parser.add_argument("--self-test", action="store_true")
    args = parser.parse_args()
    if args.self_test:
        # Hand-calculated fixture used only for this test.
        assert summarize([9, 1, 4, 2, 5]) == (4, 2, 5)
        assert summarize([2, 8]) == (5, 3.5, 6.5)
        assert summarize([16]) == (16, 16, 16)
    if args.input:
        charts(read_baseline(args.input), args.output_dir, args.main_threads)
    if args.tuning:
        tuning_charts(args.tuning, args.accuracy, args.output_dir)
    if not (args.input or args.tuning or args.self_test):
        parser.error("--input or --tuning is required for plots")


if __name__ == "__main__":
    main()
