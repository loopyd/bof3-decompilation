# Naming rules

## Contents

- [Authority and scope](#authority-and-scope)
- [Evidence and identity](#evidence-and-identity)
- [Name schema](#name-schema)
- [Shared names and ordinals](#shared-names-and-ordinals)
- [Maps, data and source paths](#maps-data-and-source-paths)
- [Spelling invariants](#spelling-invariants)
- [Evidence retention and stopping](#evidence-retention-and-stopping)
- [Acceptance and recovery](#acceptance-and-recovery)
- [Branch constraints](#branch-constraints)

## Authority and scope

The caller selects targets, selectors, operations and write paths. Workers accept
`audit-target TARGET` or `apply TARGET SELECTOR...`; a saved-receipt review belongs
to `bof3-reviewer`, not the audit/apply worker. An audit writes evidence only.
A packet, preview, successful link or generated report grants no semantic approval
or wider write authority. Missing prerequisites go to the parent.

The parent owns HEAD, dirty-state adoption, cross-target reconciliation, recovery
and publication. Workers do not query or mutate Git, install dependencies, spawn
children, edit the naming baseline, or modify shared maps, headers, indexes or
caches outside explicit authority. Shared config may be edited when boundary,
residency, compiler-flag, or naming-gap evidence requires it; report every shared-config change.
Task scope does not expand through a dry run.
Representation belongs to [types](../../bof3-types/SKILL.md), extraction to
[macros](../../bof3-macros/SKILL.md), and successful-match metadata to
[reverse engineering](../../bof3-re/SKILL.md).

Use exact caller and packet paths. Directory inventories, recursive residual
searches, campaign history and session discovery are not naming evidence. Hash
known artifacts directly. A filename collision is handled by the transaction,
not by searching for a free slot or inventing a synonym. A missing or inconsistent
path goes to the parent. Another payload requires explicit authority.

## Evidence and identity

Read the [target contract](../../bof3-re/references/target-contract.md) and
[editing and recovery](../../bof3-re/references/editing-recovery.md) for their
shared obligations. Identity is target-qualified `@source` plus reviewed original
boundaries, not filename, neighboring symbol, raw prefix or equal address.
Prove behavior from complete original instructions, callers and consumers.
Macro bodies and declarations establish C ABI; absent arguments or residual
register values do not. An unclamped table index has no proven runtime bound just
because a finite pointer run is visible.

For data, establish storage section, finite extent, element width, initializer or
runtime consumer, and owner independently. Content kind is not storage section;
a typedef or bytes alone proves neither. Keep unknown facts and `INFERRED:`
observations with their missing verification. A useful outcome can be an unresolved
row with its next bounded question. An absent list row does not cancel an explicitly
authorized selector; leaving selected semantic debt unchanged does not close it.

A foreign reference needs a proven supplier. Lexical callers, successful links and
equal overlay addresses do not establish residency. Foreign propagation requires
identical complete reviewed carve bytes in an explicitly selected consumer, or a
reviewed executable supplier with no other payload covering the address.
`foreign-ownership` and `foreign-conflict` remain blockers. Parent-selected fan-out
migrates consumers together without alternate spellings.

## Name schema

A semantic name has at most four camelCase tokens and 48 characters, starts
lowercase and names the work. Its leading token is a functional category.
Recorded vocabulary includes `render`, `state`, `input`, `resource`, `audio`,
`text`, `ai`, `menu`, `save`, `math`, `table` and `boot`; another accurate category
is legal. `func`, `helper`, `sub`, `temp`, `misc` and `unknown` are refused.

Names omit composed target tokens and trailing addresses. Record offsets and
widths belong to typed views. All semantic function and data names omit
`quadword`, `qword`, `halfword`, `word`, `byte`, `nybble` and `nibble`, including
plural, uppercase, snake_case and numbered forms such as `Halfwords`, `BYTE` and
`Byte2`. There is no shape licence or data exception. Semantic filenames carrying
these tokens are debt too. Unknown roles retain raw `func_<ADDRESS>` or
`D_<ADDRESS>` placeholders rather than address-anchored semantic spellings.

Data uses camelCase with a role suffix such as `Table`, `Strings` or `State`.
Locals and fields use camelCase, types PascalCase and macros upper snake case.
Exact C symbols and protocol literals retain their case. Use `s8/u8/s16/u16/s32/u32/f32`,
hex addresses, offsets, masks and encoded values, and decimal human quantities.
Preserve braces and assembly/Splat function order. Use C89 block comments.

## Shared names and ordinals

One target has one name per address and unique semantic spellings. Two targets
of one source parent may share a role spelling with identical or different bytes;
`shared_with` records the byte relation and the identity matrix calls the role
`same_parent_role`. Different case for one role remains a `case_variant` refusal.
Reviewed identical bodies form one identity decision, not separate guesses.
Every affected target still proves its own complete contribution.

An already-named member can anchor a shared rename without a write. Separate
target units keep separate files; the allocator chooses the smallest free numbered
filename when needed. Identifier and filename suffixes are not interchangeable
identity evidence. A collision permits a more specific evidenced object word,
not an invented role.

An ordinal is a last resort when no evidence separates the roles and complete
instructions agree except for mechanical immediate constants or addresses, or are
byte-identical. Table bases, passed constants, carried pointers and record access
offsets can be mechanical differences; that does not prove equal semantics.
A qualifying sibling carries the same stem. Same-target or family siblings may
qualify. The packet's `shape_pairs` uses complete-span `same_shape` comparison;
`ordinal_check_contract` states its boundary. A refusal is a parent question,
not permission to inspect checker internals.

Trailing digits and a single trailing capital letter need the same shape licence.
Spelled positions such as `EntryTwo`, `TwentyFive`, `LastStep` and Roman positions
such as `phaseIV` are refused outright. A lone `I`, `V`, `X`, `C`, `D`, `L` or `M`
inside a name can be a coordinate, index or size, but as its last token needs the
ordinal licence. Without evidence or licence, retain raw placeholders as debt.
Naming checks and symbol checks enforce the shape; byte identity alone cannot
waive a semantic or ordinal failure.

## Maps, data and source paths

Every non-address map symbol except SDK needs an origin-tagged definition in a
lift, header/source declaration or `WEAK_SYMBOL_AT`. Symbols checks establish
origin/raw-prefix consistency, not semantic or kind approval. Data needs `@source`
and `@kind table|rodata|bss|data`; preserve a proven kind during spelling changes.
Manifest-claimed support bindings need target-map address entries. A deliberate
typed alias needs evidence, not silent spelling drift.

A target map holds one row per address. A second aggregate, scalar or typed view
cannot add a parallel name in the same map. Cross-layer aliases can be legal,
but must satisfy the target contract's composition and duplicate-symbol rules.
Shared-map data claims apply to every composing target; keep data local until
address, content and runtime-role evidence covers all consumers. Equal overlay
addresses or PsyQ roles do not prove shared ownership. Check `config/sdk/psyq.txt`
and preserve verified `[psyq.libraries]` members. Reviewed data exclusion uses
`Cd SIZE @ ADDRESS`; `af-` alone is recreated by replay `aa`.

Splat stubs use boundary names, not authored `@source` basenames. A collision-renamed
source retains its `source_dir/<boundary-name>.c` stub projection. Metadata and
manifest claims own identity. Layout, classification and binding changes require
their own authority.

## Spelling invariants

Spelling-only changes preserve address, storage extent/kind, width, signedness,
volatility, layout, ABI, compiler settings, ordered flags, boundaries and function
body. Migrate the whole owned spelling, including declarations, bindings, callers,
source paths, claims, Splat labels/`@source`, reviewed annotations and affected
compiler keys. No compatibility aliases. A map normalization is not semantic
approval. Baseline maintenance needs explicit authorization and cannot hide debt.

Source relocation preserves parsable function-level `@behavior` and authoritative
`@source`, `@kind`, evidence comments, load addresses and SDK maps. Use existing
`src/bof3/<subsystem>/` directories, not target directory levels. Private headers
stay under `include/bof3/<subsystem>/`, public headers under `include/`, and shared
implementation templates under `include/<subsystem>/`. Preserve justified root
headers, generated `psyq_source`, target configuration and `source_dir`. Build
outputs and toolchains are regenerated through their owners, never hand-edited.

Local renames preserve types, declaration order, body structure, ABI and all other
tokens. Shadowing, macro expansion, labels and declaration scope matter. Member
selectors after `.` or `->` are excluded from local replacement maps unless the
field is separately selected. Lexical use counts are leads, not role proof.

## Evidence retention and stopping

The saved dry run is mandatory for an already-authored rename. Apply validates
the same names, complete planned edits and captured live inputs; it does not prove
that semantic review happened. Capture full PRE bytes, existence and safe file
identities for every planned path before mutation. Use OS-default creation and
preserve file-type, symlink, inode and hardlink guards. Never capture, check or
restore permission bits, or use metadata-preserving copies. A later reconstruction
is not a PRE image.

Receipts use exclusive new outputs and capture directories. Keep failures and
superseded previews under distinct paths. Never redirect stdout over naming JSON,
overwrite a receipt, delete a failed capture, or retry a refusal with a different
name, narrower plan or wider ownership. Changed names or plans need fresh previews
when the owning continuation decision permits them. An out-of-scope planned path
stops before apply. Transaction limits do not grant ownership.

A known raw caller alias absent from preview edits and PRE capture stops that row
before apply. It stays blocked until the parent supplies a supported capture and
transaction disposition. Workers do not extend the plan manually or invent a
copy-only PRE. This does not retroactively validate incomplete historical captures.

`owned_spelling_check` covers planned edit paths only. Acceptance requires
`checked:true`, no unreadable paths and no old-spelling residuals. Its file rows
include planned configuration paths; it is not a request for another absence scan.
Missing caller coverage or a required receipt path goes to the parent.

## Acceptance and recovery

Already-exact naming lanes select measured exact bodies only. Exact functions
stay exact. Unselected partials preserve complete measurements and compiled image.
A separately authorized retained-partial spelling edit preserves body,
`@status partial`, `@match` and `@residual` byte for byte, with unchanged percentage,
compared/matched sizes and first mismatch. Improvement, regression, transition to
exactness, body edits or metadata canonicalization are outside that exception.
Nonzero partial results are expected evidence, not passing exactness. Use
`naming check --preserve-from PLAN` for the supported captured-transaction branch.
It compares complete linked PRE/POST function images and mismatch results over
the full affected closure. Keep `exact` and `preserved-partial` outcomes separate;
a passing preservation check is not an exact lift-gate pass. See the playbook for
plan fields, current limits and target-stage obligations.

The combined naming check determines affected functions, including discovered
callers. Resolve transitive translation-unit consumers for header edits and foreign
consumers through their owning targets. Incomplete/truncated coverage is a blocker.
Clean selected records can coexist with a failing whole-target report. A byte gate
neither approves names nor closes excluded debt. Full-target completion needs an
untruncated inventory and a disposition for every authorized row.

On the first failed required gate, stop with the batch applied and preserve its
unique evidence for parent recovery. Do not restore, retry or discard history
without the owning decision. A transaction's internal refused-proof rollback is
not permission for worker-initiated recovery. Parent whole-target comparison and
independent review precede acceptance. A snapshot becomes stale after config
renames; refresh automatically before the next indexed read, outside pinned transactions.

Reports separate applied, unchanged, blocked and verification-only rows. A no-op
needs a reason. Keep one structured, receipt-derived row list; optional Markdown
is a pointer, not a second rationale ledger. State actual command history, status,
coverage, skips and gaps, not intended names or a fabricated self-hash. Worker
Git/publication remain parent-owned; evidence-only shards do not close a row or
target. Parent measures final tool counts and wall time from available transcripts;
workers do not discover their own sessions to estimate cost.

## Branch constraints

A migration draft is a proposal only. The playbook's mechanical draft may flag
names for review but never replaces original-byte evidence.

Retained cosmetics require parsable metadata before each rung. Preserve
`INFERRED:`, evidence, `@behavior`, `@source` and `@kind`; stale tags require their
metadata authority. Dead macro/extern removal requires proven zero users; never
remove a `WEAK_SYMBOL_AT` or map binding. Declaration consolidation requires
token-identical forms; qualifiers are behavior. A surviving macro body is not
simplified by cosmetics. Loop, branch, statement, declaration or initializer
rewrites, type modernization, extraction, volatile/signedness changes, layout
moves, SDK/shared-header changes and compiler-flag changes are not safe cleanup.
Style drift in a byte-matched lift is matching evidence, not a reason to reformat.
Lift-body cosmetic failure follows its narrower revert rule, not fix-forward.
