# Naming rules

## Contents

- [Naming rules](#naming-rules)
  - [Contents](#contents)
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

Caller selects targets, selectors, operations and write paths. Workers accept `audit-target TARGET` or `apply TARGET SELECTOR...` only. Audits write evidence only. `bof3-reviewer` reviews saved receipts. Packets, previews, links and reports grant neither semantic approval nor wider scope. Send missing prerequisites to parent.

Parent owns HEAD, dirty-state adoption, cross-target reconciliation, recovery and publication. Workers never query or mutate Git, install dependencies, spawn children or edit naming baseline. Shared maps, headers, indexes and caches need explicit authority. Report every shared-config edit. Require boundary, residency, compiler-flag or naming-gap evidence. Delegate representation to `$bof3-types`, extraction to `$bof3-macros` and successful-match metadata to `$bof3-re`.

Use exact caller and packet paths. Hash known artifacts directly. Directory inventories, recursive residual searches, campaign history and session discovery supply no naming evidence. Let transaction resolve filename collisions. Never hunt free slots or invent synonyms. Report missing or inconsistent paths to parent. Another payload requires explicit authority.

## Evidence and identity

Identify by target-qualified `@source` and reviewed original boundaries, never filenames, neighbors, raw prefixes or equal addresses. Prove behavior from complete original instructions, callers and consumers. Macro bodies and declarations establish C ABI. Absent arguments and residual registers do not. Finite pointer runs cannot bound unclamped runtime indexes.

For data, establish section, finite extent, element width, initializer or runtime consumer and owner independently. Distinguish content kind from storage section. Neither typedefs nor bytes alone prove either. Record unknowns and `INFERRED:` observations with missing verification. Return unresolved rows with next bounded question. Missing list rows never cancel explicit selectors. Unchanged semantic debt stays open.

Prove foreign suppliers. Lexical callers, successful links and equal overlay addresses cannot prove residency. Require identical complete reviewed carve bytes in explicitly selected consumer or reviewed executable supplier with no overlapping payload. `foreign-ownership` and `foreign-conflict` block propagation. Migrate parent-selected consumers together without alternate spellings.

## Name schema

Use lowercase-first camelCase, at most four tokens and 48 characters. Name work by functional category first. Recorded categories include `render`, `state`, `input`, `resource`, `audio`, `text`, `ai`, `menu`, `save`, `math`, `table` and `boot`. Other accurate categories allowed. Reject `func`, `helper`, `sub`, `temp`, `misc` and `unknown`.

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

Require one name per address and unique semantic spellings per target. Targets under one source parent may share a role despite byte differences. `shared_with` records byte relation. Identity matrix records `same_parent_role`. Reject case differences as `case_variant`. Decide reviewed identical bodies together. Prove each target's full contribution separately.

Already-named members can anchor shared renames without writes. Keep target files separate. Allocator picks smallest free numbered filename when needed. Never interchange identifier and filename suffixes as identity evidence. Resolve collisions with evidenced object words, never invented roles.

Use ordinals only when roles remain indistinguishable and complete instructions match exactly or differ only by mechanical immediates or addresses. Table bases, passed constants, carried pointers and record offsets may differ mechanically without proving equal semantics. Require same-stem sibling in target or family. Packet `shape_pairs` uses complete-span `same_shape` comparison bounded by `ordinal_check_contract`. Send refusals to parent. Never inspect checker internals to bypass them.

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

Save mandatory dry run for already-authored renames. Apply validates names, complete edits and captured live inputs, not semantic review. Before mutation capture full PRE bytes, existence and safe identities for every planned path. Use OS-default creation. Preserve file-type, symlink, inode and hardlink guards. Never capture, check or restore permissions, copy metadata or reconstruct PRE later.

Use exclusive new outputs and capture directories. Keep failed and superseded previews distinct. Never redirect stdout over naming JSON, overwrite receipts, delete failed captures or retry refusals by changing names, narrowing plans or widening ownership. Changed names or plans require authorized continuation and fresh previews. Stop before apply on out-of-scope paths. Limits grant no authority.

If preview edits or PRE omit a known raw caller alias, block row until parent supplies supported capture and transaction disposition. No manual extensions, copy-only PRE or retroactive validation of incomplete captures.

`owned_spelling_check` covers planned paths including configuration. Require `checked:true`, readable paths and zero old-spelling residuals. Never repeat absence scans. Report missing caller coverage or required receipt paths to parent.

## Acceptance and recovery

Already-exact lanes require measured exact bodies. Keep exacts exact. Preserve full measurements and compiled images of unselected partials. Separately authorized retained-partial spelling preserves body, `@status partial`, `@match` and `@residual` byte for byte. Keep percentage, compared/matched sizes and first mismatch unchanged. No improvement, regression, transition to exactness or metadata canonicalization. Nonzero partial results are evidence, never exact passes. Follow [preservation](lane-playbook.md#retained-partial-naming-preservation) for complete linked PRE/POST images, mismatch checks, limits and delivery duties.

Require complete combined coverage including discovered callers, transitive header translation units and foreign consumers through owning targets. Truncation blocks acceptance. Clean selections may coexist with whole-target failure. Byte gates neither approve names nor close excluded debt. Target completion requires untruncated inventory and disposition for every authorized row.

At first failed required gate stop applied. Keep unique evidence for parent recovery. No restore, retry or discarded history without owning decision. Internal refused-proof rollback grants no worker recovery authority. Require parent whole-target comparison and independent review before acceptance.

Separate applied, unchanged, blocked and verification-only rows. Explain no-ops. Keep one receipt-derived structured list. Optional Markdown points to it. Report actual commands, status, coverage, skips and gaps, not intentions or fabricated self-hashes. Evidence-only shards close neither row nor target. Parent measures final tool counts and wall time from available transcripts. Workers never discover sessions to estimate cost.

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
