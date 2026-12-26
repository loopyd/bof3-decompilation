---
name: bof3-naming
description: Investigate, refine evidence-backed symbols, update source filenames, name arguments and function locals, resolve naming debt, identity audits, already-exact rename lanes, source relocation and retained-lift code cosmetics.
metadata:
  compatibility: "Linux; Python 3.12+; BOF3 repository harness; C89; Sony PlayStation 1; PsyQ 3.7"
  author: Saber7ooth
  version: "1.0.1"
  invocation: "$bof3-naming"
  platform: "Sony PlayStation / PS1 / PSX"
---

# BOF3 naming

Investigate and apply evidence-backed BOF3 symbol, file, argument, and local names. Use for naming debt, identity audits, exact rename lanes, source relocation, and retained-lift cosmetics.

## Task delegation

| Task | Read first |
| --- | --- |
| Select audit, investigation, rename lane, relocation, or cosmetics | [Playbook](references/lane-playbook.md) |
| Evidence, identity proof, preservation, scope, refusal, acceptance | [Rules](references/rules.md) |
| Source relocation and path-only batches | [Lane playbook](references/lane-playbook.md#source-relocation) |
| Harness naming facts and checks | `$bof3-harness naming` |
| Target contract and edit boundaries | `$bof3-re` |
| Failed edits and rollback | `$bof3-re` |

Use fresh indexed queries. On stale analysis the harness refreshes and retries once.
If readiness alone reports staleness, run `analysis index` automatically before
continuing. Never refresh pinned inputs during a transaction. Edit relevant
`include/` declarations when needed; coordinate shared edits and recheck all consumers.

For a lane, run [naming-lane.py](scripts/naming-lane.py) once with every selector to batch the debt roster and selected check summary (`--no-check` when reusing a supplied packet PRE). Use one `naming check TARGET SELECTOR...` call for combined verification and reserve `naming batch` for authorized batch plans. For map owners, aliases and consumers, use `naming list` with same-target `selectors` and `decode_json: true`. Follow each `next_offset`; lexical references remain leads. Do not parse receipts in Python loops.

Inspect current naming facts and existing evidence before editing. Apply only authorized evidence-backed names; preserve ABI, storage, and address identity, and recheck affected source, headers, maps, Splat, and manifests.
