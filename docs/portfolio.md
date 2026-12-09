# Portfolio copy

## Resume bullets

- Built a C++17 finite-difference wave sandbox with a Raylib block editor, reproducible scene files and live probe traces, plus offline CMake and CTest workflows.
- Validated the wave solver against an analytical standing mode. Successive FP64 grid refinements reduced relative L2 error by 4.062× and 4.031×, and a pulse-speed test measured 342.678 m/s against 343 m/s configured.
- Implemented and tested an OpenMP stencil that matched serial output at 1, 2 and 4 threads. Four-thread OpenMP achieved a 3.66× median wall-time speedup at 512² over five repeats on a Ryzen AI 7 350 WSL2 guest.

- Verified the CUDA stencil on a Tesla T4 with CTest and Compute Sanitizer. At 1024², CUDA achieved 31.75× the throughput of four-thread OpenMP by median synchronized wall time on the same Kaggle host.

## Recruiter-ready description

VoxelWave is my C++17 GPU/HPC portfolio project. I built an interactive wave sandbox, validated its numerical solver against an analytical solution and measured the effect of memory traversal and thread count on CPU performance. I verified the optional CUDA backend on a Tesla T4 and measured throughput across matched serial, OpenMP and CUDA configurations. I’d welcome a discussion about numerical validation, profiling and compute software engineering at Bolt Graphics.

[Technical report](technical-report.md) · [Demo script](demo-script.md) · [Measured results](../results/README.md)
