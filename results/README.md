# VoxelWave results

- [Accuracy](accuracy.csv) contains the measured FP64 standing-mode errors at 0.25 s. The [validation checkpoint](../spec/checkpoints/C2.md) records pulse speed, superposition and wall isolation.
- [Serial pulse frames](c1) are binary PPMs at steps 0, 40 and 100.
- [Editor demonstrations and probe traces](c3) include real WSLg captures of the house and slit scenes.
- [CPU tuning](tuning.csv), [analytical precision comparison](precision-accuracy.csv) and [tuning case status](tuning_status.csv) cover the traversal and precision experiments and the blocked CUDA block-shape matrix.
- [Kaggle Tesla T4 measurements](kaggle-t4) include matched throughput and tuning repeats, device tests, hardware metadata and figures. [CUDA editor capture](c7/kaggle-editor-cuda.png) shows the house simulation at step 8.
- [Throughput measurements](throughput.csv) store one row per measured repeat. [Case status](benchmark_status.csv) lists the requested configurations and unavailable cases. [Hardware and build](hardware.md) records the measurement environment.

The free Gaussian workload runs without sources or probes. Each repeat warms up and restores identical fields before timing. Nominal MCUPS includes outer and masked cells in the width × height × steps numerator. All speedups use median synchronized wall times. CUDA event time is a separate field when available.

Run a new controlled CPU measurement into fresh CSV paths after building the OpenMP configuration:

```sh
OMP_DYNAMIC=FALSE OMP_PROC_BIND=close OMP_PLACES=cores \
python3 scripts/run_benchmarks.py --executable build/omp/voxelwave_bench \
  --matrix main --matrix scaling --backend serial --backend openmp \
  --max-size 4096 --main-threads 4 --scaling-threads 1 2 4 8 16 \
  --output build/throughput-new.csv --status build/status-new.csv \
  --hardware-id MY_MACHINE --revision MY_SOURCE
```

For a CUDA-equipped machine use a build with both optional backends, or pass a separate `--cuda-executable` and add `--backend cuda`. Compare runs that used the same workload, precision and host wall timing. The benchmark runner writes partial results after each completed case and reports unavailable backends in the status file.

Regenerate the plots with Python 3 and Matplotlib.

```sh
python3 scripts/plot_results.py --input results/throughput.csv --tuning results/tuning.csv \
  --accuracy results/precision-accuracy.csv --output-dir results/figures

python3 scripts/plot_results.py --input results/kaggle-t4/throughput.csv \
  --tuning results/kaggle-t4/tuning.csv --output-dir results/kaggle-t4/figures
```
