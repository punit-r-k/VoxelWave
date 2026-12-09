# T07 | CUDA GPU backend

## Agent prompt
Port only the validated finite-difference update to CUDA. Read PHYSICS P2/P4/P7, CONTRACTS A3/A5, CODING and T02/T03. Depends T03,T05. Target C5. Use stronger model/effort if debugging concurrency or device lifetime warrants it. Do not claim CUDA supports Zeus.

## Requirements
- [ ] Inspect actual CUDA compiler, toolkit version, driver and compatible device. Optional CMake language `enable_language(CUDA)` only if flag ON; find toolkit and link cudart appropriately. C++ and CUDA language standard 17 where supported. Document target compute capability and allow override through standard CMake CUDA architecture configuration; do not assume a GPU model. Missing toolkit with CUDA requested is clear configure error. Missing device at runtime is clear nonzero CLI error; CTest may explicitly skip device tests.
- [ ] `DeviceBuffer<T>` owns pointer and element count; checked allocation byte count, cudaMalloc/cudaFree, noncopyable, movable, destructor nonthrowing; handle partial allocation failure. `CudaBackend` allocates three fields, uint8 mask, optional small source arrays once at initialization, copies validated initial previous/current/mask, zeroes next. Free/reallocate only on reset/reinit/destruction, no per-cell heap work.
- [ ] Implement one thread per cell, default block 16x16, grid ceil-divided. Thread bounds check first, fixed-zero boundary/mask before neighbor access, flattened size_t index, same stencil as CPU. Launch in one consistent stream; check launch result. Advance uses ordered source injection kernel or equivalent sparse injection in same stream, then rotates device pointers. Source data reused; if copying from host asynchronously ensure host memory stays valid until copy completes, or use safe by-value compact arguments. No duplicate positions or races. No whole-grid transfers per step. Device synchronize at explicit observation or timing boundary, surface asynchronous errors.
- [ ] `copyCurrent` copies only current field to reusable host buffer after preceding work is complete. GUI snapshot once per rendered batch, headless benchmark only outside timed region. Reset/reinit synchronize before freeing/reusing device storage. GUI backend switch resets fields; no state migration in v1. Do not use unified memory as a hidden shortcut for baseline comparisons.
- [ ] Comments explain thread indexing, ceil division, out-of-range guards, mask, stream ordering, pointer swaps, allocation ownership, why device memory stays resident. Keep code understandable and free of unnecessary CUDA abstractions.

## Kernel illustration (adapt to actual interfaces)
```cpp
__global__ void stepKernel(const float* previous, const float* current,
                           float* next, const std::uint8_t* solid,
                           int width, int height, float rSquared) {
    // Each logical CUDA thread is responsible for exactly one grid cell.
    const int x = blockIdx.x * blockDim.x + threadIdx.x;
    const int y = blockIdx.y * blockDim.y + threadIdx.y;
    if (x >= width || y >= height) return;
    const std::size_t i = static_cast<std::size_t>(y) * width + x;
    // Guard edge cells before reading neighbors outside the grid.
    if (x == 0 || y == 0 || x == width - 1 || y == height - 1 || solid[i]) {
        next[i] = 0.0f;
        return;
    }
    const float lap = current[i - 1] + current[i + 1]
                    + current[i - width] + current[i + width]
                    - 4.0f * current[i];
    next[i] = 2.0f * current[i] - previous[i] + rSquared * lap;
}
```
After kernel and ordered source injection, rotate pointers on host (`std::swap` twice); queued launches already hold the original argument values. No host field copies in this path.

## Tests
| ID | Pass condition |
|---|---|
| C01 | CUDA OFF build and tests pass; request cuda never silently uses CPU |
| C02 | actual device detected and small kernel runs; record GPU and versions |
| C03 | 65x37 and 257x259 nonmultiples of block shape, 100 steps, CPU agreement PHYSICS P7 |
| C04 | zero, solid cells and exact one-step stencil match CPU |
| C05 | active sources including two distinct cells, 100 steps, documented driven tolerance |
| C06 | reset, repeated initialization, resize, switch backend and destroy without errors |
| C07 | run compute-sanitizer memcheck on small tests if available; report actual result or blocker |
| C08 | verify GPU-resident batch (no full copies per step), snapshot matches final current |
| C09 | GUI CPU/CUDA switch smoke on appropriate hardware; record real video or screenshot if possible |

## Exit C5
Record actual device, commands, comparison errors and test outputs. Toolkit compilation alone is PARTIAL, never proof of runtime correctness. If no GPU, retain source, document what compiled and what remains untested, proceed with independent CPU work. Full release remains pending until real CUDA evidence exists.

## Optional skill
If useful, read `.agents/skills/voxelwave-cuda-port/SKILL.md` (path relative to repository root). Use only relevant guidance and preserve this task’s acceptance tests.
