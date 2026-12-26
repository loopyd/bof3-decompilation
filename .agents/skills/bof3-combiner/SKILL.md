---
name: bof3-combiner
description: Combine, refine, and clean up BOF3 source files with meaningful grouping, direct claim and layout edits, complete native member checks, and owned recovery.
metadata:
  compatibility: "Linux; Python 3.12+; BOF3 harness; C89; Sony PlayStation 1; PsyQ 3.7"
  author: Saber7ooth
  version: "1.0.1"
  invocation: "$bof3-combiner"
  platform: "Linux"
---

# BOF3 combiner

Combine or clean up BOF3 source files: meaningful grouping, direct claim/layout edits, complete native member checks, owned recovery.

## Task delegation

| Task | Read first |
| --- | --- |
| Target contract and edit boundaries | `$bof3-re` |
| Discovery | [Combiner discovery](references/discovery.md) |
| Metadata, claims, Splat, and source ownership | `$bof3-re` |
| Native execution and resource bounds | `$bof3-re` |
| Representation or type changes | `$bof3-types` |

## Workflow

1. Use `$bof3-harness combiner`, complete source bodies, current effective compiler settings. Treat calls, shared types/macros, storage, relationships as leads. Group only when it improves navigation or removes duplicate declarations/files; explain justified no-ops.
2. Establish complete membership from target claims, attached metadata, maps, Splat boundaries. Include every function in each writable source; preserve ranges, target ownership, external bindings, initialized data, BSS evidence. Missing identity, unsupported placement, or unresolved consumers block acceptance.
3. Capture owned PRE: deleted/absent files, metadata, manifest, layout, authorized compiler changes. Preserve unrelated dirty work and index state. Record live native PRE and per-source effective compiler/order. A common profile must survive movement; attached per-function settings may express it. Resolve conflicting profiles explicitly.
4. Edit authorized files directly. Keep metadata attached to definitions or standalone macro invocations; migrate source, headers, support claims, Splat C markers together; remove obsolete files and callers. Preserve distinct bodies, private declarations, visibility, include order, aliasing, volatility.
5. Collapse per-member verification into one bundle: `python3 .agents/skills/bof3-combiner/scripts/combiner-validate.py TARGET --selectors SEL1 SEL2 ...` runs the `$bof3-harness combiner` list/check and `$bof3-harness lift gate` over the full selector set; requery live asm-diff, byte-match or a distinct gap individually. Compile grouped source once, compare every member and reviewed data. Check affected callers, owning targets. One matching member or percentage does not establish preservation.
6. Obtain independent review of grouping value, scope, behavior, ABI, ranges, profiles, bindings, and checks. After the live gate, record progress only through `$bof3-re`, then recheck edited records.
7. After failure, confirm writer termination, keep applied batches, fix the cause, and restore only when explicitly authorized. Uncertain cleanup stops mutation; retain PRE/POST, evidence, and real handles. Preserve campaign membership, attempt limits, and unfinished duties.

## Macro families

After naming, lifting and macro review, use `bof3-combiner` for authorized grouping and `bof3-reviewer` for independent checks. Reuse the supplied pool or pipe `[{"combiner":{"command":"list","target":"TARGET","limit":10,"json":true}}]` to `bin/harness`. Inspect `invocation_families`, `family_total` and `families_truncated` separately from record truncation. A family is a lead, never approval.

Partition by target, bound definition and effective compiler profile. Verify every `source_members` entry, including siblings outside the family. Check `variant_candidates` against the definition and original accesses. Follow `src/bof3/battle/battle03DispatchTables.c`: one cohesive file per compatible family, one metadata block per standalone invocation, named variant enumerators, separate shapes for different control flow. Preserve order and placement. Keep incompatible groups separate. Do not rewrite an `already_grouped` family without a concrete improvement.

Run `python3 .agents/skills/bof3-combiner/scripts/combiner-validate.py TARGET --selectors …` with the full selector set to collapse the combiner-check and lift-gate sequence into one bundle; one guarded compilation compares all members of a grouped unit. Check every affected consumer and reviewed data section, then run the scoped native gate. Send verified corrections to the parent for skill and Hindsight updates.

## Obligations

A target-wide check reports mechanical facts only because the alternative compares every record in the target. Separate scoped success from campaign completion. Preserve spellings and order unless independently justified; check static-name collisions, visibility, include order, initialization, aliasing, and volatile behavior. Never silently drop path-specific settings; record conflicting profiles explicitly. Preserve partial-result constraints and campaign membership. No transaction, ranking, or recovery script is required.
