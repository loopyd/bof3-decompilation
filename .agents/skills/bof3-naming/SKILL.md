---
name: bof3-naming
description: Investigate and refine evidence-backed BOF3 symbols, source filenames, arguments and locals. Use for naming debt, identity audits, already-exact rename lanes, source relocation and retained-lift cosmetics; representation and extraction belong to types and macros.
metadata:
  compatibility: "Codex and Pi; BOF3 repository harness; Python 3.10+"
  author: BOF3
  version: "1.0.0"
  invocation: "$bof3-naming"
  platform: BOF3
---

# BOF3 naming

Investigate and apply evidence-backed BOF3 symbol, file, argument, and local names. Use for naming debt, identity audits, exact rename lanes, source relocation, and retained-lift cosmetics; route representation to `$bof3-types` and extraction to `$bof3-macros`.

## Task delegation

| Task | Read first |
| --- | --- |
| Select audit, investigation, rename lane, relocation, or cosmetics | [Playbook](references/lane-playbook.md) |
| Evidence, identity proof, preservation, scope, refusal, acceptance | [Rules](references/rules.md) |
| Source relocation and path-only batches | [Lane playbook](references/lane-playbook.md#source-relocation) |
| Harness naming facts and checks | [$bof3-harness `naming`](../bof3-harness/references/naming.md#naming) |
| Target contract and edit boundaries | [Target contract](../bof3-re/references/target-contract.md) |
| Failed edits and rollback | [Editing recovery](../bof3-re/references/editing-recovery.md) |

Use fresh indexed queries. On stale analysis the harness refreshes and retries once.
If readiness alone reports staleness, run `analysis index` automatically before
continuing. Never refresh pinned inputs during a transaction. Edit relevant
`include/` declarations when needed; coordinate shared edits and recheck all consumers.

For a lane, run [naming-lane.py](scripts/naming-lane.py) once with every selector to batch the debt roster and selected check summary (`--no-check` when reusing a supplied packet PRE). Use one `naming check TARGET SELECTOR...` call for combined verification and reserve `naming batch` for authorized batch plans. For map owners, aliases and consumers, use `naming list` with same-target `selectors` and `decode_json: true`. Follow each `next_offset`; lexical references remain leads. Do not parse receipts in Python loops.

Inspect current naming facts and existing evidence before editing. Apply only authorized evidence-backed names; preserve ABI, storage, and address identity, and recheck affected source, headers, maps, Splat, and manifests.
