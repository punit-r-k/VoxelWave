# T06 | Multithreaded CPU backend

## Agent prompt
Add a meaningful multicore CPU baseline using OpenMP. Read CONTRACTS A3/A5, PHYSICS P2/P4/P7 and T02. Depends T03,T05. Target C4. Do not duplicate physics semantics or redesign the UI.

## Requirements
- [ ] When OpenMP option ON, use CMake `find_package(OpenMP REQUIRED COMPONENTS CXX)` and target link `OpenMP::OpenMP_CXX`. When OFF, no dependency or OpenMP header in common code. Factory rejects unavailable OpenMP explicitly.
- [ ] Implement OpenMP backend using same row-major buffers, stencil, mask, source ordering and reset behavior as serial. Parallelize outer y loop with `#pragma omp parallel for schedule(static)`; each thread writes its own next cells. Implicit barrier must complete before source injection and buffer rotation. No `nowait`, in-place current update or locks. Source injection can be serial after loop. Keep default implementation simple; profile before considering persistent parallel region or SIMD.
- [ ] Accept requested CPU thread count in headless runner/benchmark. Validate positive and reasonable count; record actual team size from within a parallel region, not only requested threads. Disable dynamic adjustment for controlled tests where supported, document environment and affinity. GUI backend switch resets state, clearly displays active backend.
- [ ] Avoid allocation/copy per timestep. Document false sharing possibility, cache locality, implicit synchronization and why arithmetic work remains O(W*H*S).

## Tests
| ID | Pass condition |
|---|---|
| O01 | clean CPU build still works with OpenMP disabled; request omp returns nonzero |
| O02 | OpenMP build works and actually reports OpenMP, actual thread count >=1 |
| O03 | deterministic 65x37 normalized Gaussian, 100 steps: agreement with serial within PHYSICS P7 |
| O04 | repeat with 1,2,4 threads where available and nondivisible row count; zero/wall/active sources preserved |
| O05 | repeated run same configuration consistent; reset restores initial field |
| O06 | smoke throughput for 256²/1024²; actual timings only, no mandatory speedup |

## Exit C4
Run CPU/OpenMP regression, record actual threads, sample throughput and agreement error. Document if compiler lacks OpenMP. No full benchmark sweep yet. T08 will perform controlled performance experiments.

## Optional skill
If useful, read `.agents/skills/voxelwave-cpp-build/SKILL.md` (path relative to repository root). Use only relevant guidance and preserve this task’s acceptance tests.
