# VoxelWave technical report

## What I built and what I found

VoxelWave is a C++17 wave simulator with an interactive editor. You can draw walls, place a wave source, and add probes that record the wave as it passes. A house scene shows waves going through doorways, and a double-slit scene shows how waves spread and interfere after passing through narrow openings. The same simulation runs on a single CPU thread, on several CPU threads with OpenMP, or on an NVIDIA GPU with CUDA. [Editor running on CUDA](../results/c7/kaggle-editor-cuda.png) · [CPU preview video](../results/c7/voxelwave-cpu-preview.mp4)

I wanted to answer two questions. **Does the simulation reproduce the behavior predicted by the wave equation? How much faster can we run the same calculation while preserving accuracy?**

| Question | Result |
|---|---|
| Does the wave travel at the expected speed? | The measured pulse speed was **342.678 m/s** against a configured **343 m/s**, a difference of about **0.094%**. |
| Does a finer grid improve accuracy? | In a standing-wave test with a known solution, halving the distance between grid points reduced the error by about **4×** at each of two refinements. |
| How much faster was the GPU? | For 1,000 steps on a 1,024 × 1,024 grid, the same Kaggle host took **5.303 s** on one CPU thread, **2.140 s** on four CPU threads, and **0.0674 s** on a Tesla T4. The GPU completed the calculation **78.66×** as fast as serial and **31.75×** as fast as four-thread OpenMP by median wall time. |

The key design choice was to separate the simulation from the editor. The editor makes the waves visible and lets a player change the scene. The headless benchmark runs the solver without drawing a window, so the reported speedups describe the calculation itself. [Validation results](../spec/checkpoints/C2.md) · [Matched benchmark results](../spec/checkpoints/C6.md#matched-kaggle-tesla-t4-benchmarks)

## How the simulation works

Imagine the field as a sheet of graph paper. Each square stores one number for the wave at that location. To move the simulation forward one step, the solver uses that square’s recent history and the values of its four immediate neighbors. A **stencil** is this repeated pattern of neighbors. Because each update reads from earlier steps, many squares can compute their next value at the same time.

The solver implements the two-dimensional scalar wave equation $u_{tt}=c^2(u_{xx}+u_{yy})$ for constant wave speed $c$. On a square grid, $W$ is the width, $i=yW+x$ is the row-major index, and $r=c\,dt/dx$ is the Courant number. The update uses centered differences in space and time.

```text
L(current)[i] = current[i-1] + current[i+1] + current[i-W]
                + current[i+W] - 4*current[i]
next[i] = 2*current[i] - previous[i] + r²*L(current)[i]
```

The time step must be small enough that the numerical update stays stable. For square spacing, the discrete dispersion relation is `sin²(ω dt / 2) = r² (sin²(kx dx / 2) + sin²(ky dx / 2))`. The two spatial terms can sum to two, giving the stability limit $r\le1/\sqrt{2}$. The defaults of $r=0.5$, $dx=0.02$ m and $c=343$ m/s yield about 29.15 µs of simulated time per update. An axis with $N$ samples spans $(N-1)dx$. [Centered wave differencing](https://math.mit.edu/classes/18.086/2006/am53.pdf) · [Physics specification](../spec/reference/PHYSICS.md)

Walls and outer grid points are held at zero, which produces phase-inverting reflections. For a stationary starting pulse with displacement $u_0$ and zero initial velocity, a Taylor expansion gives the previous field as `u0 + 0.5*r²*L(u0)`. The solver applies the wall mask to $u_0$ before evaluating the neighbor term. Driven sources add a prescribed increment to the next field at $(n+1)dt$. Probes record the completed field and its time step.

## How the same calculation runs on three backends

Each backend stores three contiguous fields for the previous, current and next steps. After an update it switches which buffer serves each role. The solver reuses the same allocations step after step. The compiled scene stores walls in a one-byte-per-sample mask, and the stencil performs $O(WH)$ work per step on a grid of width $W$ and height $H$.

| Backend | How it divides the work | How it keeps the update correct |
|---|---|---|
| Serial CPU | One thread walks adjacent samples in each row. | The solver finishes the next field, adds source increments, then rotates the buffers. |
| OpenMP | Workers process separate chunks of rows and read the same previous and current fields. | A barrier completes the workers’ writes before source injection and buffer rotation. |
| CUDA | One GPU thread handles one sample. The default block is 16×16 threads. Adjacent x values map to adjacent addresses. | Bounds and wall checks guard neighbor reads. One ordered stream runs the stencil and source kernels. Device allocations use RAII, and small source increments are passed by value. |

The CUDA fields stay in GPU memory between steps. Only an explicit snapshot copies the current field back to the host. The Raylib editor takes one snapshot per rendered batch and reuses one texture for the field. The headless benchmark times the solver separately from snapshots and rendering. [OpenMP specification](https://www.openmp.org/mp-documents/openmp-4.5.pdf) · [CUDA programming guide](https://docs.nvidia.com/cuda/cuda-programming-guide/) · [CUDA implementation and evidence](../spec/checkpoints/C5.md)

## How I checked the answer

**Wave speed.** I sent a broad pulse across a 256 × 401 grid and recorded it with two probes 50 samples apart. I measured the peaks before wall reflections reached either probe. Parabolic interpolation gave a gap of 100.094 steps and a speed of 342.678 m/s. [Pulse-speed setup and results](../spec/checkpoints/C2.md)

**Accuracy as the grid gets finer.** I compared the simulated field with the exact standing-wave solution $\sin(\pi x)\sin(\pi y)\cos(\pi\sqrt{2}\,t)$. The test uses a 1 m × 1 m domain, $c=1$ m/s and $r=0.5$. It initializes both time levels from the exact solution and compares every grid at $t=0.25$ s. Relative L2 measures the size of the error across the whole field relative to the exact field. The roughly fourfold reductions when spacing halves agree with second-order convergence. [Raw accuracy data](../results/accuracy.csv)

| Grid | Steps | FP64 relative L2 error | Largest absolute error | Error reduction |
|---|---:|---:|---:|---:|
| 65 × 65 | 32 | 1.16045e-4 | 5.15258e-5 | |
| 129 × 129 | 64 | 2.85697e-5 | 1.26854e-5 | 4.062× |
| 257 × 257 | 128 | 7.08736e-6 | 3.14690e-6 | 4.031× |

**Agreement across backends.** The tests include a hand-computed update, zero fields, fixed walls, rectangular grids, reset, and batch behavior. OpenMP matched serial exactly after 100 steps on the 65 × 37 test with one, two and four workers, including a source-and-wall case. On the T4, the CUDA comparisons included grids with dimensions nondivisible by the block sizes, active sources, reset and resize. The largest observed serial–CUDA difference was a relative L2 of **9.26334e-20** and a maximum absolute difference of **4.33681e-19** across the reported cases. The CUDA-enabled suite passed **10/10 tests**, and Compute Sanitizer reported **zero memory errors**. A separate editor capture shows the house switched from Serial at step 0 to CUDA at step 8. [CPU agreement](../spec/checkpoints/C4.md) · [GPU tests and sanitizer output](../spec/checkpoints/C5.md#kaggle-tesla-t4-verification) · [Editor captures](../spec/checkpoints/C7.md#cuda-editor-verification)

## How I measured performance

Each backend starts with the same stationary Gaussian pulse, empty interior, and fixed-zero boundary. For each grid size, I ran five repeats with 100 warmup steps and 1,000 timed steps. Each repeat restores the initial state before timing. The host timer uses `steady_clock` and includes backend synchronization, so the GPU has finished the measured work when the timer stops. Allocation, initialization, snapshots, output checks, rendering and plotting take place outside the timing interval. CUDA event timing is recorded separately.

Nominal million cell updates per second (MCUPS) is calculated as `width*height*steps / (wall_seconds*1e6)`. This counts every grid position, including boundaries, for a consistent work measure across backends. Speedups use the ratio of median synchronized wall times at matching settings. The throughput plots show the median and middle 50% of the repeats. The 78.66× and 31.75× comparisons use one shared Kaggle host with a Tesla T4, CUDA 13.0.88, GCC 13.3.0 and four visible logical CPUs. The separate Ryzen AI 7 350 WSL2 run uses GCC 13.3 Release with `-O3 -DNDEBUG` and OpenMP core binding. [Kaggle hardware and source hash](../results/kaggle-t4/hardware.txt) · [WSL hardware and source identifiers](../results/hardware.md)

![Measured Tesla T4 throughput and speedup across four grid sizes](../results/kaggle-t4/figures/throughput.png)

## What changed performance

**Accessing adjacent values in memory made a large difference.** In the WSL2 run, changing only the loop order on the 2,048 × 2,048 FP32 grid took the median time for 200 steps from **769.1 ms** along rows to **9,685.3 ms** down columns, a **12.59×** difference with matching output. The grid is stored in row order. Moving along a row lets consecutive iterations use nearby values that may already be in the CPU cache. Moving down a column jumps a full row in memory. The timings are consistent with this explanation. Hardware cache misses and DRAM traffic were unmeasured. [Traversal and precision plots](../results/figures/cpu-tuning.png) · [Raw CPU tuning data](../results/tuning.csv)

**Adding CPU workers eventually stopped helping.** On the WSL2 host at 1,024 × 1,024, OpenMP throughput rose from 1,078 MCUPS with one thread to 3,839 with eight, then fell to 2,013 with sixteen. Eight threads matched the physical core count. Shared core resources, synchronization, memory throughput and scheduling are plausible contributors. Four OpenMP threads sped up the serial baseline by **1.97× to 3.66×** across the five measured grid sizes on this host. [OpenMP scaling plot](../results/figures/openmp-scaling.png) · [Raw WSL timings](../results/throughput.csv)

**GPU thread layout made a smaller difference on the T4.** I tested five block shapes against the serial result and measured them at 1,024² and 2,048². At 2,048², 32×8 blocks gave the lowest median wall time, **228.07 ms** for 1,000 steps versus **238.14 ms** for 16×16. More adjacent threads along x may help the GPU combine memory requests. The timing sweep alone leaves that explanation unverified, and the default remains 16×16. [Block-shape plot](../results/kaggle-t4/figures/cuda-block-shapes.png) · [Raw tuning data](../results/kaggle-t4/tuning.csv)

**Higher precision cost more memory and time.** On the 2,048² grid, three FP32 fields and the wall mask use **52 MiB**, while FP64 uses **100 MiB**, before auxiliary allocations. Switching to FP64 with the same row traversal increased the median for 200 steps from **769.1 ms to 1,403.1 ms** on WSL2. On the 257² standing-wave case, FP64 had a lower worst-point error, while FP32 had a slightly lower whole-field error. Both grid approximation and arithmetic rounding contribute to the measured error. [Precision measurements](../results/precision-accuracy.csv) · [Precision accuracy plot](../results/figures/precision-accuracy.png)

## Scope and reproduction

The solver models an idealized scalar wave in a uniform two-dimensional medium. Fixed-zero walls and prescribed source increments simplify physical propagation. Short wavelengths can travel at different numerical speeds, and source amplitudes have no physical sound-pressure calibration. The GPU results describe one shared cloud instance, one GPU model and the workloads tested. The interactive CUDA smoke test used software OpenGL for the editor and CUDA on the T4 for the simulation. [Physics assumptions](../spec/reference/PHYSICS.md) · [Release verification](../spec/checkpoints/C7.md)

The offline CPU build needs a C++17 compiler and CMake. The build guide covers the optional OpenMP, Raylib and CUDA configurations. The results guide links the raw CSVs, hardware records and commands to rebuild the plots. To regenerate the analytical data, run `./build/cpu/test_physics` for the standing wave and `./build/cpu/test_tuning` for the precision comparison, each with a fresh CSV output path. The Kaggle hardware record identifies the tested source archive by SHA-256. [Build guide](../README.md) · [Reproduction commands](../results/README.md) · [Kaggle source and hardware record](../results/kaggle-t4/hardware.txt)
