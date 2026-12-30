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

## Task delegation

- Before evidence or edits: [Rules](references/rules.md) for identity, scope, preservation, refusal and acceptance. Read `$bof3-re` for target contract, edit boundaries and recovery.
- Audit, investigation, exact lane, rename, locals or cosmetics: [Playbook](references/lane-playbook.md). Path-only batches: [Source relocation](references/lane-playbook.md#source-relocation).
- Start assigned lanes with `naming packet` for the target and its function selectors. It includes role prefill. Use [naming-lane.py](scripts/naming-lane.py) for separately authorized expanded investigations. Reserve `naming batch` for authorized plans.

Inspect current facts and evidence before edits. Indexed queries refresh stale analysis and retry once. If readiness alone reports staleness, run `bof3_harness({"action":"analysis index"})` automatically and recheck. Refresh after config renames before next indexed read. Never refresh pinned transaction inputs. Failed recovery blocks reliance.

For map owners, aliases and consumers use `naming list` with same-target `selectors`. Follow every `next_offset`. Treat lexical references as leads. Never parse receipts in Python loops.

For `target_section` members, `sources` pins the authored file and `unit_sha256` pins the native input. Compare the gate with the unit digest. Never directly edit shared sources or generated units. For a proven raw data argument, review `naming rename` with `dry_run:true`. Require the selected target section, its authored source and its local map only. Apply the identical approved pair, then verify all affected members. Leave ambiguous names as explicit debt.

Apply only authorized, proven names. Coordinate shared `include/` declaration edits and recheck all consumers.
