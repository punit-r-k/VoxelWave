# Task router

This is the only full project index needed for normal implementation. Read one task at a time. `required` means required for the final release; optional extensions are not required.

| ID | Task file | Depends on | Result / gate | Typical model effort |
|---|---|---|---|---|
| T00 | [Foundation](tasks/T00-foundation.md) | none | Buildable CPU project | light/medium |
| T01 | [Grid and configuration](tasks/T01-grid-config.md) | T00 | Safe storage and scene compiler | medium |
| T02 | [Serial solver](tasks/T02-serial-solver.md) | T01 | C1: numerical pulse | medium |
| T03 | [Physics validation](tasks/T03-validation.md) | T02 | C2: validated CPU solver | medium/high |
| T04 | [Raylib UI and editor](tasks/T04-editor.md) | T02 | C3: interactive sandbox | medium |
| T05 | [Scenes, sources and probes](tasks/T05-scenes-probes.md) | T03,T04 | C3 complete: shareable demos | medium |
| T06 | [OpenMP backend](tasks/T06-openmp.md) | T03,T05 | C4: parallel CPU | medium |
| T07 | [CUDA backend](tasks/T07-cuda.md) | T03,T05 | C5: verified GPU | medium/high |
| T08 | [Benchmarks and profiling](tasks/T08-benchmarks.md) | T06,T07* | C6: measured performance | medium/high |
| T09 | [Optimization experiments](tasks/T09-optimization.md) | T08* | C6 complete: experimental analysis | medium/high |
| T10 | [Release and portfolio](tasks/T10-release.md) | T05,T08,T09* | C7: release | medium/high review |
| X01 | [Optional extensions](tasks/X01-extensions.md) | C7 | optional | as needed |

`*` If CUDA is blocked, complete the CPU portions of T08/T09/T10. Do not mark the full GPU gate or C7 passed. T06 and T07 can proceed independently after their dependencies. Implement sequentially by default to avoid conflicting changes and repeated context.

## Shared references (read only relevant sections)
- [Physics](reference/PHYSICS.md): numerical model, initialization, sources, boundaries and validation formulas.
- [Contracts](reference/CONTRACTS.md): shared data/API, scene schema, expected implementation tree.
- [Coding](reference/CODING.md): naming, comments, C++ conventions, review checklist.
- [Agent workflow](reference/AGENT_WORKFLOW.md): model selection, context budget, handoffs and debugging.
- [Checkpoint gates](checkpoints/GATES.md): evidence requirements and acceptance criteria.
- [Evidence template](checkpoints/TEMPLATE.md): copy only at checkpoints.
- [Status](STATUS.md): authoritative progress; [Decisions](DECISIONS.md): deviations only.

## Non-goals
No Minecraft clone, online multiplayer, full Maxwell solver, 3D engine, machine learning, compiler development or unvalidated physical material claims in v1. A CUDA backend is an existing-platform demonstration; it is not a Zeus-native backend.

## Optional skill routing
See [Skill registry](reference/SKILLS.md) for task-specific local skills and optional public upstream candidates. Read only the skill that solves a current need, not the entire directory.
