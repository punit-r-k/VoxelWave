# T00 | Repository foundation

## Agent prompt
Create the smallest buildable C++17 repository, without physics or UI scope creep. Inspect the existing tree first and preserve user work. Read CONTRACTS A1/A5 and CODING. Dependency: none. Target: C0.

## Requirements
- [ ] Inspect `git status` if Git exists, OS, compiler version, CMake version and available build generator. Check `nvidia-smi` and `nvcc --version` if present; check available OpenMP and Raylib without installing or purchasing anything. Record distinctions among toolkit, runtime and hardware in STATUS.
- [ ] Root CMake project and options exactly as CONTRACTS. `voxelwave_core` contains one minimal compiled source, CLI prints project version/help, benchmark target may initially be a stub clearly reporting unimplemented functionality. Do not add Raylib/CUDA includes to common headers.
- [ ] Enable CTest and dependency-free test support. Use assertions that survive Release. Basic test reports pass/fail; no placeholder test pretending physics exists.
- [ ] Separate optional flags. At this stage if requested feature not implemented, fail configure with clear reason; later tasks wire options. Default CPU-only must configure and build offline. Use target-based include paths and warnings. Avoid global compiler flags that break CUDA later.
- [ ] `.gitignore` for build directories, caches, local logs and large generated outputs; preserve curated results and evidence. Do not create or select a license on user's behalf; leave explicit pending license decision.
- [ ] Set up CI workflow for clean CPU build and CTest on an available Linux runner (workflow text, no external publishing). Optionally add Windows after verifying locally or via authorized CI. No claims that workflow ran if not actually run.

## Tests
| Test | Expected |
|---|---|
| Clean Release configure/build | exit 0 without network |
| CTest smoke | actual test passes in Release |
| CLI --help | exit 0, correct project name |
| Unknown argument | nonzero with clear error |
| Clean build path | no generated tracked artifacts |

## Exit
Record toolchain and exact commands, evidence for C0, update STATUS to T01. If toolchain missing, record blocker and any completed scaffolding; do not fake a build.

## Optional skill
If useful, read `.agents/skills/voxelwave-cpp-build/SKILL.md` (path relative to repository root). Use only relevant guidance and preserve this task’s acceptance tests.
