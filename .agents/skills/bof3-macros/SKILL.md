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

Find, apply, or review useful BOF3 macro extractions with direct edits and complete native consumer checks.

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

1. Bind target, functions, paths, and mission bounds. Inspect [$bof3-harness `macros`](../bof3-harness/references/macros.md#macros) facts and existing definitions. Read [selection](references/selection.md) before choosing an extraction; justify no-ops and retain rejection/deferral/failure reasons in the owning task. Lift-lane edits make the target Rizin snapshot/reverse index stale until the parent serial refresh: never refresh or edit caches in a lane; use read-only `analysis query --allow-stale macros`/`macro-uses` plus source/header inspection per [selection](references/selection.md) and [lane handoff](references/existing-abstractions.md#lane-handoff).
2. Explain the useful operation, meaningful parameters, and clearer call sites. Inspect every selected member. Require the instruction floor/top-N, at least three uses, size-first ranking, and human value.
3. Read [application](references/application.md) and [editing recovery](../bof3-re/references/editing-recovery.md) before edits. Edit authorized source, headers, and manifests directly.
4. Review parameter mapping, every use site, evaluation count, side effects, precedence, conversions, aliasing, volatility, and all consumers. Run [$bof3-harness `macros`](../bof3-harness/references/macros.md#macros) for mechanical facts when the index is fresh, then one [$bof3-harness `lift gate`](../bof3-harness/references/lift.md#gate) per affected target covering every affected selector. A stale-index no-match stays source-only with the limitation recorded; never apply an unverified match. Obtain independent review; missing coverage blocks acceptance.
5. Report scope, edits or no-op rationale, checks, review, and remaining obligations. Preserve frozen campaign membership and attempt limits; one extraction does not close a campaign.
