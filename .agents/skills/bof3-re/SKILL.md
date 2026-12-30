---
name: bof3-re
description: Reverse engineer, lift, audit, review, or repair target-qualified BOF3 functions; match original bytes 1:1, edit target-owned maps and layout, normalize proven duplicates, and promote only evidence-backed facts.
metadata:
  compatibility: "Linux; Python 3.12+; BOF3 repository harness; C89; Sony PlayStation 1; PsyQ 3.7"
  author: Saber7ooth
  version: "1.0.1"
  invocation: "$bof3-re"
  platform: "Sony PlayStation / PS1 / PSX"
---

# BOF3 RE

Use original bytes, current target metadata and live gates. Return only evidenced changes.

## Task delegation

| Task | Read first |
| --- | --- |
| Standing authority and parent/worker boundaries | [Native execution](references/native-execution.md#authority-and-profile) |
| Python harness, CLI, or skill-script work | [Tooling contract](references/tooling-contract.md) |
| Target identity, layout, memory APIs, or manifests | [Target contract](references/target-contract.md), [memory API](references/memory-api.md) |
| Lift a function | [Reverse protocol](references/reverse/mission-protocol.md) |
| Review a lift or changed source | [Review checklist](references/review/review-checklist.md), [non-match sharing](references/review/sharing-nonmatches.md) |
| Compiler, assembler, linker, registry, or invocation change | [Pipeline validation](references/pipeline-validation.md) |
| Match or repair C | [Partial probes](#partial-probes), [match loop](references/match-loop.md), [probe method](references/match-loop.md#probe-method), [matching knowledge](references/matching-knowledge.md) by symptom |
| Function identity, behavior, progress, or macro metadata | [Metadata maintenance](references/metadata.md) |
| Data, fragment, clone, or shape eligibility | [Levers](references/match-loop.md#eligible-condition-levers) |
| Existing lift diagnosis or read-only audit | [Parent diagnosis](references/parent-diagnosis.md) |
| Failed edit, rollback, or recovery | [Editing recovery](references/editing-recovery.md) |
| Native execution or payload delivery | [Native execution](references/native-execution.md) |

## Packet-first decisions

No catalog or empty sweep. Choose your own sequence of experiments from `matching_knowledge`, numbered `source_text` and compiler evidence. The excerpts are examples, not a prescribed ladder. Use `sweeps_remaining` to budget batches; reserve the best semantically reviewed improvement across all batches. Request `source_page` only for missing lines. Each `sweep.args.variants` entry needs `probe:{line,stage,cause,fix,why}`. Cite a `trace` source line and earliest supported stage (`rtl`, changed `cse`, or `emitted` for later/unknown). Predict which integer `targets` key will be fixed. Explain why in 12–180 characters. Test allocation, scheduling, lowering or aliasing. After a miss, change the dependency using `probe_feedback`. A fixed instruction does not prove the cause. Declare C89 locals first. Preserve arithmetic and visible accesses. When ideas run out, use `guidance`, `probe_feedback`, trace and targets to derive a distinct safe hypothesis inline. Keep the same packet, deadline and attempt. A plateau or duplicate is not a stop. For a concrete blocker only, add `findings.blocker` as `unsafe access: ...`, `source drift: ...`, `missing evidence: ...` or `tool failure: ...` with 12–300 characters of evidence. On `next_action:final_gate`, send only the assigned `findings` with `final_gate` immediately.

## Experiment selection

Pin the selector, baseline, history snapshot, policy version and seed. The planner reserves `proposed` slots for lifter inputs and `exploration` slots for distinct untried families, then fills remaining capacity by rank. `pairs` caps combined candidates. The integer score adds evidence, smoothed family success and novelty, then subtracts work and risk. Read `components`, `samples` and `reason` before interpreting priority. A rank is not permission to publish.

Example: with seed 41, three candidate slots, one lifter slot and one exploration slot, a lifter `order-locals` proposal and two untried `conditional-magnitude` edits yield `lifter`, `exploration`, then `rank`. With no lifter input, ranked selection can reuse the free slot. Changing worker count does not change selection.

## Experiment batch accounting

Limit each attempt to its assigned deadline and 1–50 native batches. A rejected proposal does not consume a scored sweep. Candidate slots bound selection; worker slots bound simultaneous native work. Preserve plan order. For each listed candidate count exactly one disposition: `rejected` before measurement, `unrun` before admission, `cancelled` during execution, `failed` on worker or evidence error, or `scored` with native evidence. Keep pre-plan proposal rejections separate from the selected batch. The five disposition counts must sum to the listed candidate count. Only complete, fully scored, generation-matched batches can update ranking or supply a promotion candidate. Stop on uncertain process cleanup; retain evidence and do not publish.

## Partial probes

Read classification `observed` as an instruction comparison and `hypotheses` as alternative explanations. `target` counts original instructions from zero. Negative targets encode an insertion before `-target - 1`; `extra` numbers insertions there. Compare `observations` by source line and check `gaps` first. For example, a CSE operation with no RTL observation in a truncated dump does not prove that CSE introduced it.

1. Call `bof3_harness` with the assigned `lift packet` request once per partial. For an existing exact, return the gate and `bof3-namer` handoff unchanged. Never start a sweep for it. Use `declarations` and `source_text` (`source_page` for missing lines), `rows` (normalized MIPS: index original → current; no arrow means identical, ∅ means absent) and `passes` directly. Use `selector` verbatim and `source_sha256` for drift. No key dumps, inventories, custom diagnostics, repeat preflight or baseline gate. Use `base_types` directly. Never guess include paths. In packet-first mode use only the returned requests. Outside packet-first mode, for a named gap use `project_headers`, `private_headers`, `symbols`, `cited_siblings` (read-only C leads, never packet or gate targets) or saved `packet` fields `diff.window.rows` and `diff.compiler.passes[PASS].lines[].text`. Never regenerate a packet for omitted fields.
2. Compare `passes` (selected operations by dump line, excluding register notes) in RTL → CSE → emitted code order. Check `omitted_middle` and `next_offset`. If both passes agree but output differs, test a later scheduling or value-use dependency, not a spelling change. Never infer the exact pass from missing evidence. Use `focus` as aligned opcode leads, not proof of cause. For a width mismatch isolate signedness from load ordering. For multiple deltas isolate one value lifetime and one independent ordering constraint before combining. Predict the instruction change for each hypothesis. Call `bof3_harness` with the returned `sweep` request (`lift family`). Add `args.variants` as `[{"name":"ordering","probe":{"line":8,"stage":"emitted","cause":"scheduling","fix":6,"why":"Both passes retain the sum; shorten its lifetime to delay the store."},"edits":[{"start":8,"end":9,"replacement":"    sum = a + b;"}]}]`. Use unique names. Within each variant, replace nonoverlapping ranges of the pinned original source. Both line numbers are 1-based and inclusive; set `start` and `end` equal for one line. Inspect gaps first. Include indentation but omit line labels and the final newline. Batch IDs are automatic. Reuse declared types; do not assume host typedefs. A duplicate-only submission is not a measurement. On `require_new_evidence`, use the rejected shapes or missed predictions to change the dependency. Repeated plateaus retire a hypothesis, not the packet. Change the tested dependency, target or compiler mechanism inline; novel assembly resets the streak. Before another sweep record the variant, delta and prediction. `new_diffs` counts distinct assembly diffs unseen in this packet’s successful sweeps. On `require_new_evidence`, test the next distinct hypothesis in this attempt. On `final_gate`, close immediately. A tie alone is not progress.
3. Keep the packet path and deadline unchanged. The tool checks C89 syntax and measures natively. Use inline scores and patch deltas. If all variants miss the same original operation, change the underlying dependency rather than repeating equivalent spellings. `removed` and `added` count signed diff lines versus baseline, not confirmed fixes. Compare order, register and width effects separately. Combine controls only when each changes a distinct residual without conflicting effects. For a named gap outside packet-first mode, inspect the corresponding `[0].result.variants` row once. No temporary diagnostic files. Never install diagnostic variants on live C, run `bin/cc`, discover flags, build a scorer, compile per variant or generate Cartesian grids. On failure report command and error.
4. Treat `DIFF` as a measurement. Call `bof3_harness` with the returned `final_gate` request once. For automatic reporting add `args.findings` as the assigned semantic object. Return its stage result directly. Otherwise use the returned gate, snapshot and measured report. Never reconstruct the CLI or remove receipts. Use its `sweep_totals` verbatim. When authorized by `retain_improvement:true`, select one reviewed `improved_candidates` basename via `findings.variant` and describe the residual. Require a strict match gain, equal byte sizes, unchanged behavior, ABI and visible accesses. Only the harness may install partials. Otherwise omit `variant`. Carry rejected attempts across retries. Stop without a new evidence-backed hypothesis.

## Operating rules

- Select `TARGET@0xADDRESS` or `BIN/FAMILY/ARCHIVE.EMI#INDEX@0xADDRESS`. Original PS-X headers, bytes and `t_addr` outrank tools. `runtime address - load address = payload offset`. Never copy extern addresses across independent targets.
- C89, owning effective compiler and attached settings only. Reject even byte-exact register pinning, `REGISTER_PIN`, numeric bindings, `CLOBBER_*`, `barrier()`, artificial empty asm, alias/no-op substitutes and `do { ... } while (0)` or equivalent single-pass tricks. Keep manifest-owned `symbols.c` `WEAK_SYMBOL_AT`. No handwritten asm or unapproved `INCLUDE_ASM`.
- Keep SDK external: official PsyQ names/maps/headers, never lift bodies. Use canonical map names and `unk_XX` for unknown fields. `internal.h`: guard, includes, types, extern data, prototypes, macros/helpers.
- Require fresh index. Stale analysis → automatic recovery and one retry. Stale readiness inputs → automatic `analysis index` outside pinned transactions. Report failures; never edit caches. Workers propose only: no pinned refresh or self-acceptance. Parent commits only with explicit approval. No lift behavior tests; tooling tests and their commits only on explicit request.
- Read [native execution](references/native-execution.md) before first native build, [compiler evidence](references/matching-knowledge.md#compiler-evidence) before stalled sweeps, [boolean return expansion](references/matching-knowledge.md#boolean-return-expansion) before boolean return changes and [narrow load sharing](references/matching-knowledge.md#narrow-load-sharing-and-real-value-reuse) before shared narrow loads.
- For dependent edits, submit one replacement covering the affected pinned lines. The harness checks ranges, overlaps, generated paths and the baseline digest before measurement.
- Run `bof3_harness({"action":"lift gate"})` once per edited candidate. Reserve mission `just check` and `bof3_harness({"action":"lift status"})` for explicit requests or parent tooling/config work (including disposable status audits). Report tool count, wall time, method, evidence and obligations.

## Scope

Before declaring, search target `internal.h`/`symbols.txt`, `include/`, PsyQ map/report, then index/siblings. Reuse names/types; extend evidenced structs without parallel declarations.

Companion record proves catalog identity and original `jal`, not ABI, ownership or residency. Require reviewed callee boundary, ABI, local map ownership, caller prototype and passing companion-check. Otherwise escalate.

## Fast evidence

Reuse `bof3_harness({"action":"context","args":{"role":"<role>"}})` once. Request missing evidence through `bof3_harness`. Never read or search harness source. Report defects. Use `bof3_harness({"action":"source splat"})`, `bof3_harness({"action":"lift m2ctx"})` or `bof3_harness({"action":"lift m2c"})` only for gaps. Use `bof3_harness({"action":"source symbols"})` for naming debt; omit naming-evidence bodies from ordinary lift/match/review/pipeline contexts.

| Need | Command / limit |
| --- | --- |
| Missing brief | Use `$bof3-lift-loop` once per lane or [function-brief.py](scripts/function-brief.py) `TARGET@0xADDRESS` for one selector. |
| Prepared workspace smoke check | `python3 .agents/skills/bof3-re/scripts/test-skill-scripts.py` |
| MIPS disassembly | `bin/objdump` (wraps the PsyQo MIPS objdump); host `objdump` cannot decode PSX ELF; never run unbounded `find /` or home/tmp scans |
| Existing-C diagnosis | `bof3_harness({"action":"lift asm-diff"})`; batch `lift asm-compare` with `selectors`, `context: 3` and optional `passes: true` for aligned rows and RTL/CSE; no broad status per edit |
| First/ambiguous hunk | `asm-diff --detail full` once per changed candidate; no repeated full diffs |
| Accept/review | `bof3_harness({"action":"lift byte-match"})`, live not cached |
| Relevant declared companion | `bof3_harness({"action":"lift companion-check"})`; no global catalog scan |

## Selection and evidence rules

Honor selected function/group. Otherwise rank disjoint screened lanes via `bof3_harness({"action":"lift batch"})` or one target via `bof3_harness({"action":"analysis query"})`. Await parent choice. Query `calls`/`duplicates` only for ABI/duplicate gaps. Use generated asm/index and `$psx-rizin` for concrete questions. Report map/Splat-induced Rizin/index staleness to parent.

Derive signatures from callers/callees, never m2c stubs. Edit owned C and evidence-required header/map/Splat only.
