# Sharing non-matches

One-selector non-exact escalation policy. No publication authority here;
parent owns [$bof3-harness `analysis scratchpad`](../../../bof3-harness/references/analysis.md#scratchpad).

| Decision | Conditions |
|---|---|
| Shareable restored partial | Reviewed Splat `c` or `asm` function boundary; restored authored metadata-resolved lift source exists; payload passes local [$bof3-harness `analysis scratchpad`](../../../bof3-harness/references/analysis.md#scratchpad) checks. |
| Not shareable | Boundary is data-leading/non-function, unreviewed, or mismatched; or source is absent. |

Missing ABI/call ownership/analyzer confidence/Rizin evidence/clean-C solution
does not disqualify otherwise eligible function; public scratch explores those gaps.

Verify claimed failure reason; distinguish payload-context defect from eligibility.
Generated source using typedef/extern/type absent from preview is tooling finding.
Name missing declaration; require focused regression test before accepting fix.
Adding one requires explicit user request; missing coverage remains a blocker. Never alter map/Splat
facts merely to make payload shareable.

Record one: scratch URL; `not shareable: <layout/source reason>`; `publication failure: <error>`. A scratch is public escalation evidence, never lift acceptance; a prior URL never replaces a new mission or live exact check.
