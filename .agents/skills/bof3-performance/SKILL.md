---
name: bof3-performance
description: Audit BOF3 session costs and sweep evidence, or measure and delegate skill and agent token compaction.
metadata:
  compatibility: "Linux; Python 3.12+; Pi JSONL"
  version: "1.0.0"
---

# BOF3 performance

## Task Registry

| Task | Owner |
| --- | --- |
| Count calls, tokens, turns and time | `pi ledger` via `bof3_harness` |
| Group scoped metrics by agent, lane, selector, model, error or campaign | `pi aggregate` via `bof3_harness` |
| Find matching tool events | `pi search` via `bof3_harness` |
| Compare checkpoints, rank calls, check sweep reports | [review.py](scripts/review.py) |
| Scope, interpretation and handoff | [Protocol](references/protocol.md) |
| Compiler replay and blind controls | [compiler-replay.py](scripts/compiler-replay.py) and [protocol](references/protocol.md#adaptive-and-positive-controls) |
| Token compaction | [markdown-counts.py](scripts/markdown-counts.py) → parent editor |

## Token compaction

1. Run `python3 .agents/skills/bof3-performance/scripts/markdown-counts.py --top 10` at repo root. Omit `--top` for all paths. Totals cover `AGENTS.md`, local loaders, references and Pi agents. Whitespace words and Unicode characters measure size, not tokens.
2. Return paths, counts and specific cuts to the parent. Prioritize repeated instructions on frequent routes. Skip session scans for text-only requests.
3. Parent assigns authorized paths to an editor using read-only global skills: `$skill-master` for routing, `$caveman` for compression, `$unslop` and `$technical-writing` for direct instructions. Lead with verbs. State conditions and stop rules. Link shared rules once. Preserve frontmatter, commands, schemas, evidence, safety gates and anchors.
4. Recount identical paths. Separate word and character deltas from additions and removals. Check links, skill tests and `git diff --check`.

## Checkpoint audit

1. Use `bof3_harness({"action":"context","args":{"role":"bof3-performance"}})` once unless prefilled.
2. Follow the protocol. Scan authorized sessions once. Verify coverage first.
3. Inspect flagged calls and owners. Compare prior fixes against recent results.
4. Return JSON with parent fixes and checks per issue.

## Obligations

Count retries, interruptions and fast calls. Distinguish elapsed time from cumulative work, nonmatches from failures and discovery from detours. Report gaps. Missing history bars `clear`.

## Restrictions

Read only. No replay, edits, broad searches, transcript exports, secrets or private reasoning.
