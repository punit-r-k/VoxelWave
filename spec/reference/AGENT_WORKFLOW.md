# Efficient coding-agent workflow

## Model routing policy (agent decides)
OpenAI's current model selection guidance recommends a balanced general model for most coding and stronger reasoning for difficult engineering. See https://developers.openai.com/api/docs/guides/model-selection and https://developers.openai.com/cookbook/examples/gpt-5/codex_prompting_guide . Model availability and reasoning controls vary by Codex version, account and host. Treat these names as examples, not hard-coded dependencies.

| Work | Suggested capability | Example if available | Effort |
|---|---|---|---|
| File scaffolding, formatting, straightforward comments, CSV field additions | light coding model | GPT-6 Luna | low/medium |
| Most implementation, CMake, tests, UI, CLI | balanced coding model | GPT-6.2 Sol | medium |
| Numerical convergence, CUDA synchronization, nondeterminism, tricky build errors | advanced reasoning/coding | GPT-6.2 Astra | high, only if useful |
| Cross-backend review, benchmark fairness, release gate | advanced review or balanced model with independent tests | Astra or Sol | medium/high |

An alternative Codex-tuned model supported by the installed client is fine. Begin with the least expensive option likely to succeed; total cost includes repeated failed attempts. Escalate after two genuinely distinct failed hypotheses, a correctness issue affecting multiple backends, or a difficult concurrency problem. De-escalate after resolution. The current model chooses; no need to ask the user at every boundary. If the host does not expose model selection to the agent, record `model switching not available` once and continue. Do not invent a tool, command, config key or token count. Do not spawn paid agents or run billable external APIs without authorization. Use actual client usage metrics if available, never estimates presented as measured.

## Context strategy
- The root AGENTS.md is intentionally short and globally applied. Detailed task files are opt-in context, not separate nested AGENTS.md files. Do not recursively read `spec/`.
- Start: read status, index, active task, exact referenced sections. Inspect only relevant source, tests and build settings. `rg -n 'symbol' src tests`, `git diff --stat`, then a narrow diff are preferable to dumping files.
- Do not paste repeated code into final messages. Work in files, report what changed and observed evidence. Avoid repeated installation attempts and broad web searches. Use official docs for exact version-specific APIs when needed.
- Tests: run one targeted test during iteration, full CPU regression at task completion, CUDA regression only when relevant and available. Run performance sweeps only after correctness, and reuse matching recorded evidence until code/config changes. Use small smoke runs for development.
- Keep output bounded: concise command summaries, filter logs to first actionable error and nearby lines. Store raw logs in `build/evidence/` or the chosen ignored build directory. Maintain a small portable summary in checkpoint files. Avoid adding binary screenshots or large CSVs to model context unless needed.
- One primary agent by default. Parallel work only on independent tasks with exclusive files and established contracts; avoid parallel edits to CMake or STATUS. Review merge and run regression once.

## Handoff / context reset
At task boundaries update STATUS with state, exact next task, files touched, commands and results, blocker, and any decision IDs. Keep handoff under 200 words; no transcript. If context is near limit, save the handoff and resume using INITIAL_PROMPT.md. Preserve verified work. Do not restart the project or re-read all specs.

## Debugging policy
Reproduce with a small deterministic input. Identify first divergent step or failing assertion. Inspect exact values, hypothesize, make one change, retest. Avoid changing several factors at once. For CUDA check toolkit/device, launch status, asynchronous errors, buffer bounds, stream order and stale masks. Use compute-sanitizer when installed. For physics verify CFL, physical units, initialization and comparison time before blaming precision. If blocked, record command, actual error, environment, attempted fixes and remaining work.
