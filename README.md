# VoxelWave

VoxelWave is a C++17 sandbox for two-dimensional scalar waves in editable block worlds. Paint walls, place sources and probes, and inspect reflection, diffraction and interference. The same finite-difference stencil drives the headless solver and the Raylib editor.

**Release status.** Serial, OpenMP and the WSLg editor are verified. The Tesla T4 passed CUDA tests and benchmarks and ran the Raylib editor after switching from Serial to CUDA.

![The house simulation in the fullscreen editor, with three color-matched probe traces](results/c7/editor-fullscreen.png)

**Measured on one Tesla T4 Kaggle host:** 1,000 steps on a 1,024 × 1,024 grid took 5.303 s on one CPU thread, 2.140 s on four OpenMP threads, and 0.0674 s on CUDA. That is **31.75×** the four-thread OpenMP throughput by median synchronized wall time. The simulated pulse speed was 342.678 m/s against a configured 343 m/s.

[Technical report](docs/technical-report.md) · [Benchmark data](results/kaggle-t4) · [Release verification](spec/checkpoints/C7.md)

![VoxelWave house scene in the Raylib editor after switching to CUDA](results/c7/kaggle-editor-cuda.png)

## Quick start

The default build needs a C++17 compiler, CMake 3.20 or newer, and a build generator. It builds offline without CUDA, OpenMP, Raylib or Python. The GitHub Actions workflow describes this configuration. Local verification is recorded in [C7](spec/checkpoints/C7.md).

```sh
cmake -S . -B build/cpu -DCMAKE_BUILD_TYPE=Release
cmake --build build/cpu --parallel
ctest --test-dir build/cpu --output-on-failure

./build/cpu/voxelwave_cli --help
./build/cpu/voxelwave_cli --scene open_space --width 256 --height 256 --steps 40 --snapshot pulse.ppm
./build/cpu/voxelwave_cli --scene double_slit --steps 1200 --sample-every 4 --output probes.csv
```

Available scenes are `open_space`, `reflecting_wall`, `single_slit`, `double_slit`, `minecraft_house`, `underground_tunnel` and `directed_source`. Direct sample dimensions are available for the open-space scene. Probe CSVs contain step zero, the requested sampling cadence and the final step. Use `--sample-every 1` for every step. Add `--config Release` to build and `-C Release` to CTest on a multi-config generator.

### OpenMP

```sh
cmake -S . -B build/omp -DCMAKE_BUILD_TYPE=Release -DVOXELWAVE_ENABLE_OPENMP=ON
cmake --build build/omp --parallel
ctest --test-dir build/omp --output-on-failure
OMP_DYNAMIC=FALSE ./build/omp/voxelwave_cli --scene minecraft_house --backend omp --threads 4 --steps 400
```

The CLI reports the actual team size. The benchmark accepts `openmp` as well as `omp`.

### Raylib editor and JSON scenes

Set `VOXELWAVE_ENABLE_GUI=ON` with Raylib 5.5 available as a CMake package. For an unpacked Raylib binary distribution, also pass `-DVOXELWAVE_RAYLIB_ROOT=/path/to/raylib`. The Linux desktop build was verified under WSLg and X11. [Raylib 5.5 releases](https://github.com/raysan5/raylib/releases/tag/5.5)

```sh
cmake -S . -B build/gui -DCMAKE_BUILD_TYPE=Release -DVOXELWAVE_ENABLE_GUI=ON -DVOXELWAVE_ENABLE_OPENMP=ON
cmake --build build/gui --parallel
ctest --test-dir build/gui --output-on-failure
OMP_NUM_THREADS=4 ./build/gui/voxelwave_app --scene minecraft_house
```

For JSON loading and saving, add `-DVOXELWAVE_ENABLE_JSON=ON`. If the headers are unpacked locally, pass `-DVOXELWAVE_JSON_INCLUDE=/path/to/include` as well. Both executables accept `--scene-file FILE.json`, and the CLI accepts `--save-scene FILE.json`. Example scenes are in [scenes/](scenes). Supported JSON files use schema version 1, up to 4096 samples per axis and a 2 MiB file limit. Unknown keys are ignored. [nlohmann/json v3.11.3](https://github.com/nlohmann/json/releases/tag/v3.11.3)

| Control | Action |
|---|---|
| F11 / Escape | Toggle full screen / return to the window while in full screen |
| Space / N | Run or pause / single step while paused |
| R / C | Reset fields / clear walls and markers while paused |
| 1 / 2 | Wall / erase tool. Right-click also erases |
| 3 / 4 | Source / probe tool. Left-click places or selects, right-click removes |
| 5 / Starting pulse | Click open space to place or move the initial pulse |
| Remove pulse | Start with a zero field. Placed wave sources remain available |
| Up / Down, Left / Right, comma / period | Tune selected source while paused. Frequency, amplitude and phase respectively |
| D / Q / E | Toggle directed mode on the selected sine source, or rotate it in 15° increments |
| Shift-click on the field | Aim the selected sine source at the pointer |
| Mouse wheel / brackets | Change the brush size over the field / maximum steps per rendered batch |
| B | Switch between available backends and reset fields |
| P | Export probe history to `voxelwave-probes.csv` |
| F5 / F9 | Save / load `voxelwave-scene.json` while paused in a JSON build |

Use the window title bar to maximize the editor, or choose **Full screen** in the app. Enabled buttons show a hand cursor, and the paused field shows a crosshair. Hover over a wall, source, or probe to identify it. Hovering over a probe also emphasizes its trace in the chart.

The heatmap uses a fixed signed amplitude scale from −1 (blue) through 0 (dark neutral) to +1 (amber). The editor slows playback of continuous sources so the field changes are easier to follow. Each simulation step and exported probe value retains its original simulated time. The probe plot expands its vertical range when needed and holds that range until reset. Scene edits reset the field and probe history.

### CUDA

Use a CUDA Toolkit with a supported host compiler. Select the real target device's compute capability with `CMAKE_CUDA_ARCHITECTURES`. The example uses capability 7.5. Run on an NVIDIA device with a compatible driver. An explicit CUDA request reports failure if the device cannot run it. [NVIDIA CUDA on WSL](https://docs.nvidia.com/cuda/wsl-user-guide/index.html)

```sh
cmake -S . -B build/cuda -DCMAKE_BUILD_TYPE=Release -DVOXELWAVE_ENABLE_CUDA=ON -DCMAKE_CUDA_ARCHITECTURES=75
cmake --build build/cuda --parallel
ctest --test-dir build/cuda --output-on-failure
./build/cuda/voxelwave_cli --scene open_space --backend cuda --steps 100
```

The Tesla T4 passed `test_cuda` and Compute Sanitizer memcheck. The WSL development host reported a skip. [CUDA compile and runtime evidence](spec/checkpoints/C5.md)

To try the directed source, run `./build/gui/voxelwave_app --scene directed_source` and press **Space**. Compare the forward and rear probes. While paused, select the source with **3**, click **Aim**, then click in the direction you want it to face. The arrow shows the heading. Use **−15 deg** or **+15 deg** to rotate, or **Point** to return to an all-direction source. Aim into open space so both emitters fit.

## Physics and implementation

The solver approximates $u_{tt}=c^2(u_{xx}+u_{yy})$ with a centered five-point spatial stencil and a centered time update. For square samples, the Courant number $r=c\,dt/dx$ must be at most $1/\sqrt{2}$. Defaults are 0.02 m sample spacing, wave speed 343 m/s and $r=0.5$. Boundary samples and wall samples are held at zero. The resulting phase-inverting reflection models an ideal Dirichlet boundary, and field values represent normalized scalar amplitude.

Scene compilation expands each construction block into samples and maps markers to their center samples. The solver owns three row-major fields and rotates them after each update. OpenMP assigns contiguous row chunks to threads. CUDA launches one thread per sample and keeps the working fields on the device. The GUI takes one field snapshot after each rendered batch. See the [technical report](docs/technical-report.md) for the model, validation and timing boundaries.

## Validation and performance

The FP64 standing-mode error fell by factors of **4.062** and **4.031** under two grid refinements. A separate pulse measured **342.678 m/s** against 343 m/s configured. Serial and OpenMP had zero measured difference after 100 steps on the specified 65×37 driven and undriven tests with 1, 2 and 4 threads. [Accuracy CSV](results/accuracy.csv) · [Physics evidence](spec/checkpoints/C2.md) · [OpenMP evidence](spec/checkpoints/C4.md)

On the Ryzen AI 7 350 WSL2 guest, four-thread OpenMP speedup reached **3.66× at 512²** and **1.97× at 4096²**, using five repeats and synchronized wall times. Eight threads led the measured 1024² and 2048² cases. Column traversal took **12.59×** the row traversal time at 2048² with the same row-major layout and final FP32 norm. [Throughput figure](results/figures/throughput.png) · [Thread scaling](results/figures/openmp-scaling.png) · [CPU tuning](results/figures/cpu-tuning.png)

```sh
OMP_DYNAMIC=FALSE OMP_PROC_BIND=close OMP_PLACES=cores ./build/omp/voxelwave_bench \
  --backend openmp --threads 4 --width 1024 --height 1024 --steps 1000 --warmup 100 --repeat 5 \
  --output throughput-new.csv
```

The timed interval excludes initialization, field snapshots and rendering. Nominal MCUPS counts every grid sample. [Raw data, hardware and reproduction commands](results/README.md) · [Matched Tesla T4 benchmarks](spec/checkpoints/C6.md#matched-kaggle-tesla-t4-benchmarks)

## Demonstrations and license

- [90-second demo video](results/c7/voxelwave-cpu-preview.mp4), [demo script](docs/demo-script.md) and [portfolio copy](docs/portfolio.md)
- [Captured editor runs and traces](spec/checkpoints/C3.md)
- [CUDA editor capture](results/c7/kaggle-editor-cuda.png) and [release verification](spec/checkpoints/C7.md)

The model assumes a homogeneous medium and square samples. It can illustrate scalar propagation and diffraction. The editor uses simple original wall and marker graphics.

Project license is pending the owner's decision. Dependencies retain their own licenses.
