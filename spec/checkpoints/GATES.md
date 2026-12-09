# Checkpoints and evidence gates

Use one Markdown evidence file per checkpoint (`C0.md` through `C7.md`), following TEMPLATE. Create only when there is real progress to record. Screenshots and plots must derive from actual code. Mark PASS/PARTIAL/BLOCKED with exact reason. Checkpoint completion does not require creating a Git commit unless user asks.

| Gate | Task(s) | Demonstrable outcome | Required evidence |
|---|---|---|---|
| C0 | T00 | Clean headless C++17 project | toolchain, build and CTest commands/results, CLI help |
| C1 | T01,T02 | First working physics pulse | actual 256² field snapshots at 0,40,100 steps, serial tests, reset evidence |
| C2 | T03 | Scientific correctness | standing-mode FP64 errors at 65/129/257, refinement ratios 3.2-4.8, speed test within 5%, wall and superposition tests |
| C3 | T04,T05 | Interactive Minecraft-inspired lab | actual house/slit demo, source/probe trace CSV, editor/manual tests, built-in scenes reproducible; JSON optional |
| C4 | T06 | Parallel CPU | serial/OMP agreement, actual thread counts, smoke timings, clean CPU fallback |
| C5 | T07 | Actual GPU computation | compatible GPU identified, CUDA runtime tests and CPU agreement, nondivisible grid, source tests, device-resident stepping evidence |
| C6 | T08,T09 | Reproducible performance analysis | raw repeated measurements, hardware metadata, throughput vs grid, OpenMP scaling, CUDA block shapes, CPU locality, precision comparison, explanatory report |
| C7 | T10 | Portfolio-ready release | clean builds, tests and actual GUI evidence, README, report, measured graphs, demo script (recording if possible), honest remaining limitations |

## Recruiter-ready moments
- C1: short field animation or snapshot sequence and repository link, explain stencil and buffer rotation.
- C2: demonstrate analytical validation and error convergence; strong evidence of scientific engineering.
- C3: short actual interactive video of house/tunnel, source/probe and obstacles. Distinguish scalar model from electromagnetic simulator.
- C5: show actual CUDA backend, explain one thread per cell, resident device arrays and correctness comparison. Do not compare FPS as primary compute metric.
- C6/C7: send technical report and benchmark graph, discuss a measured bottleneck or negative result and how portable software/testing may be relevant to Bolt.

## Final measurable goal
- CPU-only release build without downloads, required CTest suite passing.
- Analytical FP64 convergence and wave speed gates above; bounded finite results and CPU/OpenMP/CUDA agreement within PHYSICS P7.
- 1024² interactive simulation on suitable hardware with stable controls; record FPS and update throughput separately, 60 FPS is a UI target not a guaranteed gate. If hardware requires smaller interactive resolution, document actual outcome and verify 1024² headless.
- Main benchmark matrix at least 256²/512²/1024² per available backend, five repeats; 2048² target, 4096² if memory/time allow. Same precision and settings, nominal MCUPS and wall-time speedup, actual hardware metadata.
- No minimum speedup promised; performance explanation and reproducibility required. GPU device proof mandatory for full C7. Missing GPU leaves a useful CPU preview but not a full release. Optional dependencies and profiling limits documented.
