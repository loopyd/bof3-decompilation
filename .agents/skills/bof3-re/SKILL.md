---
name: bof3-re
description: Lift or review a target-qualified BOF3 function, match original bytes, edit target-owned maps/layout, or normalize proven duplicates. Promote only evidence-backed facts.
metadata:
  compatibility: "Codex and Pi; BOF3 repository harness; Python 3.10+"
  author: BOF3
  version: "1.0.0"
  invocation: "$bof3-re"
  platform: BOF3
---

# BOF3 RE

Lift, audit, review, or repair target-qualified BOF3 functions. Work from original bytes, current target metadata, and live gates; return only evidence-backed changes.

## Task delegation

| Task | Read first |
| --- | --- |
| Standing authority and parent/worker boundaries | [Native execution](references/native-execution.md#authority-and-profile) |
| Python harness, CLI, or skill-script work | [Tooling contract](references/tooling-contract.md) |
| Target identity, layout, memory APIs, or manifests | [Target contract](references/target-contract.md), [memory API](references/memory-api.md) |
| Lift a function | [Reverse protocol](references/reverse/mission-protocol.md) |
| Review a lift or changed source | [Review checklist](references/review/review-checklist.md), [non-match sharing](references/review/sharing-nonmatches.md) |
| Compiler, assembler, linker, registry, or invocation change | [Pipeline validation](references/pipeline-validation.md) |
| Match or repair a first/partial source | [Match loop](references/match-loop.md), [matching knowledge](references/matching-knowledge.md) |
| Function identity, behavior, progress, or macro metadata | [Metadata maintenance](references/metadata.md) |
| Data, fragment, clone, or shape eligibility | [Levers](references/match-loop.md#eligible-condition-levers) |
| Existing lift diagnosis or read-only audit | [Parent diagnosis](references/parent-diagnosis.md) |
| Failed edit, rollback, or recovery | [Editing recovery](references/editing-recovery.md) |
| Native execution or payload delivery | [Native execution](references/native-execution.md) |

## Operating rules

- Selectors use `TARGET@0xADDRESS` or `BIN/FAMILY/ARCHIVE.EMI#INDEX@0xADDRESS`.
- Reuse the one startup [role prefill](../bof3-harness/references/context.md#context). Request missing evidence via JSON stdin. Use [$bof3-harness `lift asm-diff`](../bof3-harness/references/lift.md#asm-diff), [$bof3-harness `lift byte-match`](../bof3-harness/references/lift.md#byte-match), [$bof3-harness `lift companion-check`](../bof3-harness/references/lift.md#companion-check), and [$bof3-harness `lift gate`](../bof3-harness/references/lift.md#gate) for live evidence. Use [$bof3-harness `source symbols`](../bof3-harness/references/source.md#symbols) for naming debt.
- Original PS-X headers, bytes, and `t_addr` outrank tools; `runtime address - load address = payload offset`. Targets stay independent; never copy extern addresses across targets.
- C89 only. No register pinning, `REGISTER_PIN`, numeric bindings, `CLOBBER_*`, `barrier()`, artificial empty asm, alias/no-op substitutes, or `do { ... } while (0)` and equivalent single-pass loop tricks. Reject even byte-exact hacks. Keep manifest-owned `symbols.c` `WEAK_SYMBOL_AT`; no handwritten asm or unapproved `INCLUDE_ASM`.
- Match under the owning effective compiler and attached settings. SDK externals use official PsyQ names/maps/headers; never lift SDK bodies. Unknown fields use `unk_XX`; canonical map names. `internal.h` order: guard, includes, types, extern data, prototypes, macros/helpers.
- Use fresh indexed evidence. Stale analysis triggers automatic recovery and one retry. If readiness reports stale inputs, run `analysis index` automatically outside pinned transactions. Report failed recovery; never hand-edit caches.
- Parent commits only with explicit approval. Workers return proposals; they do not refresh pinned inputs or self-accept. Commit tooling tests only when explicitly requested.
- Before first native build, read [native execution](references/native-execution.md). Before stalled sweeps read [compiler evidence](references/matching-knowledge.md#compiler-evidence); before boolean return changes read [boolean return expansion](references/matching-knowledge.md#boolean-return-expansion); before shared narrow loads read [narrow load sharing](references/matching-knowledge.md#narrow-load-sharing-and-real-value-reuse).
- Complete the live gate once per edited candidate; use mission `just check` and [$bof3-harness `lift status`](../bof3-harness/references/lift.md#status) only for explicit requests or parent-owned tooling/config work. Return tool count, wall time, method, actual evidence, and remaining obligations.
- Preflight a batch of source edits before applying: confirm every anchor is unique (`text.count(anchor) == 1`), sort the `(start, end, replacement)` spans, reject overlaps and apply in reverse order; repeat the preflight against the new intermediate for dependent edits, and recheck generated paths and the baseline digest before submission.
- During a lift the CLI, its `--help` and the references are the contract; do not read `tools/python/harness/*.py` to interpret normal gate/analysis output. Reserve harness-source inspection for a named harness defect, preferring `--help` or the context pipe first.

## Scope

Before declarations, search target `internal.h`/`symbols.txt`, `include/`, PsyQ map/report, then index/siblings. Reuse types/names; extend evidenced structs; no parallel declarations.

Companion record proves catalog identity and original `jal`, not ABI/ownership/residency. Require reviewed callee boundary, ABI, local map ownership, caller prototype and passing companion-check; otherwise escalate. No global catalog scan.

## Fast evidence

| Need | Command / limit |
| --- | --- |
| Missing brief | `python3 .agents/skills/bof3-lift-loop/scripts/lane-brief.py SELECTOR...` once per lane, or `function-brief.py TARGET@0xADDRESS` for one selector; no repeated constituent queries |
| MIPS disassembly | `bin/objdump` (wraps the PsyQo MIPS objdump); host `objdump` cannot decode PSX ELF; never run unbounded `find /` or home/tmp scans |
| Existing-C diagnosis | [$bof3-harness `lift asm-diff`](../bof3-harness/references/lift.md#asm-diff); batch `lift asm-compare` with `selectors`, `context: 3`, `decode_json: true` and optional `passes: true` for aligned rows and RTL/CSE; no broad status per edit |
| First/ambiguous hunk | `asm-diff --detail full` once per changed candidate; no repeated full diffs |
| Accept/review | [$bof3-harness `lift byte-match`](../bof3-harness/references/lift.md#byte-match), live not cached |
| Relevant declared companion | [$bof3-harness `lift companion-check`](../bof3-harness/references/lift.md#companion-check); no global catalog scan |

Prefer repository `bin`. For a named harness defect, inspect `tools/python/harness/`; do not search the repository root or filesystem for harness files. Use `bin/objdump` for MIPS disassembly; host `objdump` cannot decode PSX ELF, and `find /` or home/tmp-wide scans are prohibited. Use `source splat`/`m2ctx`/`m2c` only for missing evidence. Reserve `lift status` for parent disposable audits. Keep ordinary lift/match/review/pipeline contexts free of naming-evidence bodies. No lift behavior tests; tooling tests only when explicitly requested.

## Selection and evidence rules

Honor selected function/group. None supplied: use [$bof3-harness `lift batch`](../bof3-harness/references/lift.md#batch) for disjoint screened lanes or [$bof3-harness `analysis query`](../bof3-harness/references/analysis.md#query) to rank one target; either way, wait for the parent to choose. Query `calls`/`duplicates` only for missing ABI/duplicate evidence. Read generated asm/index for concrete tasks and invoke `$psx-rizin` for concrete questions. Report map/Splat-caused Rizin/index staleness to the parent.

Signatures come from callers/callees, not m2c stubs. Edit owned C and only evidence-required header/map/Splat.
