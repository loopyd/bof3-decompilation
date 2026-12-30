# Sharing non-matches

Single-selector escalation only. Parent owns publication via `bof3_harness({"action":"analysis scratchpad"})`.

| Decision | Conditions |
|---|---|
| Shareable restored partial | Reviewed Splat `c` or `asm` function boundary; restored authored metadata-resolved lift source exists; payload passes local `bof3_harness({"action":"analysis scratchpad"})` checks. |
| Not shareable | Boundary is data-leading/non-function, unreviewed, or mismatched; or source is absent. |

Missing ABI, call ownership, analyzer confidence, Rizin evidence or clean-C solution alone doesn't disqualify: public scratch explores gaps.

Verify failure cause. Missing preview typedef/extern/type used by generated source → tooling defect, not ineligibility. Name declaration. Fix acceptance requires focused regression test; adding one needs explicit user request. Missing coverage blocks. Never alter map/Splat for sharing.

Record scratch URL, `not shareable: <layout/source reason>` or `publication failure: <error>`. Public scratch proves escalation only. Prior URL never replaces new mission or live exact check.
