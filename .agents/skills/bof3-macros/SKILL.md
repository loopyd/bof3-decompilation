---
name: bof3-macros
description: Find and apply useful BOF3 macro extractions, review existing abstractions, or resolve cleanup leads with direct edits and complete native consumer checks.
metadata:
  compatibility: "Codex and Pi; BOF3 repository harness; Python 3.10+"
  author: BOF3
  version: "1.0.0"
  invocation: "$bof3-macros"
  platform: BOF3
---

# BOF3 macros

Use `bof3-macro` for one explicit route. A lift handoff can reuse an existing definition only. A parent-authorized family lane may extract a new template after naming and lifting. Discovery is read-only. Combining belongs to `bof3-cleaner` with `bof3-combiner`.

## Task delegation

| Task | Read first |
| --- | --- |
| Choose an extraction and explain value | [Selection](references/selection.md) |
| Apply edits and recover failed writes | [Application](references/application.md), [editing recovery](../bof3-re/references/editing-recovery.md) |
| Review an already-existing macro | [Existing abstractions](references/existing-abstractions.md) |
| Native build and compiler execution | [Native execution](../bof3-re/references/native-execution.md) |
| Source grouping, naming, or representation changes | `$bof3-combiner`, `$bof3-naming`, `$bof3-types` |
| Lifting or match repair | [BOF3 RE](../bof3-re/SKILL.md) |

## Workflow

1. Bind target, members, paths and mission bounds. Reuse startup and supplied evidence. Pipe JSON to `bin/harness` per [$bof3-harness `macros`](../bof3-harness/references/macros.md#macros). Read [selection](references/selection.md) for the inclusive 90% search, ordinal calibration and stale-index limits. `macros list` and `check` automatically refresh stale analysis under the writer lease and retry once. Never hand-edit caches. Report failed recovery as unavailable.
2. Explain the useful operation, meaningful parameters, and clearer call sites. Inspect every selected member. Require the instruction floor/top-N, at least three uses, size-first ranking, and human value.
3. Read [application](references/application.md) and [editing recovery](../bof3-re/references/editing-recovery.md) before edits. Edit authorized source, relevant `include/` headers and manifests. Coordinate shared writes and check every consumer.
4. Review parameter mapping, every use site, evaluation count, side effects, precedence, conversions, aliasing, volatility, and all consumers. Run [$bof3-harness `macros`](../bof3-harness/references/macros.md#macros) for fresh mechanical facts, then one [$bof3-harness `lift gate`](../bof3-harness/references/lift.md#gate) per affected target covering every affected selector. Failed recovery is not a no-match. Never apply an unverified match. Obtain independent review; missing coverage blocks acceptance.
5. Return compact scope, parameter mapping, edits or no-op reason, consumer gates, review and outstanding obligations. Preserve frozen membership, attempt limits and failure evidence. Send verified lessons and corrections to the parent for one Hindsight and skill update. One extraction never closes a campaign.
