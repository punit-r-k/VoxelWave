# T03 | Scientific validation

## Agent prompt
Prove the solver behaves correctly before parallelization. Read PHYSICS P2/P6/P7, T02 tests and CODING. Depends T02. Target C2. Use analytic solutions, not visual inspection as proof.

## Requirements
- [ ] Add reusable relative L2 and max absolute error helpers; use double accumulation, finite checks, absolute fallback when reference near zero. Explicit test with known arrays.
- [ ] Run analytic standing-wave mode on fixed endpoint domain Lx=Ly=1, c=1, r=.5, N=65/129/257, steps 32/64/128. Initialize current and previous at exact t=0 and t=-dt, boundaries explicitly zero. Use FP64 serial solver with same stencil (template internal function if needed), compare at t=.25. Compute ratios and observed order log2(error_coarse/error_fine). Write `results/accuracy.csv` with columns test,precision,width,height,dx,dt,steps,time_s,relative_l2,max_abs,ratio,pass.
- [ ] Verify propagation speed with a separate well-resolved pulse. Prefer a 1D-like plane pulse inside a sufficiently large 2D grid, compare two interior probe traces before reflections. Choose broad pulse (e.g. sigma >=8 cells), use distance and cross-correlation lag or peak arrival with documented interpolation. At dx=.02 probes 50 cells apart = 1 m; expected lag 2.915 ms or 100 steps at r=.5. Choose positions and time window so all reflecting boundaries are outside the causal observation window. Document actual setup and estimate, aim within 5% of c. If geometry precludes clean arrival, fix geometry rather than accepting false data.
- [ ] Add superposition test: sum of solutions from two initial conditions equals combined initial conditions within FP tolerance, same mask and no nonlinear clipping. Add wall test: fixed-zero full-height barrier prevents field on far side for an initial field with exact zero support there. Do not use a Gaussian with nonzero tail across wall for this test.
- [ ] Distinguish stability from accuracy: invalid r rejected; stable runs remain finite; no forced demonstration of crashing unstable solver. Record limitations of 2D scalar/Dirichlet model.

## Tests and acceptance
| ID | Pass condition |
|---|---|
| V01 | error helper matches hand-calculated norms, handles zero/NaN appropriately |
| V02 | analytic FP64 relative error decreases with both refinement ratios in [3.2,4.8] |
| V03 | observed order approximately 2; record actual numbers, not ideal curves |
| V04 | measured speed within 5% of configured speed with documented pre-reflection window |
| V05 | linear superposition relative/max error <=2e-4 for bounded FP32 short run |
| V06 | zero beyond complete barrier, all solid cells zero |
| V07 | CPU debug sanitizer clean if supported, Release CTest pass |

## Exit C2
Publish measured accuracy table and commands, optionally plot actual CSV. Report any unavailable test as blocked and do not silently revise thresholds. T04/T05 and parallel backends can use these tests as the reference.

## Optional skill
If useful, read `.agents/skills/voxelwave-numerical-validation/SKILL.md` (path relative to repository root). Use only relevant guidance and preserve this task’s acceptance tests.
