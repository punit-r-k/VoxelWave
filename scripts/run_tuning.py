#!/usr/bin/env python3
"""Measure controlled traversal, precision and CUDA launch-shape experiments."""

import argparse
import csv
from datetime import datetime, timezone
import io
import math
from pathlib import Path
import subprocess


CUDA_SHAPES = ((8, 8), (16, 8), (16, 16), (32, 8), (32, 16))


def measure(binary, run_id, size, steps, mode, flags, args):
    command = [str(binary.resolve()), "--width", str(size), "--height", str(size),
               "--backend", mode, "--steps", str(steps), "--warmup", str(steps // 10),
               "--repeat", "5", "--run-id", run_id, "--hardware-id", args.hardware_id,
               "--revision", args.revision, *flags]
    result = subprocess.run(command, text=True, capture_output=True, check=False, timeout=600)
    if result.returncode:
        raise RuntimeError(result.stderr.strip() or f"benchmark exit {result.returncode}")
    reader = csv.DictReader(io.StringIO(result.stdout))
    rows = list(reader)
    if len(rows) != 5 or any(row["valid"] != "true" or not math.isfinite(float(row["mcups"])) for row in rows):
        raise ValueError("Expected five valid timing rows")
    return rows


def add_rows(writer, output, experiment, config, rows, reference_norm=None):
    extra = ["experiment", "configuration", "field_bytes", "field_l2_delta_vs_fp32_row"]
    if writer is None:
        writer = csv.DictWriter(output, fieldnames=[*extra, *rows[0]])
        writer.writeheader()
    for row in rows:
        bytes_per_sample = 25 if row["precision"] == "fp64" else 13
        writer.writerow({"experiment": experiment, "configuration": config,
                         "field_bytes": int(row["width"]) * int(row["height"]) * bytes_per_sample,
                         "field_l2_delta_vs_fp32_row": "" if reference_norm is None else
                         abs(float(row["field_l2"]) - reference_norm), **row})
    output.flush()
    return writer


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--executable", required=True, type=Path)
    parser.add_argument("--cuda-executable", type=Path)
    parser.add_argument("--cuda-test", type=Path, help="Device correctness tests that run before collecting CUDA timings")
    parser.add_argument("--output", required=True, type=Path)
    parser.add_argument("--status", required=True, type=Path)
    parser.add_argument("--hardware-id", default="unknown")
    parser.add_argument("--revision", default="unknown")
    args = parser.parse_args()
    if bool(args.cuda_executable) != bool(args.cuda_test):
        parser.error("CUDA tuning requires both --cuda-executable and --cuda-test")
    epoch = datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%S.%fZ")
    configurations = (("cpu_baseline", "row_fp32", ()),
                      ("cpu_locality", "column_fp32", ("--traversal", "column")),
                      ("cpu_precision", "row_fp64", ("--precision", "fp64")))
    failure = False
    with args.output.open("x", newline="") as output, args.status.open("x", newline="") as log:
        writer = None
        status = csv.writer(log)
        status.writerow(("configuration", "size", "status", "detail"))
        for size in (256, 1024, 2048):
            reference_norm = None
            for experiment, configuration, flags in configurations:
                print(f"{configuration} {size}x{size}", flush=True)
                try:
                    rows = measure(args.executable, f"{epoch}-{configuration}-{size}", size, 200, "serial", flags, args)
                    if experiment == "cpu_baseline":
                        reference_norm = float(rows[0]["field_l2"])
                    if experiment == "cpu_locality" and reference_norm is not None:
                        if any(float(row["field_l2"]) != reference_norm for row in rows):
                            raise ValueError("Column traversal changed the final field norm")
                    writer = add_rows(writer, output, experiment, configuration, rows, reference_norm)
                    status.writerow((configuration, size, "ok", ""))
                except (OSError, RuntimeError, ValueError, subprocess.TimeoutExpired) as error:
                    status.writerow((configuration, size, "failed", str(error)))
                    failure = True
                log.flush()

        reason = "CUDA executable and tests were not requested"
        gate_status = "blocked"
        if args.cuda_test:
            test = subprocess.run([str(args.cuda_test.resolve())], text=True, capture_output=True,
                                  check=False, timeout=120)
            reason = " ".join((test.stderr or test.stdout).split())[:300]
            if test.returncode == 0:
                gate_status = "ok"
            elif test.returncode != 77:
                gate_status = "failed"
                failure = True
        for size in (1024, 2048):
            for width, height in CUDA_SHAPES:
                configuration = f"cuda_{width}x{height}"
                if gate_status != "ok":
                    status.writerow((configuration, size, gate_status, reason))
                    continue
                try:
                    rows = measure(args.cuda_executable, f"{epoch}-{configuration}-{size}", size, 1000,
                                   "cuda", ("--block-x", str(width), "--block-y", str(height)), args)
                    writer = add_rows(writer, output, "cuda_block_shape", configuration, rows)
                    status.writerow((configuration, size, "ok", ""))
                except (OSError, RuntimeError, ValueError, subprocess.TimeoutExpired) as error:
                    status.writerow((configuration, size, "failed", str(error)))
                    failure = True
                log.flush()
    return int(failure)


if __name__ == "__main__":
    raise SystemExit(main())
