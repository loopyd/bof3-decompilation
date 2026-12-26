---
name: bof3-macros
description: Find, edit, and apply useful macro extractions; review existing abstractions; raise combiner leads; and inspect native macro consumers.
metadata:
  compatibility: "Linux; Python 3.12+; BOF3 repository harness; C89; Sony PlayStation 1; PsyQ 3.7"
  author: Saber7ooth
  version: "1.0.1"
  invocation: "$bof3-macros"
  platform: "Sony PlayStation / PS1 / PSX"
---

# BOF3 macros

Run one explicit route below. A lift handoff reuses an existing definition. Anauthorized family lane extracts a new template after naming and lifting.

## Task delegation

| Task | Read first |
| --- | --- |
| Choose extraction, explain value | [Selection](references/selection.md) |
| Apply edits, recover failed writes | [Application](references/application.md), `$bof3-re` |
| Review existing macro | [Existing abstractions](references/existing-abstractions.md) |
| Native build, compiler execution | `$bof3-re` |
| Lifting or match repair | `$bof3-re` |

## Workflow

1. RUN: `scripts/macro-preflight.py TARGET --selector SELECTOR --state CAMPAIGN_STATE` and bind target, members, paths, mission bounds. Reusing startup and supplied evidence replaces manual list/check sequence.
2. RUN: `macro-coverage.py`; Before raising a NEW macro candidate with no existing siblings; new candidate goes to adjudication. Read [selection](references/selection.md) for inclusive 90% search, ordinal calibration, stale-index limits.
3. IF STALE ANALYSIS: Invoke `$bof3-harness macros list`/`$bof3-harness macros check`. You may retry once with step #2. Never hand-edit caches. Report failed recovery as unavailable.
4. READ + FILTER: Inspect every selected member + require the instruction floor/top-N, at least three uses, size-first ranking, and human value. STOP if inelligable.
5. READ: [application](references/application.md) and `$bof3-re` before edits. Edit authorized source, relevant `include/` headers and manifests. Coordinate shared writes and check every consumer.
6. REVIEW: parameter mapping, every use site, evaluation count, side effects, precedence, conversions, aliasing, volatility, and all consumers.
7. RUN: `$bof3-harness macros` for fresh mechanical facts, then one `$bof3-harness lift gate` per affected target covering every affected selector. Obtain independent review; missing coverage blocks acceptance.
8. RETURN: compact scope, parameter mapping, edits or no-op reason, consumer gates, review and outstanding obligations. Preserve frozen membership, attempt limits and failure evidence. Send verified lessons and corrections to the parent for one Hindsight and skill update. One extraction never closes a campaign.

## Restrictions

- Only requery per `$bof3-harness macros` for a distinct gap.
- Discovery is read-only.
- Failed recovery is not a no-match. Never apply an unverified match.
