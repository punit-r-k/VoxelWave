# Measurement environment

| Field | Primary T08 measurement |
|---|---|
| Hardware ID | `wsl-ryzen-ai7-350` |
| Source state | `t08-f6d5d992839e`, local tree without Git metadata. SHA-256 of a sorted per-file manifest for `src/` plus `CMakeLists.txt` |
| Measurement date | 2026-12-05, America/Chicago. Run IDs contain UTC launch timestamps |
| CPU | AMD Ryzen AI 7 350 with Radeon 860M, 8 cores and 16 logical CPUs exposed to the guest |
| Guest-visible cache | L2 8 MiB total across 8 instances, L3 16 MiB shared |
| Guest memory | 7.3 GiB RAM, 5.8 GiB available before the sweep, 2.0 GiB swap |
| OS | Ubuntu 24.04.3 LTS, WSL2 kernel 6.6.87.2-microsoft-standard-WSL2, x86-64 |
| Compiler | GCC 13.3.0 with GNU OpenMP 4.5 |
| Build | CMake 3.31.10, Unix Makefiles, Release. Core C++ flags `-O3 -DNDEBUG -Wall -Wextra -Wpedantic -fopenmp`. No fast-math |
| CPU affinity | Guest CPUs 0–15 allowed; OpenMP `OMP_DYNAMIC=FALSE OMP_PROC_BIND=close OMP_PLACES=cores` |
| Power and thermals | WSL reported AC online and battery status “Discharging”, 78% before the sweep. Windows power profile and CPU temperatures were unmeasured |
| Display | WSLg 1.0.71 from independent GUI validation. Benchmarks are headless |
| Graphics adapter | Windows CIM identifies AMD Radeon 860M, display driver 32.0.32029.2010. NVIDIA device and memory unavailable |
| CUDA toolchain | CUDA 12.8.1 redistributable components, nvcc 12.8.93 and cudart 12.8.90. Compiled for architecture 75; CUDA runtime reports an insufficient driver |
| Profilers | Compute Sanitizer 2025.1 present but device diagnostics blocked. `perf`, `nsys` and `ncu` were absent during the sweep |
| Plot tools | Python 3.12.3, Matplotlib 3.10.8 |

WSL2 scheduling and host activity can affect timings. Each configuration ran sequentially in its own process, with no intentional concurrent benchmark or renderer.

T09 used the same machine, compiler and Release flags. The local source state was `t09-e3dd60d00d5b`, with the same manifest procedure. The power snapshot again read AC online and battery status “Discharging” at 78%. CPU tuning used only the serial backend and one actual thread. The CUDA preflight exited 77.
