#!/usr/bin/env python3
"""Run explicit benchmark matrices and retain each executable's raw CSV rows."""

import argparse
import csv
from datetime import datetime, timezone
from itertools import product
import os
from pathlib import Path
import subprocess
import tempfile


def cases(matrices, backends, maximum, main_threads, scaling_threads):
    seen = set()
    for matrix in matrices:
        if matrix == "smoke":
            configurations = ((size, 40, 10, 2, backend, main_threads)
                              for size, backend in product((64, 256), backends))
        elif matrix == "main":
            configurations = ((size, 1000, 100, 5, backend, main_threads)
                              for size, backend in product((256, 512, 1024, 2048, 4096), backends)
                              if size <= maximum)
        else:
            configurations = ((size, 1000, 100, 5, "openmp", threads)
                              for size, threads in product((1024, 2048), scaling_threads)
                              if size <= maximum and "openmp" in backends)
        for size, steps, warmup, repeat, backend, threads in configurations:
            config = (size, steps, warmup, repeat, backend, threads if backend == "openmp" else 0)
            if config not in seen:
                seen.add(config)
                yield config


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--executable", required=True, type=Path)
    parser.add_argument("--cuda-executable", type=Path, help="Use a separate CUDA-enabled build")
    parser.add_argument("--matrix", choices=("smoke", "main", "scaling"), action="append", required=True)
    parser.add_argument("--backend", choices=("serial", "openmp", "cuda"), action="append")
    parser.add_argument("--max-size", choices=(1024, 2048, 4096), type=int, default=2048)
    parser.add_argument("--main-threads", type=int, default=4)
    parser.add_argument("--scaling-threads", type=int, nargs="+", default=[1, 2, 4, 8])
    parser.add_argument("--timeout", type=int, default=600)
    parser.add_argument("--output", required=True, type=Path)
    parser.add_argument("--status", required=True, type=Path)
    parser.add_argument("--hardware-id", default="unknown")
    parser.add_argument("--revision", default="unknown")
    args = parser.parse_args()
    if not all(1 <= N <= 256 for N in [args.main_threads, *args.scaling_threads]) or args.timeout < 1:
        parser.error("thread counts must be in [1,256] and timeout must be positive")
    backends = args.backend or ["serial", "openmp", "cuda"]
    plan = list(cases(args.matrix, backends, args.max_size, args.main_threads, args.scaling_threads))
    if not plan:
        parser.error("no configurations matched")
    executable = args.executable.resolve(strict=True)
    cuda_executable = args.cuda_executable.resolve(strict=True) if args.cuda_executable else executable
    environment = dict(os.environ)
    environment.setdefault("OMP_DYNAMIC", "FALSE")
    environment.setdefault("OMP_PROC_BIND", "close")
    environment.setdefault("OMP_PLACES", "cores")
    timestamp = datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%S.%fZ")
    failures = 0
    successes = 0
    blocked = {}
    with args.output.open("x", newline="") as output, args.status.open("x", newline="") as status:
        record = csv.writer(status)
        record.writerow(("run_id", "backend", "size", "steps", "threads_requested", "status", "reason"))
        header_written = False
        with tempfile.TemporaryDirectory(prefix="voxelwave-bench-") as directory:
            for index, (size, steps, warmup, repeat, backend, threads) in enumerate(plan, start=1):
                run_id = f"{timestamp}-{index:02d}"
                row_key = (run_id, backend, size, steps, threads or "")
                if backend in blocked:
                    record.writerow((*row_key, "blocked", blocked[backend]))
                    status.flush()
                    continue
                raw_path = Path(directory) / f"{index}.csv"
                binary = cuda_executable if backend == "cuda" else executable
                command = [str(binary), "--backend", backend, "--width", str(size), "--height", str(size),
                           "--steps", str(steps), "--warmup", str(warmup), "--repeat", str(repeat),
                           "--output", str(raw_path), "--run-id", run_id, "--hardware-id", args.hardware_id,
                           "--revision", args.revision]
                if threads:
                    command += ["--threads", str(threads)]
                print(f"{run_id} {backend} {size}x{size} threads={threads or '-'}", flush=True)
                try:
                    result = subprocess.run(command, env=environment, capture_output=True, text=True,
                                            timeout=args.timeout, check=False)
                    if result.returncode != 0:
                        reason = result.stderr.strip() or f"exit {result.returncode}"
                        reason = " ".join(reason.split())[:300]
                        if "Backend unavailable:" in reason or "CUDA backend unavailable:" in reason:
                            blocked[backend] = reason
                            record.writerow((*row_key, "blocked", reason))
                        else:
                            failures += 1
                            record.writerow((*row_key, "failed", reason))
                    else:
                        with raw_path.open(newline="") as source:
                            rows = list(csv.reader(source))
                        if len(rows) != repeat + 1 or any(len(row) != len(rows[0]) for row in rows):
                            raise ValueError("unexpected benchmark CSV shape")
                        writer = csv.writer(output)
                        if not header_written:
                            writer.writerow(rows[0])
                            header_written = True
                        writer.writerows(rows[1:])
                        output.flush()
                        successes += 1
                        record.writerow((*row_key, "ok", ""))
                except (subprocess.TimeoutExpired, OSError, ValueError) as failure:
                    failures += 1
                    reason = f"timed out after {args.timeout}s" if isinstance(failure, subprocess.TimeoutExpired) else str(failure)
                    record.writerow((*row_key, "failed", reason))
                status.flush()
    return int(bool(failures) or not successes)


if __name__ == "__main__":
    raise SystemExit(main())
