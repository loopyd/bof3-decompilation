---
name: psx-rizin
description: Evidence-driven PS1 reverse-engineering with Rizin, runtime traces, symbols, overlays, and matching decompilation. Use for a concrete analyzer question, including autonomous BOF3 missions.
metadata:
  compatibility: Linux; Python 3.12+; Rizin for static analysis
  author: Saber7ooth
  version: "1.0.1"
  invocation: "$psx-rizin"
  platform: "Sony PlayStation / PS1 / PSX"
---

# PSX Rizin

Use Rizin for static analysis. Reproduce findings from authorized machine code and runtime evidence. Corroborate analyzer, decompiler and signature output before accepting it.

## Rules

1. Never redistribute proprietary game/BIOS/SDK payloads.
2. Record input hashes, revisions, tool versions, extraction provenance.
3. Qualify every address with file offset, runtime address, overlay/module.
4. Validate PS-X EXE load addresses and cached/uncached RAM aliases.
5. Inspect MIPS branch/call/load delay slots before inferring behavior.
6. Analyze mixed code/data in bounded stages; never unrestricted global analysis.
7. Validate functions, args, types, and names across callers, instructions, and runtime evidence where practical.
8. Keep independently loaded overlays in separate namespaces.
9. Record symbol/signature provenance and confidence; preserve source names.

## Snapshot readiness

Before analysis or indexing, check one target or all:

```sh
python3 .agents/skills/psx-rizin/scripts/snapshot-status.py [TARGET]
```

Read-only JSON: manifest identity, binary hash, snapshot freshness, index readiness. No analysis or writes. If stale, run `bof3_harness({"action":"analysis rz-project"})`, then `bof3_harness({"action":"analysis index"})`.

## Route the task

- Inventory/parse: `$psx-rizin inventory <disc-or-directory>`, `$psx-rizin inspect-exe <PS-X-EXE>`
- Static analysis: `$psx-rizin analyze <binary> [base-address]`, `$psx-rizin analyze-overlays <directory>`
- Function and callers: `$psx-rizin function <binary> <runtime-address> [base-address]`
- Symbols: `$psx-rizin symbols <symbol-source>`
- Runtime: `$psx-rizin trace <replay-or-scenario>`, `$psx-rizin replay-coverage <replay-directory>`
- Matching: `$psx-rizin build-diff [function-or-target]`
- Audit: `$psx-rizin audit <case-directory>`

Accept free-form requests. State assumptions and proceed past minor syntax ambiguities.

## Read progressively

| Topic | File |
|---|---|
| Procedure | [workflow.md](references/workflow.md) |
| ABI, delay slots | [psx-abi-and-addressing.md](references/psx-abi-and-addressing.md) |
| Staged analysis | [rizin-playbook.md](references/rizin-playbook.md) |
| Symbols/types | [symbols-signatures-and-types.md](references/symbols-signatures-and-types.md) |
| Overlays/assets | [overlays-and-assets.md](references/overlays-and-assets.md) |
| Runtime/replays | [runtime-and-replays.md](references/runtime-and-replays.md) |
| Matching | [decomp-build-diff.md](references/decomp-build-diff.md) |
| Commands | [command-reference.md](references/command-reference.md) |
| External research only | [manuals-and-sources.md](references/manuals-and-sources.md) |

Broad case → workflow.md. Focused task → relevant reference only, then bundled script help.

## Deliver

Report only relevant evidence: input identity, proven address model, target/overlay-qualified findings, confidence, static/runtime evidence, contradictions, unknowns and next experiment. Include matching status on request. Mark unsupported conclusions `[INFERRED]` and show the evidence chain.

Broad cases: verify inventory, mapping, overlay identity, function boundaries, indirect control flow, symbol provenance, runtime coverage and instruction reconciliation. Exclude proprietary inputs from distributable artifacts.

## Utilities

- `bof3_harness({"action":"analysis rz-project"})` → target-qualified analyze/status/open; writes `out/reverse/snapshots/<encoded-target>.json`.
- `bof3_harness({"action":"analysis query"})` → cross-target index (`out/index/`).
- Lift tools (`asm-diff`, `byte-match`, `permute`, `bof3_harness({"action":"lift status"})`, `source symbols`, `source splat`) → bof3-re Fast evidence table.

Use `scripts/snapshot-status.py` for readiness and `bin/` entrypoints for analysis, symbol import and replay coverage. Legacy `bin/psx-rizin`, `bin/lift`, `bin/build-diff` and generic `scripts/*.py` helpers aren't wired here.

Return tool calls, wall time and method with mission results. Parent supplies prior evidence and archives measurements. Save reusable findings in skill references. User docs and observation ledgers aren't runtime inputs.
