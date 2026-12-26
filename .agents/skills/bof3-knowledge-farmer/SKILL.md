---
name: bof3-knowledge-farmer
description: Harvest reusable BOF3 matching rules from completed lanes or parent recoveries. Check saved gates, attempt history, source diffs and Pi session ledgers without replaying work.
metadata:
  compatibility: "Linux; Python 3.12+; BOF3 checkout"
  version: "1.0.0"
---

# BOF3 knowledge farmer

## Purpose

Explain which change closed a measured mismatch and when another author should try it.

## Task Registry

| Task | Owner |
| --- | --- |
| Summarize a group, find related rules or inspect named Pi runs | [harvest.py](scripts/harvest.py) |
| Check attempts, sweep receipts, source hashes and diffs | [evidence.py](scripts/evidence.py), called by `harvest.py` |
| Decide what to publish and report | [Protocol](references/protocol.md) |

## Workflow

1. Run `bin/harness context bof3-knowledge-farmer` once unless prefilled. Read the protocol once.
2. Run the workflow's batch command or `python3 -B .agents/skills/bof3-knowledge-farmer/scripts/harvest.py out/GROUP.json`. Check blocked rows and gaps first.
3. Compare the retained change with the closest measured alternative. Use the returned reference lines to check for duplicates. Request only missing context.
4. Apply the protocol's edit limit, run the skill checks and return the result.

## Obligations

Account for every assigned lane. Keep evidence in the handoff and generic rules in the references. Use `$skill-master`, `$technical-writing`, `$unslop` and `$caveman` for concise edits.

## Restrictions

Use saved evidence only. Never change source, inputs, gates, caches, workflows or Git. Do not run a lift, replay session commands, publish partial results or resolve macro leads.
