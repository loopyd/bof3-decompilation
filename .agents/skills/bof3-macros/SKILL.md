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

`bof3-macro` runs one explicit route. A lift handoff reuses an existing definition only. A parent-authorized family lane extracts a new template after naming and lifting. Discovery is read-only. Combining belongs to `bof3-combiner`.

## Task delegation

| Task | Read first |
| --- | --- |
| Choose extraction, explain value | [Selection](references/selection.md) |
| Apply edits, recover failed writes | [Application](references/application.md), `$bof3-re` |
| Review existing macro | [Existing abstractions](references/existing-abstractions.md) |
| Native build, compiler execution | `$bof3-re` |
| Lifting or match repair | `$bof3-re` |

## Workflow

1. Bind target, members, paths, mission bounds. Reuse startup and supplied evidence. Collapse discovery into one bundle: `python3 .agents/skills/bof3-macros/scripts/macro-preflight.py TARGET --selector SELECTOR --state CAMPAIGN_STATE` replaces the manual `bin/harness` list/check sequence; requery per `$bof3-harness macros` only for a distinct gap. Before raising a candidate run `macro-coverage.py`; only a first discovery of a new macro opportunity goes to parent adjudication. Read [selection](references/selection.md) for the inclusive 90% search, ordinal calibration, stale-index limits. `macros list`/`check` refresh stale analysis under the writer lease, retry once. Never hand-edit caches. Report failed recovery as unavailable.
2. Explain the useful operation, meaningful parameters, and clearer call sites. Inspect every selected member. Require the instruction floor/top-N, at least three uses, size-first ranking, and human value.
3. Read [application](references/application.md) and `$bof3-re` before edits. Edit authorized source, relevant `include/` headers and manifests. Coordinate shared writes and check every consumer.
4. Review parameter mapping, every use site, evaluation count, side effects, precedence, conversions, aliasing, volatility, and all consumers. Run `$bof3-harness macros` for fresh mechanical facts, then one `$bof3-harness lift gate` per affected target covering every affected selector. Failed recovery is not a no-match. Never apply an unverified match. Obtain independent review; missing coverage blocks acceptance.
5. Return compact scope, parameter mapping, edits or no-op reason, consumer gates, review and outstanding obligations. Preserve frozen membership, attempt limits and failure evidence. Send verified lessons and corrections to the parent for one Hindsight and skill update. One extraction never closes a campaign.
