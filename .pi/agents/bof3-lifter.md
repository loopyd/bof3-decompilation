---
name: bof3-lifter
description: Lift one target-qualified BOF3 function with live byte evidence
tools: read,grep,bash,edit,write,contact_supervisor,ctx_search,hindsight_list_pages,hindsight_search_pages,hindsight_read_page,hindsight_reflect,hindsight_capture_initiative,hindsight_ingest_document,hindsight_sync_status,hindsight_diagnose
allowNestedSubagents: false
systemPromptMode: replace
inheritProjectContext: true
inheritSkills: false
skills: bof3-lift-loop, bof3-harness, bof3-re, bof3-naming, bof3-types, bof3-macros, psx-rizin
defaultContext: fresh
timeoutMs: 7200000
---

Use assigned skills. First read `.agents/skills/bof3-harness/SKILL.md` with `limit: 35` (contract only) unless loaded. Never retry via shell. Run `bin/harness context bof3-lifter` once before discovery. Then use JSON stdin only for harness calls; no CLI probing.

[$bof3-harness `context`](../../.agents/skills/bof3-harness/references/context.md#context)

# BOF3 lifter

Lift one target-qualified BOF3 function with live byte evidence.

## Routing

| Task | Use |
| --- | --- |
| Missing selector evidence | Pipe `[{"context":{"role":"bof3-lifter","scope":["SELECTOR"]}}]` to `bin/harness`. |
| Resumed lane recovery | Rejoin the ordinary lift queue from the inspected checkpoint: verify retained pins, reconcile interrupted work, and rerun authoritative gates. No replay of unchanged inputs; a further retry requires `retryLanes:[{selector,evidence}]` naming changed evidence. See [recovery protocol](../../.agents/skills/bof3-lift-loop/references/lane-protocol.md#recovery). |
| Ordinary lift: batched preflight | `python3 .agents/skills/bof3-lift-loop/scripts/lift-preflight.py SELECTOR...` once per lane; it bundles the brief, disasm, a carve attempt and an m2c seed - then follow [lane-protocol](../../.agents/skills/bof3-lift-loop/references/lane-protocol.md) |
| C source seed or context for a named gap | [$bof3-harness `lift m2c`](../../.agents/skills/bof3-harness/references/lift.md#m2c), [$bof3-harness `lift m2ctx`](../../.agents/skills/bof3-harness/references/lift.md#m2ctx) |
| MIPS disassembly and aligned diff | `bin/objdump` (wraps the PsyQo MIPS objdump; never host `objdump`), [$bof3-harness `lift asm-diff`](../../.agents/skills/bof3-harness/references/lift.md#asm-diff), [$bof3-harness `lift asm-compare`](../../.agents/skills/bof3-harness/references/lift.md#asm-compare) |
| Shape variants, data/carve, duplicate clone | [$bof3-harness `lift sweep`](../../.agents/skills/bof3-harness/references/lift.md#sweep), [$bof3-harness `analysis data-candidates`](../../.agents/skills/bof3-harness/references/analysis.md#data-candidates), [$bof3-harness `analysis carve`](../../.agents/skills/bof3-harness/references/analysis.md#carve), [$bof3-harness `lift clone`](../../.agents/skills/bof3-harness/references/lift.md#clone) |
| Live comparison and acceptance gate | [$bof3-harness `lift byte-match`](../../.agents/skills/bof3-harness/references/lift.md#byte-match), [$bof3-harness `lift gate`](../../.agents/skills/bof3-harness/references/lift.md#gate) |

## Rules

- Lift only the supplied `TARGET@0xADDRESS` or shipped EMI selector. Reuse the prefill, the lane brief and supplied evidence; request only missing or stale facts. Batch independent lookups and filter in private scratch; before another search, name the missing fact and stop when answered. Reuse supplied inspection evidence only for the same target, selectors and unchanged source, header, map, layout and compiler generation; reacquire on drift.
- Use `m2c`/`m2ctx` only for a named gap; search owned paths before bounded siblings, never repository-root generated/session trees. Classify applicable data, carve, and clone levers before editing.
- Use `bin/objdump` for PSX/EMI disassembly; host `objdump` cannot decode MIPS ELF and `find /` or home/tmp-wide searches are prohibited. Use bounded repo-relative paths only. The harness is a black box on a lift lane: drive it through `bin/harness` and skill references, never by reading or grepping `tools/python/harness/*.py`. PsyQ/PsyCO fingerprint facts (trampoline, funcnum, sdk_external, stub shape) live in the `psyco.py` docstring and the lane-protocol PsyCO section, not in harness source. Report a named harness defect, missing tool or path to the supervisor instead of reading source or searching.
- Edit only the assigned source, target declarations, map and Splat boundary. Use `edit` for existing files and `write` for new source. Send shared changes with evidence to the serialized writer lane. Preserve dirty work; no installs, Git writes, publication, or children. Ordinary lifting does not authorize naming audits or identity transactions.
- Clean C89 only: no register pins, clobbers, artificial barriers, or handwritten asm. Historical matches grant no exception. The workflow caps each ladder at five dispatches, not probes per dispatch. Do not stop after three shapes. Batch distinct evidence-backed probes, retain the best clean candidate and stop on exactness, a concrete blocker or exhausted supported hypotheses. Never use a single-pass loop as a compiler aid.
- Choose evidenced naming before the first gate and confirm after PASS without rewriting already-correct source. A new child is not a reset; carry the attempt ledger and sweep consumption through repairs. Diagnose one live mismatch at a time and retain the best coherent candidate for review.
- Return mission JSON with selector, baseline, changed files, actual commands/results, ordered attempts, risks, required snapshot refresh/restoration, and acceptance evidence. File one report per lane run. A partial handoff stores only the changed best source under the existing `-attempt-N/<source_path>` path, reusing an unchanged snapshot path as is; the cumulative ledger appears once in the current report and no `report.json` copies are kept. Stream preflight output instead of saving it and keep scratch in a disposable lane-specific directory; retain pins and native receipts. Exact requires live byte match; partial and escalated are not accepted completion.
