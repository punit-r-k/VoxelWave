# X01 | Optional extensions (do not start before required gates)

## Agent prompt
Select at most one extension based on user priority, actual measured bottlenecks and time. Read related reference and create a small implementation/test plan before modifying code. Preserve baseline and compare against it. These are not required for v1.

## Option A: Damped boundaries and absorber blocks
Requirements: implement `u_tt + 2*gamma*u_t = c^2*lap(u)` with gamma>=0. Centered update `next = (2*current - (1-gamma*dt)*previous + rSquared*L)/(1+gamma*dt)` at free cells, source added afterward per existing convention. Precompute coefficients, avoid divisions in hot loop if profiling justifies. Use a gradual quadratic damping layer of documented thickness near domain edge; fixed-zero outermost cells remain. Add absorber block gamma property, avoid claiming measured material coefficients. Test gamma=0 reproduces baseline, nonnegative damping, pulse energy/reflected amplitude reduced relative to undamped matched scenario, all backend agreement; document residual reflections. Do not call this a perfect matched layer.

## Option B: Shared-memory CUDA tile
Requirements: one tile per CUDA block, load current field plus halo cooperatively, guard out-of-domain reads with zero, synchronize all threads (including those outside actual grid) before stencil. Handle partial blocks, mask, source order and existing stream. Compare correctness on irregular sizes and all block shapes; benchmark same device/precision/steps, inspect resource use. Keep baseline selectable; report no improvement honestly.

## Option C: Portable compute backend
Requirements: investigate a documented cross-vendor compute API such as Vulkan compute or OpenCL supported by available hardware. Do not claim Zeus compatibility without official API/SDK and actual verification. Implement same IBackend semantics and memory-resident stepping, verify CPU agreement and benchmark. Avoid rewriting renderer or adding multiple APIs at once.

## Option D: 2D electromagnetic FDTD
Requirements: new solver, not a change to scalar speed. Implement TMz Yee-grid staggered Ez/Hx/Hy, SI material parameters, correct half-step temporal staggering, electromagnetic CFL and source/boundary conditions. Validate against vacuum speed, Fresnel coefficients and a reference solver such as Meep. Reuse scene UI/benchmark patterns but create a separate interface for vector field snapshots. Define a standalone project spec before coding. Linket/NFC modeling is a separate near-field extension requiring real antenna/material parameters; do not claim fidelity from current scalar solver.

## Option E: Real Minecraft scene import or 3D
Requirements: start with simple own JSON voxel geometry. If importing worlds, use documented format and licensed libraries, do not redistribute copyrighted textures. Map selected horizontal slice to physics samples, preserve explicit scale and geometry. Test malformed input and known block pattern. 3D needs seven-point stencil and 3D CFL (r<=1/sqrt(3)); memory and time costs increase sharply, so specify resource limits and validate separately. Never add a full game engine.

## Acceptance for any extension
- [ ] Baseline tests still pass.
- [ ] New feature has specific requirements and deterministic tests.
- [ ] Actual measured evidence and limitations recorded.
- [ ] README and DECISIONS updated; optional result distinguished from v1 requirements.
