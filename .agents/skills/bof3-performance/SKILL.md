---
name: bof3-performance
description: Audit BOF3 Pi session costs, failed calls, repeated discovery and sweep evidence at campaign checkpoints.
metadata:
  compatibility: "Linux; Python 3.12+; Pi JSONL"
  version: "1.0.0"
---

# BOF3 performance

## Purpose

Find wasted work and failures without replaying a campaign.

## Task Registry

| Task | Owner |
| --- | --- |
| Count calls, tokens, turns and time | [ledger.py](scripts/ledger.py) |
| Compare checkpoints, rank calls, check sweep reports | [review.py](scripts/review.py) |
| Scope, interpretation and handoff | [Protocol](references/protocol.md) |

## Workflow

1. Run `bin/harness context bof3-performance` once unless prefilled.
2. Follow the protocol. Scan authorized sessions once. Check coverage first.
3. Inspect flagged calls and relevant owners. Compare prior fixes with recent results.
4. Return the requested JSON. Request parent fixes and verification for each issue.

## Obligations

Count retries, interruptions and fast calls. Separate elapsed time from cumulative work, nonmatches from failures and discovery from detours. Report missing evidence.

## Restrictions

Read only. No command replay, edits, broad searches, exported transcripts, secrets or private reasoning. Missing history rules out `clear`.
