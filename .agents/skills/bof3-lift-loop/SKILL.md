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

Run or resume bounded BOF3 lift, naming, type, macro, and cleanup campaigns in the current session. Bind caller scope and evidence pins, use disjoint target lanes, serialize shared writers, and preserve unrelated work. The coordinator schedules and resumes only: the ten target-disjoint lift lanes own implementation, recovery, drift checks, integration, verification and restoration of their own targets, and a separate assigned serialized writer lane owns authorized shared changes and delivery.

## Task delegation

| Task | Read first |
| --- | --- |
| Session ownership, handoffs, recovery, completion gates | [Mission protocol](references/mission-protocol.md) |
| Lane selection, batching, concurrency, partial lanes | [Lane protocol](references/lane-protocol.md) |
| Dirty-tree reconciliation or boundary conflicts | [Boundary conflicts](references/boundary-conflicts.md) |
| Harvest verified matching lessons | `$bof3-knowledge-farmer` |
| Native build or execution rules | `$bof3-re` |
| Lift, review, matching | `$bof3-re` |
| Naming debt or rename lanes | `$bof3-naming` |
| Type and layout ownership | `$bof3-types` |
| Macro extraction and consumer checks | `$bof3-macros` |
| Combiner grouping or cleanup | `$bof3-combiner` |
| Text or tooling refinement | `$bof3-text` |

## Stage routing

1. Reconcile. Inspect dirty paths and real handles. Skip accepted work only after current owner verification. Uncertain application or cleanup stops guarded writes.
2. **Select/scout.** Use `$bof3-harness lift batch` for disjoint screened lanes, `$bof3-harness lift next` for one target, and `$bof3-harness lift m2c` to validate selector evidence. `skipped` reasons are follow-ups: `data_head` needs a boundary split; `sdk_address` is already owned. Pass `--exclude SELECTOR` for refs that only measure partial. Mark partial lanes `kind: "partial"` with their carried ledger.
3. **Lift.** `$bof3-re` owns one function, clean C89, original-byte proof, truthful metadata, and the live gate. Verify the original return ABI; decompiler guesses prove nothing.
4. Review. A distinct reviewer checks changed content, original instructions, calls, representation, and scoped checks. The writer lane resolves unavailable native checks; a serial batch gate closes all lanes.
5. **Name.** `$bof3-naming` handles evidence-backed identities, rename lanes, relocation, and cosmetics. Preserve ABI, storage, and address identity; selected success never replaces unfiltered completion or approval.
6. **Types.** `$bof3-types` proves widths, signedness, fields, layout, and ownership. Unknown does not justify a no-op.
7. **Macros.** After naming and lifting, route extraction through `$bof3-macros`. Account for every lead; pass approved families to `$bof3-combiner` for enumerated invocations and complete native checks.
8. Finalize. Independent combined-source review, native/domain gates, and current envelopes. Record reusable before/after evidence in references, not source annotations.
9. Account/continue. Accept only verified scope. Preserve pins, refresh affected snapshots/index at safe checkpoints, requery consumers, route owned accepted work through the writer lane for commit, and never push.

## Campaign rules

- Delegate, observe, and close through exposed session tools only. Do not launch `codex`, model SDK/API, Pi runner, detached substitutes, shell wrappers, or workers that add orchestration.
- All lift lanes use [canonical workflow](../../../.pi/workflows/bof3-lift-lanes.js): one disjoint target per lane, serialized shared writes, coordinated naming/macro edits to relevant `include/` headers with full consumer checks, harness-managed index refresh and writer-lane-owned Git, lane-owned target sources/headers/Splat/symbols/target config, and an authorized writer lane for shared configuration. Report every shared change. Never discard or stage unrelated dirty work.
- Batch lane evidence with [lane-brief.py](scripts/lane-brief.py) once per lane and every selector; use `$bof3-naming` once per naming lane (`--no-check` when reusing a packet PRE). Batch selectors with `lift gate`, `asm-compare`, and `naming check`; do not write ad hoc diff or JSON-parser scripts.
- Use `bin/objdump` for PSX/EMI disassembly; host `objdump` cannot decode MIPS ELF. Bounded repo-relative searches only: `find /`, home/tmp-wide scans, and repository-root searches outside owned paths are prohibited. Harness source for a named defect lives under `tools/python/harness/`.
- Carry cumulative commands, attempts, outcomes, and missing history explicitly. Execution needs no allowance, call quota, or repair-round grant. Continue evidence-backed work; stop on acceptance, genuine blocker, or reviewed ladder exhaustion.
- Before native work read `$bof3-re`. Unmeasured results remain `unverified`/null; one exact lift or healthy tooling never proves whole-game completion. Return tool count, wall time, method, handles, checks/skips/risks, and per-selector disposition.

## Campaign safeguards

Each stage must return an evidence-bound disposition before its successor starts. Freeze both kinds of opportunity: fresh target-qualified boundaries and existing partials that still carry a named residual. Exclude duplicates, accepted/owned work and unresolved shared effects; read independent inputs in parallel. Bulk template/carve/clean-C-requeue levers are measured exhausted. Allocation/ordering residuals mark measured clean-C ceiling, not spelling debt. Do not invent worker IDs/parallelism. Select `bof3-naming` or `psx-rizin` when relevant without repeated skill approval; domain, sandbox, evidence, independent-review and rollback gates remain binding.

If delegation is unavailable, inspect or run safe local tools. Evidence-backed naming/type/macro no-ops only. Route docs repair to the active owning skill.
