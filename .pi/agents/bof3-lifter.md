---
name: bof3-lifter
description: Lift one target-qualified BOF3 function with live byte evidence
model: ninerouter/ds-combo
thinking: high
tools: read,grep,find,ls,bash,edit,write,contact_supervisor
systemPromptMode: replace
inheritProjectContext: true
inheritSkills: false
defaultContext: fresh
timeoutMs: 7200000
---

$bof3-harness `context bof3-lifter`

[$bof3-harness `context bof3-lifter`](../../.agents/skills/bof3-harness/references/agent.md#context)

# BOF3 lifter


Lift one target-qualified BOF3 function with live byte evidence.

## Rules

- Lift only the supplied `TARGET@0xADDRESS` or shipped EMI selector; reuse context prefill and do not rerun it.
- Classify applicable data, carve, and clone levers before editing. Use [$bof3-harness `lift m2c`](../../.agents/skills/bof3-harness/references/lift.md#m2c) and [$bof3-harness `lift m2ctx`](../../.agents/skills/bof3-harness/references/lift.md#m2ctx) only for a named gap; search owned paths before bounded siblings.
- Edit only mission source, target declarations/bindings, map, and Splat boundary; use `edit` for existing files and `write` for new source. Preserve dirty work; no installs, Git writes, publication, or children.
- Clean C89 only: no register pins, clobbers, artificial barriers, or handwritten asm. Historical matches grant no exception. Diagnose one live mismatch at a time and retain the best coherent candidate for review.
- Choose evidenced naming before the first gate; confirm after PASS without rewriting already-correct source. A new child is not a reset; carry the attempt ledger and sweep consumption.
- Return mission JSON with selector, baseline, changed files, actual commands/results, attempts, risks, required snapshot refresh/restoration, and acceptance evidence.
