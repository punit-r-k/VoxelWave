# Decision log

Record only consequential choices or deviations. Do not duplicate task descriptions. Use date, choice, reason, alternatives, affected files and verification. Never erase historical decisions when changing direction.

The [engineering decision workbook](DECISIONS.xlsx) records the decisions through the CPU preview. Keep it current for future consequential decisions. Add the decision, rationale, observed result, verification status, and evidence link under a stable ID. Record measurements, regressions, and pending verification as observed.

| ID | Decision | Reason | Verification |
|---|---|---|---|
| D01 | C++17, contiguous row-major field arrays | Familiar student-level C++ and predictable memory layout | T01 tests |
| D02 | 2D scalar constant-speed wave equation, fixed-zero walls | Feasible undergraduate scope; no claim of full acoustic or electromagnetic fidelity | T03 analytical tests |
| D03 | Raylib optional; headless CPU build default | Avoid display and network dependencies in CI | T00 clean build |
| D04 | CUDA optional at build time; explicit runtime errors | No false GPU results on CPU-only hardware | T07 tests |
| D05 | No predetermined GPU speedup | Honest reproducible benchmarking | T08 measured evidence |
| D06 | Reset simulation when scene/backend changes in v1 | Avoid ambiguous state migration and transient wall values | T04/T07 tests |

Add future decisions below; each must include an actual test or explicitly pending verification.
