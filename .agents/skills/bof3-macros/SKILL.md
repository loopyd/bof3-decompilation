---
name: bof3-macros
description: Find/apply BOF3 macro extractions, review abstractions, resolve cleanup leads with direct edits and full native consumer checks.
---

# BOF3 macros

1. Bind caller's target, functions, paths and mission bounds. Inspect current
 `bin/harness macros list TARGET` facts and existing definitions. Read
 [selection](references/selection.md) before choosing extraction.
2. Explain useful operation, meaningful parameters and clearer call sites.
 Inspect every selected member. Retain rejection, deferral and failed-attempt
 reasons in owning task. A justified no-op is valid result.
3. Before edits, read [application](references/application.md) and shared
 [editing and recovery](../bof3-re/references/editing-recovery.md) rules.
 Edit authorized source, headers and manifests directly. The harness only
 lists facts and checks mechanical results.
4. Review parameter mapping, every use site and all semantic hazards. Run
 `bin/harness macros check TARGET SELECTOR...` for mechanical facts:
 definition diagnostics, parameter shape, consumer identity and which other
 targets consume definition this one owns. It deliberately compiles nothing,
 so byte evidence comes from one `bin/harness lift gate` per affected target
 covering every affected selector. Obtain independent review. Missing coverage
 blocks acceptance.
5. Report selected scope, edits or no-op rationale, actual checks, review and
 remaining obligations. Preserve frozen campaign membership and attempt limits.
 A bounded extraction does not close campaign.

Use [existing abstractions](references/existing-abstractions.md) when useful
macro already exists. Route source grouping to its owning skill and lifting to
[BOF3 RE](../bof3-re/SKILL.md). Before native execution, read
[native execution](../bof3-re/references/native-execution.md).
