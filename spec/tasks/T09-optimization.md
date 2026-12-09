# T09 | Memory and precision experiments

## Agent prompt
Investigate why the solver performs as it does. Read T08, PHYSICS P6/P7 and CODING. Depends T08 (CPU subset allowed when GPU blocked). Target C6 complete. Keep optimization evidence-based; retain readable baseline.

## Requirements
- [ ] CPU locality: compare row-major vs column-major loop traversal with identical stencil and data layout, release flags, mask, precision and output. Use at least 256²,1024²,2048² where practical. Verify output equality/tolerance first. Record wall timing and explain spatial locality/cache line hypothesis; do not claim cache misses without counters. Optional Linux perf counters only if supported and permissions allow.
- [ ] CPU thread scaling: use T08 matrix, record actual threads. Analyze saturation/diminishing returns with measured data and possible causes; don't equate speedup alone with proven memory bottleneck.
- [ ] CUDA block tuning: test 8x8,16x8,16x16,32x8,32x16 only if supported by device limits. Validate against serial on nondivisible grid for each config. Use same workload/precision and five repeat medians. Explain row-major x adjacency, memory coalescing and occupancy as hypotheses unless profiled. Default remains 16x16 unless results support change. Record GPU timing and host wall separately.
- [ ] FP32/FP64: implement double internal solver and GPU typed path if feasible, without templating the entire app. Compare identical physical configurations and analytic errors; use FP64 convergence in T03. Report field memory 3*N*sizeof(Real) plus mask N bytes, excluding other allocations. Measure throughput and accuracy, noting spatial error may dominate. If FP64 GPU unavailable or impractical, document CPU comparison and GPU blocker; do not claim unsupported precision. FP64 GPU is an enhancement, FP32 GPU mandatory.
- [ ] Profiling: if Nsight Compute available, collect one or two relevant metrics on a representative kernel (actual DRAM throughput/cache hit rate or achieved occupancy, with metric names and units from installed tool). Use `ncu --query-metrics` or official docs as needed. Record command, tool/version, counters and limits. No guessing metric names or interpreting event throughput as memory bandwidth. If profiler blocked, report kernel/host timings only. Optional estimate lower-bound streaming traffic (previous/current reads + next write + mask) is 13 B/cell for FP32 before cache/reuse/write-allocate effects; explicitly call it a model, not measured DRAM bytes. Stencil neighbor reads can reuse cache; do not treat all reads as DRAM.
- [ ] Optional shared-memory tiling only after all mandatory tasks pass: cooperative load interior+halo, synchronize all threads before reads, handle partial block safely (no early return before barrier); test separately and retain only if justified. See X01.
- [ ] Write tuning.csv with experiment, configuration, grid, repeat, measured times, error, valid, hardware_id; generate measured plots. Keep one baseline and controlled variants, no giant optimizer framework.

## Tests
- [ ] M01 row/column traversals agree numerically; no out-of-range reads on rectangular grids.
- [ ] M02 all tested CUDA shapes pass PHYSICS P7; invalid/excessive shapes rejected.
- [ ] M03 FP32 and FP64 compare with analytic mode; precision and error units clearly labeled.
- [ ] M04 repeat measurements use same hardware/workload, medians and comparison correct.
- [ ] M05 no changed default without regression; if optimization regresses, document negative result rather than hiding it.
- [ ] M06 all benchmark graphs trace to actual raw CSV; no ideal speedup presented as observed.

## Exit C6 complete
Produce at least CPU locality, OpenMP scaling and CUDA block-shape experiments for full gate, plus precision comparison (CPU sufficient) and concise analysis. GPU profiler is optional. Explain one concrete measured trade-off and one limitation. Store figures and data. CPU-only completion remains PARTIAL if GPU unavailable.

## Optional skill
If useful, read `.agents/skills/voxelwave-benchmark-profile/SKILL.md` (path relative to repository root). Use only relevant guidance and preserve this task’s acceptance tests.
