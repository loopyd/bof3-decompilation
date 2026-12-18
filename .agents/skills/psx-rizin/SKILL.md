---
name: psx-rizin
description: Evidence-driven PlayStation 1 reverse-engineering with Rizin, runtime traces, symbols, overlays, and matching decompilation. Use for a concrete analyzer question, including autonomous BOF3 missions.
license: MIT
metadata:
  compatibility: Linux, macOS, or WSL; Python 3.10+; Rizin for static analysis; optional emulator and matching tools.
  author: OpenAI
  version: "1.0.0"
  invocation: "$psx-rizin"
  platform: "Sony PlayStation / PS1 / PSX"
---

# PSX Rizin

Use Rizin for static analysis. Findings must be reproducible from authorized machine code and runtime evidence. Treat analyzer, decompiler, and signature output as hypotheses until corroborated.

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
10. Workspace: snapshots `out/reverse/snapshots/<encoded-target>.json` ([$bof3-harness `analysis rz-project`](../bof3-harness/references/analysis.md#rz-project)), index `out/index/` ([$bof3-harness `analysis query`](../bof3-harness/references/analysis.md#query)), matching `out/matching/`, `out/permuter/`, `out/asm-diff/`. Prefer wired `bin/` entrypoints covering the task.

## Snapshot readiness

Read-only summary before analysis/index work (one target or all):

```sh
python3 .agents/skills/psx-rizin/scripts/snapshot-status.py [TARGET]
```

Emits manifest identity, binary hash, snapshot freshness, index readiness as one JSON; never runs analysis or changes files. If stale: [$bof3-harness `analysis rz-project`](../bof3-harness/references/analysis.md#rz-project), then [$bof3-harness `analysis index`](../bof3-harness/references/analysis.md#index).

## Route the task

| Call | Action |
|---|---|
| `$psx-rizin inventory <disc-or-directory>` | inventory |
| `$psx-rizin inspect-exe <PS-X-EXE>` | parse |
| `$psx-rizin analyze <binary> [base-address]` | analyze |
| `$psx-rizin analyze-overlays <directory>` | overlays |
| `$psx-rizin function <binary> <runtime-address> [base-address]` | function, callers |
| `$psx-rizin symbols <symbol-source>` | symbols |
| `$psx-rizin trace <replay-or-scenario>` | trace |
| `$psx-rizin replay-coverage <replay-directory>` | coverage |
| `$psx-rizin build-diff [function-or-target]` | diff |
| `$psx-rizin audit <case-directory>` | audit |

Free-form requests valid; state assumptions; don't block on minor syntax ambiguity.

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

Broad case: read workflow.md. Focused task: matching reference only, then bundled script help.

## Deliver

Report needed evidence only: input identity and proven address model; target/overlay-qualified findings with confidence; static/runtime evidence; matching status when requested; contradictions, unknowns, next experiment. Mark unsupported conclusions `[INFERRED]` with evidence chain.

Broad-case completion verifies inventory, address mapping, overlay identity, function boundaries, indirect control flow, symbol provenance, runtime coverage, instruction reconciliation, exclusion of proprietary inputs from distributable artifacts.

## Utilities

Repo-wired: [$bof3-harness `analysis rz-project`](../bof3-harness/references/analysis.md#rz-project): target-qualified analyze/status/open (writes `out/reverse/snapshots/<encoded-target>.json`); [$bof3-harness `analysis query`](../bof3-harness/references/analysis.md#query): cross-target index (`out/index/`). Lift-side (`asm-diff`/`byte-match`/`permute`/[$bof3-harness `lift status`](../bof3-harness/references/lift.md#status)/`source symbols`/`source splat`) follow the bof3-re Fast evidence table.

> Note: legacy `bin/psx-rizin`, `bin/lift`, `bin/build-diff`, generic `scripts/*.py` helpers not wired here. `scripts/snapshot-status.py` is the supported read-only readiness check above; use `bin/` entrypoints for analysis, symbol import, replay coverage.

Return tool calls, wall time, method with mission result; parent archives measurements, supplies prior evidence. Converge reusable findings into skill references. User docs and observation ledgers are not runtime inputs.
