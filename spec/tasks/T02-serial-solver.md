# T02 | Serial wave solver and first demonstration

## Agent prompt
Implement the first real simulation end to end, with headless output. Read PHYSICS P1-P5 and CONTRACTS A2/A3. Depends T01. Target C1. Do not implement OpenMP/CUDA yet.

## Requirements
- [ ] Implement shared templated arithmetic helper or readable `Stencil.hpp` to calculate next value from current/previous neighbors. Preserve arithmetic order across CPU backends; avoid calling checked `at()` in the hot loop after bounds have been established. Use fixed-zero boundary and mask before neighbor access.
- [ ] Implement `SerialBackend` with three contiguous buffers. Initialize previous/current from supplied validated fields, next zero. For each step compute all cells, add source increments, swap buffers. Source positions validated in Simulation; backend still reject malformed public initialization. No per-step allocations or per-cell virtual calls.
- [ ] `Simulation` owns step count, immutable initialized config, initial field, reusable increments and backend. Provide reset, advance, snapshot and physical time. Initially support no source and deterministic Gaussian displacement; source data may be added fully in T05. Mask initial current/previous; compute previous from current using PHYSICS P2 for zero initial velocity.
- [ ] CLI run built-in open-space scene, accept backend/steps/grid options and output a field snapshot as simple PPM or CSV. Provide PPM diverging signed color map with fixed scale; enough for evidence without GUI or third-party dependency. Use direct image data, no fabricated visual. CLI handles invalid flags, invalid config and I/O errors.
- [ ] Add comments explaining stencil, numerical stability, zero initial velocity, boundary enforcement and buffer swaps. Keep headless core independent of Raylib.

## Core loop illustration
```cpp
for (int y = 0; y < height; ++y) {
    for (int x = 0; x < width; ++x) {
        const std::size_t i = static_cast<std::size_t>(y) * width + x;
        // Check edges first so the neighboring reads cannot leave the array.
        if (x == 0 || y == 0 || x == width - 1 || y == height - 1 || solid[i]) {
            next[i] = 0.0f;
            continue;
        }
        // Approximate the spatial second derivatives with the four neighbors.
        const float lap = current[i - 1] + current[i + 1]
                        + current[i - width] + current[i + width]
                        - 4.0f * current[i];
        next[i] = 2.0f * current[i] - previous[i] + rSquared * lap;
    }
}
// Add validated point-source increments, then rotate all three time levels.
```

## Tests
- [ ] S01: all-zero fields remain exactly zero for 100 steps; no source.
- [ ] S02: center current=1, previous=.5, neighbors=0, r²=.25 -> next=.5; neighboring free cell next=.25 when its previous/current zero and adjacent to center.
- [ ] S03: fixed-zero edge/wall stays zero after 100 steps; verify both initialized time levels masked.
- [ ] S04: Gaussian field finite, nonzero, symmetric on square open grid for short pre-reflection run; center and symmetric offsets compare within tolerance.
- [ ] S05: reset reproduces initial field and timestep zero; 10+20 steps matches 30 single batch.
- [ ] S06: rectangular grid 37x23 and minimal 3x3 run safely. Run CPU sanitizer if supported.
- [ ] S07: CLI invalid args return nonzero, PPM dimensions/byte count or CSV rows verified.

## Demonstration checkpoint C1
Export 256x256 Gaussian snapshots at steps 0, 40, 100 and/or an actual short sequence. Show wave spreading. Store command and files under `results/` or an evidence directory; no fake images. Run CPU CTest. Update STATUS.

## Optional skill
If useful, read `.agents/skills/voxelwave-numerical-validation/SKILL.md` (path relative to repository root). Use only relevant guidance and preserve this task’s acceptance tests.
