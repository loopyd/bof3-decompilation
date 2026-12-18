---
name: bof3-combiner
description: Combine or clean up BOF3 source files with meaningful grouping, direct claim and layout edits, complete native member checks, and owned recovery.
---

# BOF3 combiner

1. Bind the caller's target, selected functions, paths, and mission limits. Read the
   [target contract](../bof3-re/references/target-contract.md) and shared
   [editing and recovery](../bof3-re/references/editing-recovery.md) rules.
2. Inspect `bin/harness combiner list TARGET --json`, source bodies, and current
   effective compiler settings. Treat calls, shared types and macros, and storage
   relationships as leads. Group a coherent operation or subsystem when it improves
   navigation and removes repeated declarations or unnecessary files. Explain a no-op
   when the proposed grouping adds no useful clarity. For qualifier or scratchpad
   argument-table cleanup, read [cleanup discovery](references/cleanup.md) and route
   representation edits to `$bof3-types`.
3. Establish the complete selected membership from target claims, attached metadata,
   maps, and every reviewed Splat boundary. Include every function in each writable
   source. Preserve independent target ownership, full original ranges, external
   bindings, initialized-data placement, and required BSS evidence. Missing identity,
   unsupported placement, or unresolved consumers block acceptance.
4. Capture owned PRE, including deleted sources, absent destinations, metadata,
   manifest, layout, and any authorized compiler configuration change. Preserve the
   adopted dirty work and index. Record live native PRE and each source's effective
   compiler and ordered flags. A common profile must survive movement; attached
   per-function settings may express it. Record conflicting profiles as a separately
   evidenced decision; never silently drop path-specific settings.
5. Edit authorized files directly. Keep every complete metadata block attached to its
   definition or standalone macro invocation under the
   [metadata rules](../bof3-re/references/metadata.md). Preserve spellings and order
   unless independently justified. Migrate source, header, and support claims together
   with Splat C markers, and remove obsolete files and callers. Keep all distinct source
   bodies and private declarations. Check declaration visibility, static-name
   collisions, include order, initialization, aliasing, and volatile behavior across
   the resulting translation unit.
6. Run `bin/harness combiner check TARGET SELECTOR...` and the required live asm-diff
   and byte-match gates. Name the members: a selector-scoped check compiles the
   complete grouped source once and compares every member and reviewed initialized-data
   section. A target-wide check reports mechanical facts only because the alternative
   compares every record in the target. Check every affected caller and owning target.
   Compilation, one matching member, or a percentage does not establish preservation.
   Follow [native execution](../bof3-re/references/native-execution.md) for resource bounds.
7. Obtain independent review of grouping value, complete member and consumer scope,
   behavior, ABI, ranges, profiles, and bindings. Record progress only through the
   [metadata owner](../bof3-re/references/metadata.md) after the live gate, then
   recheck the edited records. Separate scoped success from campaign completion.

After a failed comparison or review, follow
[failure and continuation](../bof3-re/references/editing-recovery.md#failure-and-continuation).
Confirm writer termination, keep the batch applied, and fix the cause before rechecking
affected gates. Restore only when explicitly authorized. Preserve unrelated work and raw
index state. Stop mutation on uncertain cleanup; retain PRE, POST, failed evidence, and
actual process handles. No transaction, ranking, or recovery script is required. Frozen
campaign membership, partial-result constraints, attempt limits, and unfinished duties
remain binding.

For path-only batches, follow
[source relocation](../bof3-naming/references/lane-playbook.md#source-relocation) for shallow
source and include placement, build regeneration, and empty-directory pruning.
