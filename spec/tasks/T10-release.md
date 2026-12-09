# T10 | Release, documentation and internship portfolio

## Agent prompt
Finish a reproducible student portfolio with verified claims. Read checkpoint GATES, STATUS, README, T03/T08/T09 and CODING. Depends T05,T08,T09; CPU preview may be delivered if GPU blocked. Target C7 full release. Do not publish remotely without explicit authorization.

## Requirements
- [ ] Fresh configure/build/test CPU from clean build directory with documented commands; OpenMP/CUDA variants on appropriate toolchains and actual device; GUI smoke on display. Verify README paths and options match final implemented code. Build/test command examples must run or be clearly marked conditional. Report skipped tests as skipped. Keep CPU CI independent of optional dependencies.
- [ ] Review source for simple names, useful comments, no unexplained magic constants, no dead code, no accidental overengineering, no credentials or absolute personal paths, no generated binaries in Git. Run warnings and sanitizer where supported. Review CPU/GPU algorithm agreement, exception cleanup, bounds and time stepping. Review code as if student must explain it in interview.
- [ ] Update root README from planned specification to actual status: features, requirements, quick start, commands, controls, physics limitations, architecture, testing, benchmark results, reproducibility, screenshots/demo and future work. Link to actual evidence, not placeholders presented as links to files that do not exist. If a license is not approved, keep licensing pending; do not claim open-source license.
- [ ] Write `docs/technical-report.md` (roughly 4-6 printed pages if rendered later): abstract with measured findings; problem and Bolt relevance; equation/discretization/CFL; architecture; validation methodology and error table; benchmark methodology/hardware; measured results/graphs; discussion of cache/parallelism/precision; limitations; conclusion. Include code revision and how to reproduce. No Zeus performance predictions from CUDA benchmarks. Cite original numerical and API references as used.
- [ ] Write `docs/demo-script.md` and record actual screen capture when tools/user permit. 90 seconds: intro (10s), block editing (15s), waves/diffraction (15s), CPU/GPU switch and metrics (15s), measured benchmarks and validation (20s), relevance/limits (15s). Do not fabricate a recording; if unavailable, provide script and actual screenshots/headless outputs, mark video pending.
- [ ] Prepare truthful resume bullets with real measured values only and short recruiter-ready description. Do not contact recruiter automatically. The goal is a discussion of software engineering, test infrastructure and performance, not a claim of working on Bolt's hardware.
- [ ] Store release evidence C7 and final status. Suggest next extension only after required work is verified. Clean build artifacts from repo tracking but do not delete user files or run destructive git commands.

## Release tests
| ID | Pass condition |
|---|---|
| R01 | clean CPU Release build and complete required CTest suite pass |
| R02 | OpenMP and CUDA runtime tests pass on actual supported hardware; all skips disclosed |
| R03 | GUI demo: house, slit, edit/pause/reset/source/probe/backend switch works |
| R04 | all validation tests pass, analytic refinement ratios within threshold |
| R05 | benchmark CSVs, figures and report regenerate from documented commands |
| R06 | README accurate, links and commands checked, measured claims trace to evidence |
| R07 | no unapproved publication, secrets or unlicensed assets |
| R08 | student can explain algorithm, memory, timing, errors, trade-offs and limitations using code and report |

## Exit C7
Full project is complete only if C0-C7 mandatory gates pass with actual evidence including CUDA runtime and interactive GUI. Otherwise label release `CPU preview` or `GPU verification pending` with exact missing evidence. Keep optional video recording and JSON support transparently marked if blocked. No invented results.

## Optional skill
If useful, read `.agents/skills/voxelwave-checkpoint-review/SKILL.md` (path relative to repository root). Use only relevant guidance and preserve this task’s acceptance tests.
