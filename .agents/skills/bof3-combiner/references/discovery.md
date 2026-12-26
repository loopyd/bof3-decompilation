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

An approved family handoff resolves with baked invocations; work from the
bundles, rederive nothing:

1. Coverage: macro-coverage.py with every member selector (above).
2. Membership and claims — one batched harness call; pipe a JSON array of
   `[{"combiner":{"command":"list","target":"T","limit":10,"json":true}}]`,
   one entry per member target, into `bin/harness` once; save the output.
3. Per grouped unit: `python3 .agents/skills/bof3-combiner/scripts/combiner-validate.py T --selectors SEL...`
   bundles combiner list, check and the lift gate for the full selector set.

Requery the harness only for a distinct gap the bundles do not answer.
