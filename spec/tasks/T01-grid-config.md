# T01 | Contiguous grid, configuration and scene compiler

## Agent prompt
Implement foundational data structures only. Read CONTRACTS A2/A3 and PHYSICS P1/P3/P5, CODING. Depends T00. Keep storage explicit and safe; no UI.

## Requirements
- [ ] Implement `Grid<T>` with validated positive dimensions, checked multiplication, contiguous vector, checked coordinate access and const/nonconst data accessors. Test both float and uint8_t. Make width/height immutable except whole-object replacement. Use size_t for indexing; signed bounds checked first.
- [ ] `SimulationConfig` computes dt, rSquared and cell count from validated inputs. Reject grids smaller than 3 in either direction, nonfinite/invalid speed, spacing or Courant, r above 1/sqrt(2), overflow and incompatible block subdivisions. Derive dt, never take an independent dt in MVP.
- [ ] `Scene` owns logical block grid and source/probe descriptors. Map logical blocks to mask, including rectangular domains. Make outer boundary mask explicit or enforce in each solver consistently; use common `isBoundary` helper. Reject source/probe inside boundary or wall, out-of-range, duplicate source sample and >16 of either.
- [ ] Build `FieldState<Real>` or simple equivalent with three field buffers and rotate/reset operations. `rotate` must not allocate or copy elements; maintain ownership and size invariants. Implement `IBackend` interface and document final signature, even if only serial factory added next.
- [ ] Include clear comments on row-major indexing, checked multiplication, block-to-cell mapping and why there are three time levels.

## Tests
| ID | Test / pass condition |
|---|---|
| G01 | 4x3 grid coordinate (3,2) maps to index 11, rectangular indexing correct |
| G02 | negative x/y and x==W/y==H throw; zero/negative dimensions rejected |
| G03 | huge sizes or multiplication overflow fail safely without attempting impossible allocation; test checked arithmetic separately |
| G04 | const access and uint8_t mask storage work; default values correct |
| G05 | 64x64 blocks k=8 -> 512x512; block (2,3) covers x16..23,y24..31; center (20,28) |
| G06 | source/probe on wall/boundary/outside rejected; duplicate source rejected |
| G07 | default dt approximately 2.91545e-5; invalid r=.8, NaN, infinity, zero speed rejected |
| G08 | rotate uses previous/current/next storage identities in correct order; no deep copies |

## Exit
Build and CTest CPU Release. Update STATUS and only document deviations from the shared contract; T02 ready.

## Optional skill
If useful, read `.agents/skills/voxelwave-cpp-build/SKILL.md` (path relative to repository root). Use only relevant guidance and preserve this task’s acceptance tests.
