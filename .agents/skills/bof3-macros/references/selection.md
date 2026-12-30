# Macro selection

## Fast path

Save one discovery bundle per macro stage: `macro-preflight.py TARGET --selector SELECTOR --state CAMPAIGN_STATE --limit 40`

Preflight checks definitions and selector. Rank selected member for byte repeats unless membership recorded. Stop on errors. Reuse `selector_coverage`. If missing, run:

`macro-coverage.py --state CAMPAIGN_STATE SELECTOR[@ADDR]`

Batch `SELECTOR[@ADDR] [more...]` in one lookup. Check definitions and `out/macro-candidates.json`. `--state <campaign state file>` adds finished campaign rows.

- `fast-path-covered`: existing definition or candidate covers shape. Record coverage; skip adjudication.
- `first-discovery` escalates to the parent. Search manually only for gaps.

## Search and calibration

Reuse parent's fresh ranking or run once for assigned target:

`bof3_harness({"action":"macros","args":{"command":"list","target":"TARGET","kind":"byte-repeats","limit":40}})`

Check `ActionOutput` before decoding `stdout`. `byte-repeats` includes whole functions and repeated blocks. Bind top N before review. Rank by descending instruction count, descending disjoint members, then ID. A limit affects presentation only. Reconcile `total`, `truncated`, overlaps and remaining batches. Batch `definitions` and `uses` for the chosen family. Use `repetitions` for lexical leads.

Whole functions require matching reviewed/analyzer bounds and hashes, at least three instructions, no trivial or embedded-data classification, identical normalized words, CFG metrics, call positions/kinds and access positions/kinds/opcodes. Preserve registers, opcode, funct and branch displacements. A varying immediate or address costs one point per distinct instruction across the family. Score = `100 × (4N − varying positions) / (4N)` for N instructions. Admit **≥90%** before rounding. Equivalent local jumps preserve their relative destination and cost nothing. Inspect `local_jump_relocations`, `immediate_deltas` and each member's call and data destinations. Even 100% similarity does not prove byte identity. Blocks have a separate instruction floor.

Use `ordinal_stems` to compare numbered source siblings with unnumbered peers. Digits may encode constants. Check `initUiBundleSlot2`/`initUiBundleSlot4`, non-ordinal transforms and EMI dispatchers against unrelated lookalikes. Measure misses and false positives around 90%. Names neither change the cutoff nor prove equivalence or license ordinals.

For reuse, follow [handoff rules](existing-abstractions.md#lane-handoff).

## Eligibility

Inspect complete C89 bodies, original instructions and existing definitions. Prefer coherent operations, clear parameters, readable calls and maximum useful source reduction after definition cost. Preserve useful abstractions and generated bindings. Require at least three useful disjoint uses. Two members qualify only with a checked third use of the same definition in another target. Cross-target reports never authorize shared edits. Preserve frozen membership, instruction floors, ordering, budgets, failures and unfinished duties. Listings and rejections earn no extraction credit.

Treat indexed calls and lexical references as leads. Use `bof3_harness` for permitted binding checks. Resolve open edges, include order, conditional definitions, `#undef`, token pasting, computed names and unindexed inputs through the actual preprocessor and source before editing. Keep shared bodies address-free and preserve local maps, addresses, wrappers, declarations and ownership.

Check evaluation counts, side effects, integer promotions and conversions, precedence, lvalues, scope, lifetime, aliasing, pointer-cell and pointee qualifiers, volatility, register/frame effects and control flow including delay slots. Resolve each hazard with evidence or explain why it cannot apply. Compare original hashes before claiming byte identity. Neither normalization nor byte equality proves C equivalence, safe argument use, source mapping, liveness or readability.
