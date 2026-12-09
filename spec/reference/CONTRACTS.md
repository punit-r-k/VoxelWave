# Shared implementation contracts

## A1. Build and file ownership
The package initially contains only Markdown. Implement the following tree incrementally. File names are intended contracts; if a change simplifies the project, record the decision and update dependent documentation. Keep the root AGENTS and task files small enough for targeted use.

```text
VoxelWave/
  AGENTS.md
  INITIAL_PROMPT.md
  README.md
  CMakeLists.txt
  CMakePresets.json
  .gitignore
  LICENSE                         # choose license with owner approval
  src/
    core/
      Grid.hpp
      SimulationConfig.hpp
      SimulationConfig.cpp
      Scene.hpp
      Scene.cpp
      WaveSource.hpp
      WaveSource.cpp
      FieldState.hpp
      Stencil.hpp
    simulation/
      IBackend.hpp
      Simulation.hpp
      Simulation.cpp
      SerialBackend.hpp
      SerialBackend.cpp
      OpenMPBackend.hpp
      OpenMPBackend.cpp
      CudaBackend.hpp
      CudaBackend.cu
      DeviceBuffer.hpp
      BackendFactory.hpp
      BackendFactory.cpp
    io/
      SceneLoader.hpp
      SceneLoader.cpp
      CsvWriter.hpp
      CsvWriter.cpp
    app/
      main.cpp
      Renderer.hpp
      Renderer.cpp
      WorldEditor.hpp
      WorldEditor.cpp
      AppControls.hpp
      AppControls.cpp
    cli/
      main.cpp
    benchmark/
      main.cpp
      Benchmark.hpp
      Benchmark.cpp
  tests/
    TestSupport.hpp
    test_grid.cpp
    test_serial.cpp
    test_physics.cpp
    test_scene.cpp
    test_openmp.cpp
    test_cuda.cpp
    test_benchmark.cpp
  scenes/
    open_space.json
    reflecting_wall.json
    single_slit.json
    double_slit.json
    minecraft_house.json
    underground_tunnel.json
  scripts/
    run_benchmarks.py
    plot_results.py
  results/
    README.md
    hardware.md
    accuracy.csv
    throughput.csv
    tuning.csv
    figures/
  docs/
    technical-report.md
    demo-script.md
  spec/                           # this planning package
  .github/workflows/ci.yml
```

Build targets: `voxelwave_core` library; `voxelwave_cli` headless runner; `voxelwave_bench` headless benchmark; `voxelwave_app` optional Raylib executable; CTest test binaries. CMake options `VOXELWAVE_ENABLE_OPENMP`, `VOXELWAVE_ENABLE_CUDA`, `VOXELWAVE_ENABLE_GUI`, `VOXELWAVE_BUILD_TESTS`. Default CPU-only: OpenMP OFF, CUDA OFF, GUI OFF, tests ON. C++17, CMake >=3.20 as initial baseline; raise only for a verified reason. CPU-only build must need no external downloads. Optional dependencies discovered explicitly. JSON library may be vendored with compatible license and user approval, or use a documented optional installed dependency; see T05 for a required no-network baseline using simple deterministic built-in scenes.

## A2. Data contracts
- `Grid<T>`: width/height, contiguous vector, checked `at(x,y)`, `data`, `size`, const and nonconst views. Width and height >=1, overflow checked; simulation grid >=3. No public resizing that can desynchronize dimensions. `Grid<uint8_t>` mask (0 free, 1 fixed-zero).
- `SimulationConfig`: width/height or derived from block count and cellsPerBlock; `double waveSpeed`, `cellSize`, `courant`; derived `dt()` and `rSquared()`. Validate before allocating. Restrict dimensions to representable `int` for CUDA and size_t cell product; reject impossible allocations gracefully. Default 64x64 blocks, k=8, dx=.02, c=343, r=.5. CLI headless can use direct sample dimensions to support analytic tests.
- `Scene`: construction dimensions, cellsPerBlock, block grid, config, initial-condition descriptor, list of sources and probes. `compileScene` creates physics mask and cell coordinates. Validate coordinates, schema version, duplicate blocks/sources, finite parameters and source/probe occupancy before mutating simulation. Use block-center mapping from PHYSICS P5.
- `WaveSource`: cell position, type GaussianTime or Sine, amplitude, frequencyHz, phaseRad, centerTime, sigmaTime, enabled. Source evaluation shared on host in double. `Probe`: cell coordinates, label. Keep sample records bounded in GUI.
- `FieldState<Real>`: three vectors of equal length; previous, current, next. Reset all, initialize consistent time levels. Step index owned by Simulation; use uint64_t and guard overflow. Config and mask immutable for duration of initialized run. Backends own their fields. No raw mutable buffer access from UI.

## A3. Backend boundary
Use a straightforward `IBackend` interface for FP32 MVP; add a templated internal solver or explicit FP64 instantiations in T09 without making UI generic. For convergence T03 can use a standalone templated serial implementation with identical formula. Proposed interface (adapt signatures only once at T01, document final contract):

```cpp
struct SourceIncrement {
    std::size_t cellIndex;
    float value;
};
class IBackend {
public:
    virtual ~IBackend() = default;
    virtual void initialize(const SimulationConfig& config,
                            const std::vector<std::uint8_t>& solid,
                            const std::vector<float>& previous,
                            const std::vector<float>& current) = 0;
    // Updates every cell, injects distinct source values, rotates buffers.
    virtual void step(const std::vector<SourceIncrement>& sources) = 0;
    // Complete queued work and surface device errors before timing/reading.
    virtual void synchronize() = 0;
    // Resize only if necessary; copy current field to caller-owned buffer.
    virtual void copyCurrent(std::vector<float>& output) = 0;
    virtual const char* name() const noexcept = 0;
};
```

`Simulation` owns backend via `unique_ptr`, config, mask and sources, step count, reusable increment vector. `advance(n)` evaluates increments at next time, calls backend step and advances count; synchronize at batch observation/error boundaries. `reset` reinstantiates initial fields without leaking resources. Backend changes reset simulation by design; no state transfer in v1. `copyCurrent` is explicit so headless benchmarks do not accidentally copy fields every step. CPU synchronization is a no-op. GPU stream ordering preserves dependencies. `threadCount()` reports the actual OpenMP team and defaults to 1 for serial. Benchmark hooks `beginDeviceTiming()`, `endDeviceTiming()` and `deviceSeconds()` default to no device interval. CUDA uses events in the same stream as the stencil, measured separately from host wall time. Benchmark no-source scenario invokes same backend path with empty increments. For FP64 T09 add internal typed paths with a clear wrapper or explicit precision dispatch, not massive templating of the editor.

## A4. CLI and scene format
`voxelwave_cli --scene open_space --backend serial --steps 200 --output probe.csv` built-in names always available; `--scene-file path.json` supported when JSON dependency enabled. Invalid/unsupported arguments return nonzero with reason. `--help` prints options. Benchmark options in T08. Use built-in deterministic geometry for tests and baseline CI independent of JSON. No silent fallback if backend requested but unavailable.

Example JSON, coordinates are construction blocks:
```json
{
  "version": 1,
  "name": "house",
  "world": {"width": 64, "height": 64, "cellsPerBlock": 8},
  "physics": {"waveSpeed": 343.0, "cellSize": 0.02, "courant": 0.5,
              "boundary": "fixed_zero"},
  "initial": {"type": "zero"},
  "blocks": [{"x": 10, "y": 20, "type": "wall"}],
  "sources": [{"x": 5, "y": 5, "type": "sine", "amplitude": 0.1,
               "frequencyHz": 500.0, "phaseRad": 0.0, "enabled": true}],
  "probes": [{"x": 40, "y": 25, "label": "receiver_1"}]
}
```
`initial` may specify `gaussian` with sample-space centerX/centerY, amplitude and sigmaCells. Gaussian time source uses centerTime and sigmaTime. Only `wall` is required as placed material; empty implicit. Unknown version/type rejected, missing optional values use documented defaults, unknown keys either reject or consistently ignore and document. Save deterministic order. No arbitrary scripts in scene files. Probe CSV: `step,time_s,probe_id,field`.

## A5. Build/test commands
Canonical baseline from repo root (single-config generator):
```sh
cmake -S . -B build/cpu -DCMAKE_BUILD_TYPE=Release
cmake --build build/cpu --parallel
ctest --test-dir build/cpu --output-on-failure
```
Parallel: separate `build/omp`, add `-DVOXELWAVE_ENABLE_OPENMP=ON`. GPU: `build/cuda`, add `-DVOXELWAVE_ENABLE_CUDA=ON` and optionally OpenMP. GUI: `build/gui`, add `-DVOXELWAVE_ENABLE_GUI=ON` plus optional installed dependencies. For multi-config generators use `--config Release` and `ctest -C Release`. Document real executable paths for platform. CUDA toolkit found does not prove runtime GPU exists. Exit clearly for an unavailable requested backend. CTest CUDA tests can use skip return code 77 when device unavailable; record skipped rather than passed. GUI display smoke may be manual or blocked. Sanitizer build separate from Release; no sanitizer timing results. Maintain a CPU-only CI gate.
