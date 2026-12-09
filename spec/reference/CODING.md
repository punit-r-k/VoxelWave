# C++ code style and review contract

## Requirements
- C++17, standard library first, no heavy engine framework. Use simple classes only for owning state or clear responsibilities. Avoid elaborate inheritance, macros, template metaprogramming, custom allocators, global mutable state or design patterns with no present purpose.
- Naming: `PascalCase` for types; `camelCase` for functions and local variables; trailing `_` for private fields. Use `width`, `height`, `current`, `previous`, `next`, `row`, `column`, `cellIndex` rather than vague `a`, `b`, `tmp` (short mathematical names are fine where explained).
- Prefer `std::vector<float>`/`std::vector<double>` and `std::uint8_t` masks. Do not use `vector<bool>` for device transfers. Use `std::size_t` for flattened offsets and checked multiplication before allocation; validate signed coordinates before converting to unsigned. Use const references, avoid unnecessary copies.
- No `using namespace std;` in headers. Include the actual standard headers. Use include guards or `#pragma once`. Use consistent four-space indentation and braces. Format with the same style throughout.
- Resource ownership: RAII for textures, windows, device allocations and events; destructors must not throw. No raw owning pointers outside simple CUDA RAII wrappers. Check every relevant CUDA return; synchronize at observation/error boundaries. Use exceptions or explicit error returns consistently, with useful messages. CLI catches exceptions and exits nonzero.
- No per-cell heap allocations, virtual dispatch, I/O, `std::sin`, or locking in hot loops. A virtual backend method once per batch is fine. Start with readable functions; profile before optimizing.
- Explain invariants and why, not every obvious line. Comment units, coordinate orientation, stability, buffer rotations, source injection order, OpenMP safety, CUDA lifetime and synchronization. Give public functions short contracts where useful. No emojis or exaggerated marketing claims. Never hide missing work behind TODO tests that always pass.

## Representative comments and code
```cpp
// Flatten the grid so neighboring x coordinates occupy adjacent memory.
const std::size_t index = static_cast<std::size_t>(y) * width + x;

// Each worker reads old time levels and writes only its own next value.
// The implicit OpenMP barrier must finish before rotating the buffers.
#pragma omp parallel for schedule(static)
for (int y = 1; y < height - 1; ++y) {
    // Update the interior row using the shared stencil formula.
}

// Rotate storage instead of copying the full grid after every step.
previous.swap(current);
current.swap(next);
```
These are illustrative snippets, not complete translation units. Include the required headers and validate the configuration in the implementation.

## Requirements for tests and review
- Use deterministic inputs and explicit assertions with diagnostic messages. Tests must run in Release, so do not rely on `assert` if NDEBUG disables it. A simple dependency-free test harness is sufficient.
- Inspect changed files for warnings, out-of-bounds indexing, uninitialized state, data races, leaked allocations, overflow, invalid time steps, misleading output and accidental source copies.
- Use `-Wall -Wextra -Wpedantic` for GCC/Clang or `/W4` for MSVC on project C++ code; do not apply flags blindly to dependencies or NVCC. Debug CPU sanitizer builds where supported. Keep optimized Release timing separate.
- Review every kernel against the serial implementation. Document any change in arithmetic ordering and validate with tolerances rather than requiring bitwise identity across CPU/GPU.
- Review gate: a student should explain each class, stencil, buffer swap, thread mapping, timing boundary and measured result without reading generated boilerplate. Remove unused abstractions and duplicated logic.
