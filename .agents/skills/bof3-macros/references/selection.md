# Macro selection

Use [$bof3-harness `macros`](../../bof3-harness/references/macros.md#macros) to inspect definitions, lexical
uses, repeated C tokens/statements or normalized original-byte intervals. Help
lists current kinds. Byte-repeat listings order candidates by descending
instruction count, descending disjoint member count, then candidate ID before
applying a limit. A limit changes presentation only. A stale index requires an
explicit parent refresh at a safe serial checkpoint; listing never refreshes it,
and a lane never runs `analysis index`, `analysis rz-project analyze`, or edits
caches. After lift-lane edits make the target snapshot/index stale, `macros
list`/`check` fail closed: use read-only
`bin/harness analysis query --allow-stale --json --limit 40 macros --target
TARGET` and `macro-uses` plus header/source inspection (and bounded `duplicates`
queries when needed). If no existing target-visible definition can emit the
supplied bodies, return `macro:"no-match"` with the stale-check limitation in the
evidence and report any repeated candidate. Ask the supervisor only when
stale-index evidence finds a plausible existing match whose mechanical `macros
check` cannot run or the evidence is ambiguous; never apply an unverified match.

Prefer coherent operations with meaningful parameters, clear calls, reduced
repetition and maintainable definitions. Inspect C89, original instructions and
existing macros before selecting. Incidental similarity is insufficient. Preserve
useful abstractions and generated bindings. Macro similarity uses Familiars
indexed call facts. Check candidate bindings with [$bof3-harness `analysis query`](../../bof3-harness/references/analysis.md#query) when the scope permits it. An unresolved edge or lexical
use is a lead, not proof of expansion or authority to edit.

Bind N before a bounded review. Reconcile the full pool total, the limit and
overlapping intervals. Count disjoint uses rather than overlapping windows.
Review the largest leads first, then select the useful operation
with the largest net source reduction, counting its definition and invocations.
Record remaining batches; listing or rejection earns no extraction credit.

For template extraction, require at least three useful disjoint uses. Two
identical or near-identical members stay a lead, not an extraction: the third
use has to pay for the definition, its parameters and the extra indirection.
Two members only qualify when one definition also serves an existing use in
another target, and that shared consumer is checked too. Frozen
campaigns retain their selected members, instruction floor, ordering, budgets,
prior failures and unfinished duties. Current lexical repetition can appear with
fewer occurrences; that is a lead, not extraction acceptance. Native instruction
repeats retain opcode/register fields and branch displacements, parameterizing
only explicit immediate/address fields. Compare member byte hashes before
claiming identical original bytes. A normalized match does not prove C
equivalence, source mapping, liveness or safe transfer/delay-slot context.

Review each proposed argument and every current use for evaluation count, side
effects, integer promotions and conversions, precedence, lvalue behavior,
volatility, aliasing and control flow. Resolve each hazard with evidence or an
explicit reason it does not apply. Byte equality alone cannot establish future
argument safety or readability. Keep fixed-address bindings, pointer-cell and
pointee qualifiers and actual register/frame effects intact.

Lexical use names do not prove expansion binding. Inspect include order,
conditional definitions, `#undef`, token pasting, computed names and unindexed
inputs with the actual preprocessor and source context. Resolve unknown bindings
before editing. Preserve shared ownership and target-local addresses, maps,
wrappers and declarations. Shared bodies must be address-free.
