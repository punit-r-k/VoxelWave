# T08 | Reproducible benchmark infrastructure

## Agent prompt
Measure validated solver throughput rather than UI FPS. Read CONTRACTS A3/A5, PHYSICS P7 and T06/T07. Depends T06 and T07 for full GPU results; CPU-only subset can proceed if CUDA blocked. Target C6. Never generate invented performance data.

## Requirements
- [ ] Implement `voxelwave_bench` with `--backend serial|openmp|cuda`, `--width`, `--height`, `--steps`, `--warmup`, `--repeat`, `--threads` for OMP, `--block-x/--block-y` for CUDA, `--precision fp32` (fp64 in T09), `--output`, `--help`. Validate all inputs, checked products and unsupported flags. Defaults width=1024,height=1024,steps=1000,warmup=100,repeat=5, fp32. Guard allocation against available memory or report a clear failure; allow smaller runs. No GUI dependency.
- [ ] Standard workload: normalized stationary Gaussian on free interior, fixed-zero boundaries, no sources, no probes, identical config and initial conditions across backends. Use same grid, precision, steps, mask and initialization. Record actual backend and parameters. Secondary obstacle scene allowed but never mix its results with baseline. Nominal updates W*H*steps (including edge/solid paths); explicitly label metric nominal MCUPS.
- [ ] Allocate and initialize before timed runs. For each repeat, warm up with same backend, synchronize, restore identical starting state outside timing, synchronize, then time exactly S steps. CPU wall time `steady_clock`; GPU host wall time includes launch overhead and final synchronize but excludes initialization and snapshot. CUDA events in same stream additionally report device interval, separately labeled. Do not compare GPU event-only speedup against CPU wall time as primary speedup. Record optional init/snapshot separately. No I/O or plotting inside timed section. Validate final field finite and checksum/norm or full reference outside timing to ensure computation is meaningful.
- [ ] Use optimized Release builds and record build flags. Do not disable correctness checks via fast-math unless a separate labeled experiment and revalidation. Record hardware model, driver/toolkit/compiler, OS, RAM, GPU memory, threads/affinity, power mode if known, timestamp, git revision or source state. Record missing data as unknown. Note laptop battery/thermal or shared cloud constraints if observed.
- [ ] CSV one row per repeat: `run_id,scenario,backend,precision,width,height,steps,warmup,repeat_index,threads_requested,threads_actual,block_x,block_y,wall_seconds,device_seconds,init_seconds,snapshot_seconds,nominal_updates,mcups,field_l2,max_abs,valid,status,hardware_id,revision`. Missing inapplicable values blank, no zero-valued fake timings. Nonzero error for requested unavailable backend. A separate metadata file maps hardware_id/revision to environment. Avoid absolute personal paths/secrets.
- [ ] Python script orchestrates small smoke and full sweeps by explicit flags; invokes executable via subprocess, checks exit codes, preserves raw rows, records skipped/blocked cases. Plot median and variability across repeats, speedup = median serial wall / median backend wall, also OMP-to-GPU comparison. Use log2 or categorical grid labels appropriately. Do not smooth away real data or fabricate curves.

## Benchmark matrix
| Run | Grids | Steps | Repeats | Purpose |
|---|---|---:|---:|---|
| Smoke | 64²,256² | 20-100 | 2 | rapid development |
| Main | 256²,512²,1024²,2048²,4096² if resources allow | 1000 | 5 | throughput scaling |
| OpenMP | 1024²,2048² | 1000 | 5 | 1,2,4,8,max practical threads |
| CUDA tuning | 1024²,2048² | 1000 | 5 | block shapes in T09 |

For very slow/large workloads, reduce step count for all backends of that matching comparison, document the reason and ensure run duration sufficient for timer resolution. At least 256²,512²,1024² must be attempted for every available backend; 2048² is target; 4096² optional if resource constrained. No minimum GPU speedup gate. Provide a speedup result even if GPU is slower. Aim to explain results with evidence rather than extrapolating to Zeus.

## Tests
- [ ] B01 deterministic tiny benchmark, nominal_updates = W*H*S and MCUPS = updates/(seconds*1e6).
- [ ] B02 invalid width, steps, repeat, unsupported backend or precision rejected.
- [ ] B03 CSV schema/row count correct; all successful timings positive finite; no NaN/infinite speedup.
- [ ] B04 timing excludes initialization, data transfers and rendering; code review and targeted timing check.
- [ ] B05 warmup reset confirmed by comparison of final norm/field with no-warmup reference; repeated runs same initial state.
- [ ] B06 plots regenerate from actual CSV, median and variability correct on a tiny hand-calculated fixture; fixture clearly test-only.
- [ ] B07 run actual CPU and GPU (if available) sweeps, verify matching configurations, preserve raw rows and hardware info.

## Exit C6 (performance subset)
Store results/throughput.csv, results/hardware.md, scripts and actual plots. Document unsupported cases; no synthetic rows in results. Update STATUS. T09 adds tuning and analysis.

## Optional skill
If useful, read `.agents/skills/voxelwave-benchmark-profile/SKILL.md` (path relative to repository root). Use only relevant guidance and preserve this task’s acceptance tests.
