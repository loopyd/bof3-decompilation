# Function metadata

Read [target contract](target-contract.md) before target work and [editing and recovery guidance](editing-recovery.md) before edits.

`bof3_harness({"action":"source metadata"})` lists authored claims by target/address separately from absent, stale or fresh cached measurements. Listings never build or certify matches. Truncation precludes full audit.

Resolve `TARGET@0xADDRESS` by current manifest claims, `@source`, map and reviewed Splat boundary, never filename. Keep one `@source` and one nonempty `@behavior` per function. Preserve grouped neighbors' records and bodies.

Macro-generated functions: attach complete block directly above each standalone invocation, even alongside ordinary definitions. Resolve symbol by target/address, never argument position. Require exactly one reviewed function per invocation from configured preprocessor. Reject empty, multiple or ambiguous outputs and extra assembler functions. Preserve effective settings when grouping or moving.

Private templates may use a continued top-level `#define`. Ordinary functions
may use unconditional `#define` and `#undef` at their outer body level. Keep
continuations inside `#define`. Configured expansion and complete assembler
checks must bind each ordinary or generated member to exactly one function.
Reject conditionals, other implementation directives and directives in signatures,
nested blocks or gaps between metadata and its implementation. Preserve raw
function bodies when repairing metadata admission. Balanced GNU prefix attributes
retain source offsets; compiler-profile and native checks still apply.

Naming lists use configured output for arguments/locals when expansion required. Preserve ordinary provenance otherwise. Lexical facts prove neither meaning nor edit authority. Recheck every member after shared-definition changes.

Derive behavior from original bytes, callers, data and available evidence. Record unknowns. Matching bytes prove no name, type or explanation. Require independent semantic review before retention.

1. Run `bof3_harness({"action":"lift byte-match"})` under owning compiler/settings. Require complete finite original-range and current-size equality, placement, bindings and all grouped members. No cache or instruction percentage substitutes.
2. Edit selected record directly. Progress tags travel together: `@status exact`, `@match 100.00`, `@residual none`. Partial → measured percentage and specific residual. Unmeasured → `@match unavailable`, never historical score.
3. Run `bof3_harness({"action":"source metadata"})` check. Fresh comparisons cover all functions sharing source; omit selector for whole target. Exit 0 claims agree with complete measurements, 1 findings or unavailable evidence, 2 invalid request. No repair or semantic approval. Check residuals against actual diff.
4. Changed inputs require new live comparison. Failed gate/review → [failure and continuation](editing-recovery.md#failure-and-continuation). Confirm writer termination, keep batch applied and preserve PRE, POST, failed evidence, unrelated dirty work and index. Fix cause, recheck affected gates. Uncertain cleanup/recovery blocks.
