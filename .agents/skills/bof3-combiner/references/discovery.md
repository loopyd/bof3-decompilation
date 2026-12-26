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

Use `macro: candidate` claims and profiles. No transcript search or repeat coverage. Missing or ambiguous state, missing members, truncation or failed intake blocks dependent work.

Inspect bodies and consumers. Run each authorized unit’s `validation_command` unchanged. Same-target siblings included. Shared path, separate targets. Save PRE and POST separately.

Failed PRE: stop edits. Report selectors and diagnostics. Failed POST: follow owned recovery. Requery only gaps or changed inputs. Never claim partial coverage as full.
