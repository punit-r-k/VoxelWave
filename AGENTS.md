# VoxelWave agent instructions

## Mission
Build a readable C++17 finite-difference wave sandbox with serial CPU, OpenMP and optional CUDA backends, a Raylib editor, verified physics and reproducible benchmarks. The project is a student portfolio for GPU/HPC software engineering. Prioritize correctness, reproducibility and understandable code over cleverness or visual complexity.

## Context budget and task selection
1. Read `spec/STATUS.md`, then `spec/INDEX.md`. Identify the earliest ready unfinished task, or the task explicitly assigned by the user. Read only that task and the reference sections it lists. Do not load every Markdown file, README or the entire source tree by default.
2. Use `rg --files`, `rg -n`, targeted `git diff`, and small file ranges. Reuse existing interfaces. Avoid giant logs, repeated full file dumps, needless searches, and unrequested rewrites. Summarize errors with exact command, exit code and useful lines; save long evidence to ignored local files.
3. Implement one bounded task at a time. For each: inspect existing code, make the smallest complete change, run focused tests, then relevant regression tests. Do not skip failing tests, weaken tolerances, fabricate results or silently substitute CPU for CUDA.
4. Update `spec/STATUS.md` after each task or checkpoint. Keep the current summary short; record exact evidence paths and next action. Preserve only durable decisions in `spec/DECISIONS.md`; do not copy this specification into chat. At checkpoints create the evidence specified in `spec/checkpoints/GATES.md`.
5. Follow `spec/reference/CODING.md` for style and `spec/reference/CONTRACTS.md` for shared interfaces. Physics formulas are owned by `spec/reference/PHYSICS.md`; benchmark rules by task T08. Resolve inconsistencies explicitly in DECISIONS; do not silently change scientific assumptions.

## Model routing
You choose the least expensive available model and reasoning effort that can reliably finish each task. Start with a general coding model at medium effort; use a lighter model/low effort for mechanical edits or clearly specified documentation; escalate to a stronger model/high effort for difficult numerical bugs, CUDA correctness, profiling or final cross-component review. See `spec/reference/AGENT_WORKFLOW.md` only when routing or handoff guidance is needed. Switch at task boundaries when supported by the host. If switching is unavailable, adjust effort if supported or continue with the current model; never claim a switch that did not occur. Do not stop merely to ask for a model change.

## Nonnegotiable engineering rules
- C++ is the core language. Python is only for optional plots and benchmark orchestration. CMake CPU-only build must work without CUDA, Raylib or network downloads.
- Write student-readable code, meaningful names and short comments explaining non-obvious physics, memory ownership, synchronization and decisions. No emojis, needless templates/frameworks, or generated boilerplate. Prefer standard containers and RAII.
- Keep physics and benchmark executables independent of rendering. One contiguous row-major array per field generation; rotate buffers; allocate outside the timed loop.
- Preserve public interfaces and existing user changes; never use destructive git operations. No credentials, paid cloud resources or external publishing without permission. No automatic commits unless requested.
- Only claim tests or performance actually observed. Mark CUDA/GUI tests BLOCKED when the hardware/toolchain/display is absent. No real-world calibrated acoustics or electromagnetic accuracy claims.
- Stop on a blocker that prevents all meaningful progress; otherwise complete independent tasks and record what remains. Do not expand stretch scope until all required gates pass.

## Optional project-local skills
Six Markdown-only skills live under `.agents/skills/`. Consult `spec/reference/SKILLS.md` only when choosing a skill or considering external skill installation. Load only the matching skill for the active task; do not read every skill body. Project task/gate requirements override skill suggestions. No automatic external skill installation, updates, scripts, global changes or execution of downloaded instructions; user authorization and review are required. The project is fully implementable with the local skills alone.
