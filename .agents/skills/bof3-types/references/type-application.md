# Type refinement

## Inspect and prove

`bof3_harness({"action":"types"})` lists declarations, fields, constraints, conflicts, lexical uses and original-access storage leads. Listings require a fresh index and never refresh it. Display limits do not narrow checks. Refresh disposable evidence explicitly only at authorized checkpoints after authoritative edits pass.

Inspect and reuse target/shared headers and PsyQ definitions before adding aliases, aggregates, fields or prototypes. Distinguish same-spelling private types by target. Resolve tags, typedefs, pointer/array aliases and forward declarations by identity. Pointer aliases do not inherit pointee layout. Require original accesses and independent caller/consumer evidence to settle unknown layouts.

Prove width, signedness, pointer depth, alignment, offsets, qualifiers and ABI. Separate storage section, representation and role. Unaligned words may need `u8[N]`. Calculate padding from next free byte and verify layout. Reuse SDK `MATRIX` when supported. Adjacent stack blobs may be separate locals. Use hex for addresses/masks/encoded values and decimal for human quantities.

## Declarations and casts

Express proven types in local, global and field declarations instead of cast chains. Use explicit C89 types. Never infer from implicit-int declarations or undeclared calls. Before removing casts prove operand and result types, promotions, arithmetic width, signedness, pointer depth, qualifiers, aliasing and ABI. Retain required narrowing, integer-address-to-pointer and other conversions. Shorter expressions cannot settle unknown types or prove redundancy.

Group locals at function start only if scope, shadowing, binding, lifetime, retained partial bodies and complete native results permit. Otherwise keep nested declarations. Preserve storage duration and initialization points. Split initializers only for legal equivalent C89 assignments. Verify initialization precedes every read.

## Aggregate identity and variants

Matching primitive fields suggest reuse. Require original accesses and producers/consumers to prove common layout and role. Compare extent, alignment, offsets, padding, signedness, pointer depth, qualifiers and ownership. Alias proven duplicates with typedefs. Keep distinct semantic types and independent storage separate.

Use unions only for proven alternative views of one storage object. Give variants separate typedefs and named C89 union members. Prove activation and valid accesses during each lifetime. Preserve size, alignment, offsets, initialization, aliasing and argument/return ABI. Equal footprints prove neither safe cross-member reads nor overlay ownership. Leave unproven variants unresolved. Apply private-target proofs below before sharing.

## Volatile qualifiers

Audit every reader and writer per object, including interrupts, CD-ROM and other callbacks, hardware registers and DMA/device activity. Prove asynchronous or hardware needs separately for pointer cell and pointee. RAM, scratchpad placement and synchronous-looking callers cannot rule out external mutation.

Remove `volatile` only with complete access, mutation and timing evidence proving it unnecessary. Keep required qualifiers. Preserve observable width, count, order, reloads and ownership. Register scheduling and identical bytes cannot prove storage contracts. Never recover matches with casts, barriers or register controls.

## Scratchpad tables and variadic ABI

A sole argument traversing differently shaped pointers may reference a fixed table. Scratchpad access does not prove varargs. Trace producers, all direct and indirect callers, original callee accesses and declarations.

Establish argument counts, register/stack locations, promoted types, traversal order and bounding count or sentinel. Distinguish table pointers from arguments saved or copied into scratchpad. Use `<stdarg.h>`, `va_start`, `va_arg` and `va_end` only if effective compiler variadic ABI fits every affected caller and complete callee. C89 requires a real last named parameter and correct promoted reads. Otherwise keep evidenced fixed interface. Reopen rejected ABI experiments only if new evidence changes failed premise.

## Edit and check

Before writes record proposed representation, supporting observations, owned files and
all consumers, including support sources, shared headers and every grouped member.
Follow each source's effective compiler, flags, include search and forced includes;
lexical absence alone does not exclude a preprocessor consumer.

Edit owning header/source. Keep
storage extent, initialization, address ownership and unrelated declarations fixed.
Update every affected field access and prototype consistently. Check `bof3_harness({"action":"types"})` for coverage, layout conflicts and unknowns. Verify source/map/layout consistency and existing build/native gates. Measurable layout conflicts fail; unsupported
or missing evidence remains unavailable. Native exactness proves bytes over the
complete reviewed original range, not the semantic correctness of a type.

For shared promotion, first establish independently reviewed private evidence in
at least two distinct targets with the same address-free representation and
semantic contract. Prove shared ownership and include dependency coverage, then
check every affected target explicitly. One compile or identical spelling cannot justify sharing. Preserve existing frozen campaign evidence
and its unfinished private/shared review duties.

## Mixed reconstruction and partials

A type change may include C reconstruction only when that work is authorized and
its expected POST result is independently reviewed before edits. Keep existing
exact consumers exact. Preserve every unselected partial's compiled image,
measurements, first mismatch and progress metadata. Selected partials must meet the
reviewed expected result, never decrease matching instructions or increase absolute
size difference, and receive semantic review of every changed instruction. A higher
percentage alone cannot qualify an edit. Record honest partial residuals.

Require independent final review of representation, ABI and all affected consumers.
On native or review failure, stop owned writers before restoring only owned PRE.
Uncertain cleanup/restoration remains a blocker; preserve evidence and report it.
