---
name: bof3-lift-loop
description: Orchestrate re, naming, type, macro, combiner campaigns through active-session missions, target-local lanes and shared writes.
metadata:
  compatibility: "Linux; Python 3.12+; BOF3 repository harness"
  author: Saber7ooth
  version: "1.0.1"
  invocation: "$bof3-lift-loop"
  platform: "Linux"
---

# BOF3 lift loop

Own selection, scheduling, handoffs, retries and recovery. Run the [canonical workflow](../../../.pi/workflows/bof3-lift-lanes.js) in the active session. Delegate matching and probe decisions to `$bof3-re`.

## Task delegation

| Task | Read first |
| --- | --- |
| Session ownership, handoffs, recovery, completion gates | [Mission protocol](references/mission-protocol.md) |
| Lane selection, batching, concurrency, partial lanes | [Lane protocol](references/lane-protocol.md) |
| Compact verified lessons from finished lift lanes | `$bof3-knowledge-farmer` (automatic, Markdown only) |
| Dirty-tree reconciliation or boundary conflicts | [Boundary conflicts](references/boundary-conflicts.md) |
| Native builds, execution, lifts, review, matching | `$bof3-re` |
| Existing partial, including recovery | [Partial probes](../bof3-re/SKILL.md#partial-probes) |
| Naming debt or rename lanes | `$bof3-naming` |
| Type and layout ownership | `$bof3-types` |
| Macro extraction and consumer checks | `$bof3-macros` |
| Combiner grouping or cleanup | `$bof3-combiner` |
| Text or tooling refinement | `$bof3-text` |

## Stage routing

1. Inspect dirty paths and real handles. Stop guarded writes on uncertain application or cleanup. Skip accepted work only after current owner verification.
2. Freeze fresh boundaries and partials with named residuals. Parent queries inventory directly. Exclude duplicates, owned work and unresolved shared effects. Read independent inputs in parallel.
3. Follow lane protocol for selection and recovery. Require clean C89, original bytes and return ABI, truthful metadata and live gate. Decompiler guesses prove nothing. A 100% lift skips reviewer dispatch. Review nonmatches after five attempts.
4. Prove names, widths, signedness, fields, layout and ownership. Preserve ABI, storage and address identity through renames, moves and cosmetic edits. Selected success never replaces unfiltered completion or approval. Require evidence even for naming/type/macro no-ops.
5. After naming and lifting, account for every macro lead. Send approved families to combiner for enumerated invocations and full consumer checks.
6. Require independent combined-source verification, current envelopes and native/domain gates. Refresh affected snapshots/index at safe checkpoints and requery consumers. Only assigned serialized writer commits verified scope. Never push.

## Campaign rules

- Use exposed session tools to delegate, observe and close. No `codex`, model SDK/API, Pi runner, detached substitutes, shell wrappers or worker orchestration. Without delegation, inspect or run safe local tools only. Never invent handles or parallelism.
- Read `$bof3-re` before native work. Select `$bof3-naming` or `$psx-rizin` as needed without repeated skill approval. Preserve sandbox, evidence, applicable independent review and rollback gates.
- Require evidence-bound disposition before each successor. Return tool count, wall time, method, handles, checks/skips/risks and per-selector disposition.

## Campaign safeguards

Preserve unrelated work and pins. Report every shared change. Treat measured bulk
template/carve/clean-C-requeue exhaustion and allocation/ordering ceilings as
closed until evidence changes, not spelling debt. Route documentation repairs and
reusable before/after evidence to owning skill references, not source annotations.
