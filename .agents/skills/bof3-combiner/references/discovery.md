# Scope

Inspect complete selected bodies and their producers/consumers before proposing
cleanup. Keep grouping and native-preservation duties.

## Candidate intake

A lift lane or macro handoff emits a candidate when the same body shape recurs
across exact members without a macro owner. The record carries its members, the
measured shape and the affected targets; the parent owns the decision.

Coverage lookup — one call:

    python3 .agents/skills/bof3-macros/scripts/macro-coverage.py SELECTOR[@ADDR] [more...]

Reads ledger out/macro-candidates.json; `--state <campaign state file>` adds
recorded candidates from that campaign's finished rows. Reports whether a
definition or recorded candidate already covers the shape; only first discovery
reaches parent adjudication. Candidate emission grants no write authority.
A rejected candidate stays a recorded lead, not deleted.

## Family handoff fast path

The parent supplies the checkpoint path and originating macro lane. After startup, save one intake:

    python3 .agents/skills/bof3-combiner/scripts/combiner-validate.py --state CAMPAIGN_STATE --lane LANE

Use the finished `macro: candidate` decision, target groups, claims, profiles and siblings. Never rebuild membership from transcripts or repeat coverage. Missing or ambiguous state, unauthored members, truncation or failed intake blocks the dependent group. Report exact selectors and diagnostics; never drop members or claim a partial family passed.

For authorized complete units, inspect bodies and consumers, then save PRE and POST separately:

    python3 .agents/skills/bof3-combiner/scripts/combiner-validate.py TARGET --selectors SEL...

Include every sibling. Failed PRE stops edits. Return linker or binding failures to the parent, not a new search. On POST failure follow owned recovery. Requery only a named gap or changed inputs.
