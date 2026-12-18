---
name: bof3-types
description: Identify and refine BOF3 types, fields, layouts and function prototypes from original accesses and consumers. Inspect current declarations and uses, then apply evidence-backed representation edits directly within the authorized scope.
metadata:
  compatibility: "Codex and Pi; BOF3 repository harness; Python 3.10+"
  author: BOF3
  version: "1.0.0"
  invocation: "$bof3-types"
  platform: BOF3
---

# BOF3 types

Identify and refine BOF3 types, fields, layouts, and prototypes from original accesses and consumers. Apply only evidence-backed representation edits in authorized scope.

## Task delegation

| Task | Read first |
| --- | --- |
| Target contract and declaration ownership | [Target contract](../bof3-re/references/target-contract.md) |
| Type refinement, casts, layout, declaration movement | [Type application](references/type-application.md) |
| Editing boundaries and recovery | [Editing recovery](../bof3-re/references/editing-recovery.md) |
| Harness type facts and checks | [$bof3-harness `types`](../bof3-harness/references/types.md#types) |
| Spelling-only names | `$bof3-naming` |
| Macro extraction | `$bof3-macros` |
| Lifting and byte gates | `$bof3-re` |

## Workflow

1. Resolve target and selected functions. Inspect [$bof3-harness `types`](../bof3-harness/references/types.md#types); use `--kind uses`, `storage`, or `all` for other facts. Missing or stale evidence blocks conclusions.
2. Before representation edits, cast reduction, or declaration movement, read [type application](references/type-application.md). Reuse target, shared, and PsyQ declarations; prove layout and ABI from original instructions and all consumers. Indexed storage leads and casts are insufficient.
3. Before edits read [editing recovery](../bof3-re/references/editing-recovery.md). Capture owned PRE, exact/partial measurements, and complete consumers; edit declarations and affected C directly; serialize shared writes.
4. Run [$bof3-harness `types`](../bof3-harness/references/types.md#types) and inspect consumer coverage, layout conflicts, unknowns, and native results. Check shared declarations under every owning target and obtain independent semantic review.
5. Report accepted refinements, measured preservation, unresolved layouts, and unfinished scope. Selected success does not complete a target; record successful matches through `$bof3-re` after the current live byte gate.
