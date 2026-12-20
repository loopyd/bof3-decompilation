---
name: bof3-combiner
description: Combine or clean up BOF3 source files with meaningful grouping, direct claim and layout edits, complete native member checks, and owned recovery.
metadata:
  compatibility: "Codex and Pi; BOF3 repository harness; Python 3.10+"
  author: BOF3
  version: "1.0.0"
  invocation: "$bof3-combiner"
  platform: BOF3
---

# BOF3 combiner

Combine or clean up BOF3 source files with meaningful grouping, direct claim and layout edits, complete native member checks, and owned recovery.

## Task delegation

| Task | Read first |
| --- | --- |
| Target contract and edit boundaries | [Target contract](../bof3-re/references/target-contract.md), [editing recovery](../bof3-re/references/editing-recovery.md) |
| Qualifier or scratchpad argument-table cleanup | [Cleanup discovery](references/cleanup.md) |
| Metadata, claims, Splat, and source ownership | [Metadata rules](../bof3-re/references/metadata.md) |
| Native execution and resource bounds | [Native execution](../bof3-re/references/native-execution.md) |
| Source relocation and path-only batches | [Lane playbook](../bof3-naming/references/lane-playbook.md#source-relocation) |
| Representation or type changes | `$bof3-types` |
| Failed comparison or authorization rollback | [Editing recovery](../bof3-re/references/editing-recovery.md#failure-and-continuation) |

## Workflow

1. Bind target, selected functions, paths, and mission limits. Use [$bof3-harness `combiner`](../bof3-harness/references/combiner.md#combiner), complete source bodies, and current effective compiler settings. Treat calls, shared types/macros, storage, and relationships as leads. Group only when it improves navigation or removes duplicate declarations/files; explain justified no-ops.
2. Establish complete membership from target claims, attached metadata, maps, and Splat boundaries. Include every function in each writable source; preserve ranges, target ownership, external bindings, initialized data, and BSS evidence. Missing identity, unsupported placement, or unresolved consumers block acceptance.
3. Capture owned PRE: deleted/absent files, metadata, manifest, layout, and authorized compiler changes. Preserve unrelated dirty work and index state. Record live native PRE and per-source effective compiler/order. A common profile must survive movement; attached per-function settings may express it. Resolve conflicting profiles explicitly.
4. Edit authorized files directly. Keep metadata attached to definitions or standalone macro invocations; migrate source, headers, support claims, and Splat C markers together; remove obsolete files and callers. Preserve distinct bodies, private declarations, visibility, include order, aliasing, and volatility.
5. Run [$bof3-harness `combiner`](../bof3-harness/references/combiner.md#combiner), live asm-diff, byte-match, and [$bof3-harness `lift gate`](../bof3-harness/references/lift.md#gate) for affected selectors; compile grouped source once and compare every member and reviewed data. Check affected callers and owning targets. One matching member or percentage does not establish preservation.
6. Obtain independent review of grouping value, scope, behavior, ABI, ranges, profiles, bindings, and checks. After the live gate, record progress only through [metadata maintenance](../bof3-re/references/metadata.md), then recheck edited records.
7. After failure, confirm writer termination, keep applied batches, fix the cause, and restore only when explicitly authorized. Uncertain cleanup stops mutation; retain PRE/POST, evidence, and real handles. Preserve campaign membership, attempt limits, and unfinished duties.

## Macro families

After naming, lifting and macro review, use `bof3-cleaner` for authorized grouping and `bof3-reviewer` for independent checks. Reuse the supplied pool or pipe `[{"combiner":{"command":"list","target":"TARGET","limit":10,"json":true}}]` to `bin/harness`. Inspect `invocation_families`, `family_total` and `families_truncated` separately from record truncation. A family is a lead, never approval.

Partition by target, bound definition and effective compiler profile. Verify every `source_members` entry, including siblings outside the family. Check `variant_candidates` against the definition and original accesses. Follow `src/bof3/battle/battle03DispatchTables.c`: one cohesive file per compatible family, one metadata block per standalone invocation, named variant enumerators, separate shapes for different control flow. Preserve order and placement. Keep incompatible groups separate. Do not rewrite an `already_grouped` family without a concrete improvement.

Pipe `[{"combiner":{"command":"check","target":"TARGET","selectors":["SELECTOR"],"json":true}}]` with the full selector set. One guarded compilation compares all members of a grouped unit. Check every affected consumer and reviewed data section, then run the scoped native gate. Send verified corrections to the parent for skill and Hindsight updates.

## Obligations

A target-wide check reports mechanical facts only because the alternative compares every record in the target. Separate scoped success from campaign completion. Preserve spellings and order unless independently justified; check static-name collisions, visibility, include order, initialization, aliasing, and volatile behavior. Never silently drop path-specific settings; record conflicting profiles explicitly. Preserve partial-result constraints and campaign membership. No transaction, ranking, or recovery script is required.
