# BOF3 textures

`bof3-textures` catalogs original US PlayStation graphics sources and exports
self-contained archive packages. It can edit raw VRAM upload words, their
4-bit or 8-bit index interpretations, exact color-word images, and qualified
palette-word banks within their original allocations.
It also edits qualified resident animation step pairs and five-byte cell records.
Qualified sprite-definition tables expose editable draw-state bytes.
Recognized sprite banks and standalone roots have editable index planes, palette
words, programs, and cells. Compression layers stay within their original spans.

Start with [Find and edit graphics](docs/graphics.md) to trace an actor, terrain
surface, effect or screen to its source entries. The catalog separates stored
records from conditional draw state and observations of individual consumers.
Some actions, palette changes, shared uploads and generated images still lack
a verified reconstruction. Strict coverage and complete verification return
exit 1 while any required evidence is missing.

The catalog retains qualified original audio containers, including auxiliary
containers, as `audio-owned-container` resources. Textures preserves their bytes.
Use the [audio tool](../bof3-audio/README.md) for audio decoding and edits. This ownership
disposition does not establish sample pairing, loading, playback, or the meaning
of unused bytes. Auxiliary containers remain opaque; their ownership does not
identify all bytes as envelope data.

Qualified STR files retain their complete sector-stream extents. `CAPCOM30.STR`
delegates video to the existing media workflow and XA audio to the audio tool;
the three qualified `BIN/` STR streams delegate selected XA audio to that tool.
Their residual sector roles and complete byte interpretation remain unresolved.
Textures preserves these streams and refuses edits to them.

## Build

Use Rust 1.98.1 with edition 2024. The crate declares Rust 1.98 as its minimum.
The lockfile uses dependencies already approved in this repository. Build from
the repository root with the installed toolchain and cached dependencies:

```sh
cargo build --offline --locked --release --manifest-path tools/rust/bof3-textures/Cargo.toml --target-dir build/tools/rust/bof3-textures
build/tools/rust/bof3-textures/release/bof3-textures --help
```

PNG interchange requires installed FFmpeg with the `png` codec and both `pal8`
and `rgba` pixel formats. Publication requires GNU coreutils `mv` with `--no-copy` and
`--no-clobber`. Commands do not install these tools.

## Repository commands

The repository exposes the component as `bin/harness textures`. Each operation
builds the Rust executable offline with its installed pinned toolchain, then
forwards arguments and the exit status. Discover operations and check setup with:

```sh
bin/harness textures --help
bin/harness setup --component textures
bin/harness doctor --component textures
```

Setup builds this component from cached dependencies. Doctor checks the existing
binary, source freshness, toolchain, and external tools without building or
installing them. The standalone executable also supports every operation below.

## Source package

Create a source ZIP with installed `zip` and `unzip`:

```sh
build/tools/rust/bof3-textures/release/bof3-textures package out/textures/bof3-textures-source.zip
```

The output must be new. The archive includes both local Rust crates, lockfiles,
the MIT license, release qualification metadata, build instructions and the
texture guides. Links to the audio and text manuals require the full checkout.
The ZIP excludes game media, exported images, and build outputs. It uses the
source tree where the executable was built. Use `--source-root REPOSITORY_ROOT` to select another
checkout containing the two crates and the qualification manifest.

Extract the archive, then use the build command above from its `bof3-textures`
directory. The build requires the declared Rust toolchain and the locked Cargo
dependencies. Offline builds require those dependencies in the local Cargo cache.
The package does not vendor them or install tools.

## Inputs and commands

Catalog and edit inputs must match the complete `SLUS_004.22` qualification manifest in
[config/original-us-disc.json](../../../config/original-us-disc.json). Supply an original EMI, the original executable or a complete
extracted-disc root. Generated entry dumps are not additional original files.
Other releases and PSP data are unsupported. An individual archive whose bytes
occur at several original locations requires `--source` with its original path.
Tree qualification checks every directory except the generated entry directory
beside each original EMI. It ignores root XML, WAV, and `license_data.dat`
outputs, rejects other extra files and symlinks, and bounds inventory traversal
at 65,536 entries.

Use the existing disc extractor to create a fresh input tree. XA files must
contain 2336 bytes for every 2048-byte logical sector in their ISO extent.
Older extractions with truncated STR files fail qualification. The texture tool
does not repair inputs. Complete physical inputs do not establish complete
graphics support.

```sh
bin/harness media disc extract -i 'inputs/external/Breath of Fire III (USA).cue' -o out/original-us
build/tools/rust/bof3-textures/release/bof3-textures categories --json
build/tools/rust/bof3-textures/release/bof3-textures index out/original-us --output out/textures/index.json
build/tools/rust/bof3-textures/release/bof3-textures query out/textures/index.json --category unclassified-graphics --json
build/tools/rust/bof3-textures/release/bof3-textures unpack out/original-us/BIN/BATTLE/BATL_DRA.EMI --output out/textures/dragon-upload
build/tools/rust/bof3-textures/release/bof3-textures pack out/textures/dragon-upload --output out/textures/packed --json
build/tools/rust/bof3-textures/release/bof3-textures coverage out/original-us --strict --json
build/tools/rust/bof3-textures/release/bof3-textures verify out/original-us --json
```

Create the output parent first. Each output must be new and outside its input.
Exit 0 means the requested operation succeeded, exit 1 means required coverage or
verification remains incomplete, and exit 2 reports invalid input or an operation
failure. JSON errors are written to standard error. Query results and reports use
JSON on standard output, including when `--json` is omitted.

## Qualified byte ranges

```sh
bin/harness textures ranges FILE --json
bin/harness textures ranges --stdin --json
bin/harness textures ranges --identity --json
```

`bof3.texture-ranges/v1` reports reviewed graphics fields in original EMI
payloads and the US executable. Each response binds physical stored ranges to
source and payload hashes, entry descriptors, evidence and the owner's
interpretation. `--identity` reports that interpretation without reading input.
Unknown inputs return `source: null`; unresolved bytes stay unclassified.
See [byte ranges](docs/byte-ranges.md) for coordinates, qualification and limits.

## Catalog

The index schema is `bof3.textures-index/v18`. A resource ID combines release,
original path, and EMI slot or file locator. Equal hashes retain distinct original
locations. Each physical resource has its byte offset, size, hash, kind, game categories,
storage, decode and pack status, evidence, dependencies, known uses, and findings.
The catalog includes non-EMI files and identifies resources owned by the text,
audio and media tools.

[Graphics source paths](docs/source-paths.md) separates stored payloads, decoded
records, resident bases and runtime producers. Use a complete US tree to
resolve links across archives.

Query supports `--category`, `--source`, `--asset`, `--storage`, `--kind`,
`--palette`, `--animation`, `--dependency`, and `--evidence`. Source matching uses
substrings. Other filters match exact identifiers. Filters combine with AND.
Resources remain in original-file and slot order. Empty results do not prove
that a category is absent from the game.

Qualified content mappings recognize glyphs, portraits, interface graphics and
logo or raster-label images. Use the `font`, `portrait`, `interface` and
`system-screen` category filters to discover these resources. Content recognition
also covers identical original copies of the `FIRST.EMI` entry 4 portrait atlas
and the `SHISU.EMI` entry 2 atlas of windows, arrows and controls. Both the payload
hash and upload layout must match the qualified source. Each copy keeps its
original locator and its own dependency evidence.
Use the `unclassified-graphics` filter to locate unresolved roles in a
partial input. Dependency filters locate links within a known category.

Atlases with qualified consumer evidence name their physical palette sources in
`dependencies`. Check the caller, program selector and last completed writer
for the draw you want. Each source's `uses` lists direct users, indirect
references and usage descriptions. A group can list a caller even when a
particular initial state selects only one of its programs.
Use `--dependency glyph-layout` to find the four
[glyph readers](docs/catalog.md) and their atlas and palette dependencies.
FIRST entry 8 supplies the sixteen staged CLUTs. Plain strings can also
select colors in VRAM beyond that row's staged portion. Inspect the last
writer before editing a glyph that appears after ENDKANJI loads.
The [portrait controls](docs/graphics.md) cover BATE, SHISU, SHOP, STATUS,
SISYOU and START. Each overlay has twelve editable 40 × 48 rectangles
and selects palette columns on rows 481 and 482. Inspect `wrapped_calls`
for party substitutions and `calls` for direct readers. The palette's
`uses` list includes the associated selection IDs.

Use `--dependency archive-request` or `--dependency palette-stage` to find
qualified palette loading paths. Follow `archive-request` to the original
requester and `palette-stage` to the active copy. Use the full source tree
to resolve consumers outside a single archive.

The FIRST bootstrap copies 32 rows of 256 words from `0x80033800` to
`0x80037800`, after clearing source rows 28 through 31. Its four qualified
palette entries occupy rows 0, 1, 2 and 26. BATE, SHISU, SHOP and STATUS
copy rows 1 and 2 separately once ready. SISYOU restores row 2 and keeps
the incoming active colors on row 1. START stages the block again.

Qualified bank destinations in the `PL`, `BPLD` and `BPLU` source families have a
`stream_request` record. It identifies the original EXE request family, index,
loader slot, disc LBA and three selector identifiers. Only the 19 qualified
members of each family are mapped. The original request function accepts a byte
index without enforcing these family extents.

Three-root `PL` banks expose `stream_request.party_records` and the
`field-character` category. Each item identifies a root, a selector ID, the
mutable record index and the original default name. The art and matching root
bytes support a visual variant. Save data determines the active party.
Battle banks use `battle_request` for the party, transformation or form route,
side and disc slot. The field-party default alone cannot select a battle actor.

Use `--dependency stream-request` or `--dependency root-selection` for field
banks and `--dependency root-overlap` for battle replacements. A request can
be skipped or still pending at draw time. Follow the [load order](docs/source-paths.md)
for completed writes, including raw clears and compressed banks at `0x8003B800`.
Check the surviving root and the last staged palette before rendering.

The `draw-clut`, `palette-stage` and `image-stage` dependencies retain the
initializer's conditional draw context. For an explicit slot from 0 through 7,
palette zero of the selected root supplies 32 words at VRAM row 495, starting
at word `32*slot`, after the pending palette upload executes without an
intervening overwrite. The initialized CLUT selects that same start. Indices
above 31 need separately proven neighboring colors. The image queue targets
VRAM X 320 words and Y `(80*slot)&255`, unless the entity skips its image upload.
These relationships do not establish the gameplay slot range or current state.

The title initializer waits for DEMO, copies the shared palette block and marks
its upload pending. DEMO entry 7 supplies eight rows at source RAM `0x80034000`,
which map to staging RAM `0x80038000` and conditional VRAM rows 484 through 491.
Other rows in that shared copy require their own source bindings.

Use `--dependency entry-order` to find qualified same-archive transfer ordering.
These edges link entry 7's type-1 bank to entry 3's 16,384 zero bytes at
`0x8003b800..0x8003f800`. On the normal, unskipped path without an error and with
mode bit `0x20` clear, entry 3 finishes transferring before entry 7 is selected.
The intervening types 6, 8 and 7 retain their audio owner. Their complete RAM
effects, later writes, palette selection and draw-time state remain unresolved.
An edge is partial when the original EXE is captured and unresolved otherwise.
The zero-filled entry remains preservation-only; its `uses` field names the bank.
This order does not establish a decoder dependency on zero history, completed
loading or active residency.

Query checks source content and inventory plus the compiled schema, qualification,
format, package, and mapping policy. It refuses a stale or altered catalog and
prints a rebuild instruction. Timestamps do not establish freshness. Rebuild the
executable after changing its interpretation sources.

## Edit packages

See [Edit a shared font glyph](docs/glyph-edit.md) for a complete words-edit,
packing, and byte-verification example using the original FIRST atlas.
[Edit an opening-scene palette](docs/palette-edit.md) covers a palette-word edit,
its observed field draw context, and re-export of the packed result.
[Edit a terrain texture and its palette](docs/terrain-edit.md) changes a bounded
AREA024 index patch and its conditional palette source, with byte verification.
[Edit a compressed sprite image](docs/bank-image-edit.md) covers a mode-2 index
plane, a stored palette word, compression limits, and re-export.

The manifest schema is `bof3.textures-package/v19`. The package includes qualified
original snapshots, validated baseline snapshots, raw resources, its bound catalog,
and coverage. A new original export uses the original snapshots as its baselines. A
qualified raw upload also has `words.json` and indexed `indices-4.png` and
`indices-8.png` views. These PNGs use diagnostic grayscale. They do not identify
a game palette, texture mode, UV layout, or assembled sprite.

The same upload exports `colors-16.png`, an editable RGBA representation of its
16-bit words. Its width equals the VRAM word width. RGB channels use exact
5-bit expansion, `(value << 3) | (value >> 2)`. Alpha encodes the source word:
0 means word zero, 128 means STP is set, and 255 means a nonzero word without
STP. STP black therefore remains distinct from zero. Alpha is reconstruction
metadata here, not a simulation of GPU blending. This view does not establish
that a game consumer selects 16-bit color rendering.

Keep this PNG in 8-bit RGBA format with its original dimensions. Packing refuses
RGB channels outside the exact expansion, other alpha values, nonblack pixels
with alpha 0, and black pixels with alpha 255. It never rounds colors. Edits to
`colors-16.png`, `words.json`, and raw word edits request complete 16-bit words.
Each changed word must agree with overlapping edits, including index views.
Edits to different words combine; an unchanged word does not override an edit.
Palette and save-icon color words follow the same rule. Index views retain
byte-level reconciliation. The tool reports conflicting views and publishes
nothing. Older packages must be unpacked again with the current executable.

Qualified FIRST glyph, SHISU portrait, and DEMO logo, label and scrolling-panel atlases also
export read-only `preview-N.png` files. Each manifest `previews` entry names
its original `palette_resource`, `bits`, and `first_word` within that palette.
These are whole-atlas views using conditional static palette associations.
They do not assemble sprites, prove the active selector, or establish runtime
loading or appearance. Other atlas regions can require different palettes.

DEMO entry 6 contains four 256-pixel-wide panels. The GAME entry 1 loop at
`0x801d18f8` selects 8-bit pages at VRAM X coordinates 320, 448, 576 and 704.
Records 11 through 14 at `0x801d1c6c` select UV `(0, 0)`, a 256x192 rectangle,
and palette rows 487 through 490 respectively. The four previews apply those
palettes to the whole atlas. They do not reproduce the loop's scrolling or fades.

Previews retain the package baseline's colors even when source views are edited.
Keep them unchanged. Edit the corresponding `indices-4.png` or `indices-8.png`
and the palette resource's `words.json`; packing rejects changes to a preview.
Exact palette words remain the authority for STP and blending metadata.

A qualified palette bank has an editable `words.json` containing its exact
little-endian PSX color words. Preserve the word count. These banks retain proven
source and staging addresses. The catalog does not select an active CLUT or
assign a diagnostic image to a game palette.

Use `--category save-icon` or `--kind save-icon-source` to find the embedded
memory-card icon data in `SHOP.EMI` entry 8 and `START.EMI` entry 9. Their equal
bytes retain separate resource IDs. The original header producer copies a
16-word palette and three 16x16 frames into an `SC` save header. The catalog's
`save_icon` field records the physical offsets; `--palette` and `--animation`
accept this resource ID.

Each source exports `words.json` and `save-frame-0.png` through
`save-frame-2.png`. Edit the 16 unsigned 16-bit palette words or the frame indices
from 0 to 15. Keep PNG dimensions and palette metadata unchanged. PNGs preview
the original palette; packed color changes come from `words.json`. Packing
preserves producer code and the gaps between stored frames. Changes in `raw.bin`
must follow the same image-range restrictions and agree with changed views.

The START producer at `0x801ef27c` copies the icon into an SC header. The
memory-card directory reader distinguishes all three edited frames on a
disposable save. In-game saving, loading and BIOS animation timing still need
separate observation. The emulator owns memory-card import and export.

A qualified outer compressed bank has a read-only `decoded.bin` view. Recognized
sprite banks and standalone roots export `sprite.json` with schema
`bof3.sprite-bank/v1`, plus `root-N/image-N.png` views for every decoded image
record. Query them with
`--kind sprite-bank`. The catalog's `sprite_bank` field reports the record counts
and image modes. Add `--records` to query its logical images, palettes, programs
and cells by their own source-bound identities. PNG width is twice the record's VRAM word width; each pixel
preserves one decoded byte. Its grayscale palette is diagnostic.

Original `BIN/BPLCHAR/BPLU349.EMI#0` stores the same three-root layout as a raw
type-0 payload. Its storage is `us-raw-three-root-sprite-bank`, with `sprite_bank`
metadata and no outer `bank` metadata or `decoded.bin` view. Its JSON and PNG
editing rules are the same as those below. Other raw destinations remain
unresolved unless separately qualified.

In `sprite.json`, edit each palette record's 32 unsigned 16-bit `words`, existing
program step pairs, and existing cell parts. The step and part rules below also
apply here. Keep root order, section offsets, image descriptors, record extents,
and list lengths unchanged. Palette records do not establish a complete image
CLUT: decoded images can select indices above 31. Exact words preserve STP, but
the neighboring colors, draw CLUT, and runtime palette updates remain unresolved.

Edit PNG indices while preserving dimensions and the diagnostic palette.
Mode-1 records accept bytes from 0 to 31. Mode-2 and raw-word records accept
bytes from 0 to 255. These byte planes do not select a GPU texture mode.
Changed aliases must agree on their complete palette, program, cell, or image
record. Conflicts name every changed view of the shared record. Unchanged aliases
do not override an edit. Image streams and any outer bank must fit their original
consumed byte spans. Raw banks retain their original payload size. Following pointers and
unconsumed bytes do not grant extra capacity. Packing preserves selection tails
except explicit qualified triple edits in `selections.json`. It preserves opaque
flags, headers, pointer tables, codec metadata, and unrelated bytes.
The bank's `raw.bin` and any `decoded.bin` are read-only; use its qualified views.
Unsupported internal variants retain read-only decoded bytes and refusal findings.

Use `frame EDIT_PACKAGE --asset RESOURCE_ID --context CONTEXT.json --output NEW_DIRECTORY`
to preview a selected sprite-bank or resident cell after validated package edits. It
publishes `frame.png` and a source-bound `frame.json` report without changing the
package. Supply the entity bytes, selected records, draw commands and part order
explicitly. Sprite banks need upload coordinates; resident cells use separate
raw texture and palette resource IDs with qualified upload descriptors.
See [Frame command](docs/composition.md#frame-command)
for the context fields and limits. The PNG is a derivative; edit the package's
source views to change its contents.

A recognized resident animation bank has an editable `animation.json` document
with schema `bof3.resident-animation/v5`.
A `decoded` program has editable step pairs. In each group keep slot zero
fixed. Reorder other `programs` entries only among sequences with equal
step counts. Preserve every original offset and its multiplicity. The two
`menu-symbol` confirmation selectors can trade positions. Edit their
cells while preserving the original pairs. An `unresolved` program keeps its entire original span and
finding read-only. Structural group or program table errors reject the
bank. See [resident selection](docs/selection.md#resident-banks).

For decoded programs, edit `duration` and `operand` values from 0 to 255.
Preserve all offsets, ends, group counts, program counts and step counts.
Durations below 128 select cells. Higher values select a forward step
target. Preserve each step's frame or control role and keep all references
valid.
Programs shared by several table indices must receive agreeing edits. Unchanged
aliases do not override a changed view. Conflicts name every changed program view.

Some frame operands read a lookup word beyond the declared cell-offset
table. Accepted aliases select a zero-part cell in that table or the qualified
effect payload described below. Their step pairs, headers,
declared offsets, lookup words and zero count bytes are read-only. Packing checks
these bytes against the original source after all cell, palette and image writes,
including edits submitted through a raw view. A part edit that overlaps a lookup
word is refused even when the changed lookup would remain within bounds.

The document's `cells` list contains one entry per payload offset. Keep its order,
`offset`, `end`, and part count. Each part contains a `size_code` from 0 to 15,
`horizontal_flip`, signed `x` and `y` anchors from -128 to 127, and unsigned `u`
and `v` from 0 to 255. Width is `8 * (1 + (size_code & 3))`; height is
`8 * (1 + (size_code >> 2))`. Keep `opaque_flags` unchanged. It preserves bits
4 through 6 of the original record. `horizontal_flip` stores bit 7, whose effect
also depends on the entity's flags and drawing path. V also depends on the
entity's offset. Editing these records does not resolve texture pages or CLUTs.
Packing preserves headers, cell tables, cell counts, padding, and unrelated
bytes. It applies the same restrictions to changes in `raw.bin`.

Query these banks with `--kind resident-animation-bank`. Use their resource ID
with `--animation`. Actor, encounter and effect bindings identify candidate
pages, palettes and selectors. Their actual use depends on the active entity.
Resident metadata separates playable programs, static menu symbols and
unresolved spans. Edit the cells of a menu symbol through the
same document. Leave its steps unchanged. An unknown reference blocks full
coverage. The verifier reports `partial-unresolved-programs` for banks with
unresolved spans, even when all original bytes reconstruct.

Qualified type-0 sprite-definition tables at `0x800E3800` export
`definitions.json` with schema `bof3.sprite-definitions/v1`. The first header
byte counts eight-byte records beginning at payload offset 4. Each record retains
its little-endian `id`, `clut_selector`, reserved byte, `page`, `v_base`,
`indexed_8bit` byte and `group`. The original lookup at `0x8014DD3C` selects the
first matching ID. These are draw-state records, not texture or palette data.

Edit only `clut_selector`, `page`, `v_base` and `indexed_8bit`, each from 0 to 255.
Keep IDs, groups, offsets, record order, count and schema unchanged. The depth
field retains its raw byte; nonzero selects the consumer's 8-bit branch. Packing
preserves the three zero header bytes and zero record byte 3. A qualified
US table ends immediately after the last counted record.
The table's `raw.bin` is read-only. Query physical tables with
`--kind sprite-definition-table`, or add `--records --kind sprite-definition`
for individual records. `sprite_definitions` reports record and tail-byte counts.

Definition records expose `first_match`, the CLUT with reset flags and the
local uploads that cover the page origin and palette start. A definition can
be shadowed by an earlier record with the same ID. Page corrections, entity
flags, later writes and the current resident base can change the draw.
Verification keeps the source checks separate from these conditions.

Use `query INDEX --records --kind resident-group` to inspect relative program
tables. Their `animation` edges identify the programs stored in each table;
`uses` retains aliased group slots and conditional definition references.
`--records --kind sprite-definition --dependency resident-group` finds the
definition-to-group links. These links require the same archive's qualified
definition and resident payloads, active pointers `0x800E3804` and `0x800D3800`,
and a stable entity whose flag byte at `0x24` has bit zero clear. They do not
establish that loading or the ID lookup executed. The final entity byte at
`0x4B` independently selects a program; direction and valid selectors remain
unresolved. Group tables are read-only, including through `animation.json`.

Qualified type-0 area payloads at `0x80104000` export `surface.json` with schema
`bof3.area-surface/v4`. A record identifies a stored word and its floor,
south-wall, east-wall, feature or switch uses. Edit `word` as an unsigned
32-bit integer. Preserve the zero words in `east_wall_releases`, including
any shared with a south wall. Keep active east walls nonzero.
The `timings` entries control palette and VRAM copy ticks
and frame sources. Each `coordinates` entry edits one shared rectangle or
four UV pairs. Use `tints` for setup colors, fades and gradients. Use
`decorations` for strip selectors and vertex colors. Preserve the final
tick, order, dimensions, offsets, cell IDs and geometry.
The [terrain guide](docs/terrain-edit.md) covers shared edits.

Bits 16, 17 and 18 permute the coordinate pairs; bit 15 controls the primitive's
semi-transparency flag. Nibble mode, selected when `word & 0xF00 == 0`, stores the
U and V tile origins in bits 0..3 and 4..7. Rectangle and paired modes select
coordinate bytes through the original header. Packing accepts those selections
only within the original consumer-qualified read spans, after all word edits
are combined. A payload bound alone does not authorize a new table reference.

Query these payloads with `--kind area-surface-metadata`. `surface-word` records
identify editable words; `surface-coordinate` and `surface-coordinate-pair`
records identify editable coordinate spans. `area_surface.request` reports the
original area index, request slot and disc LBA. The `area-request`,
`area-slot-lba` and `area-palette-stage` dependencies describe the conditional
load and staging conditions. See [catalog records](docs/catalog.md).
The `area` module resolves coordinate permutations, CLUT fields and both
graph-type branches. The full catalog checks the texture and palette
owners across both encodings. Later writes, camera placement and geometry
can affect which pixels reach the display.

The manifest's `graphics` path points to a `bof3.graphics/v7` document.
Edit the available arrays in `graphics.json` and preserve offsets, order
and record counts. The [actor and controller guide](docs/graphics.md#edit-an-area-selection)
explains the allowed values for field selections. For encounter sprites, boss hosts, effect programs, palette selectors,
generated textures and status badges,
follow the [battle and effects guide](docs/graphics.md#battle-and-effects).
AREA entries can hold object placements, mesh lists,
shared quads, world markers and the AREA189 fade table. Geometry may live
in a different entry from the placement. Follow [terrain and object
edits](docs/terrain-edit.md#edit-a-mesh-quad) to check linked uses.

Edit raw upload words as unsigned 16-bit values, or preserve a PNG's dimensions
and palette order while editing its indices. A 4-bit view accepts indices 0 to
15; an 8-bit view accepts indices 0 to 255. Keep unused holes zero. Changed views
that request different values for the same byte cause an edit-conflict error.
The error names all changed views at each conflicting byte. Unchanged views do
not override edits. Changes to preservation-only resources, allocation, source
snapshots, catalog descriptors, or diagnostic palettes fail.

Packing reconstructs from the package's snapshots without opening the former
source paths. It validates all members and outputs in a private staging directory,
then publishes a new tree with no-replace rename. It checks the resulting entry
bytes and every unrelated archive byte. The pack report records these checks
separately from runtime observations. To re-export a packed output, use
`unpack OUTPUT --package EDIT_PACKAGE --output NEW_PACKAGE`.
[Reopen packed edits](docs/reopen-edits.md) explains baseline validation and further
edits. Treating an edited archive as an original US input is rejected.

The `bof3.textures-pack-report/v3` report lists changed physical resources in
`files[].edited_resources`. Its `potential_impact` lists those resources and their
known dependents across the package, including logical records and their recorded
uses. Records whose bytes remain unchanged can appear here because they depend
on a changed containing entry. Identities and uses are sorted, and cycles are
visited once. Equal bytes in separate original sources retain separate identities.

Each affected resource retains its dependency targets, evidence status and
selection rules. `impact_complete` requires a verified catalog target or a
recognized external owner for each affected dependency. An original package
without edits has an empty impact set. A reopened package continues to report its
baseline changes relative to the qualified original. These fields describe catalog
relationships. `runtime` reports execution evidence separately. The manifest contains
the graph before editing in `index.resources` and `index.records`, through their
`dependencies` and `uses` fields.

## Format and evidence limits

Verification uses `bof3.textures-verification/v5` and reports structure,
dependencies, decoding, unchanged reconstruction, edited reconstruction,
unrelated bytes, and runtime evidence separately. On original inputs it exercises
the supported word, index, palette, bank, sprite, resident-record and save-icon
inverses, then compares complete reconstructed files with the originals.
For fixed control data, boot metadata and delegated resources, verification
checks the original payload hash, allocation and every output byte.
`unchanged_inverse` reads `preserved-byte-identical` for this path.
`editable_views` reads `fixed-byte-identical` only after the output matches.
The verifier also reparses the sector layout of each STR stream. The
`preserved_resources` count includes delegated text and audio, which retain
their existing owners. Unknown or unsupported resources prevent completion.

To check packed outputs independently, retain the edit package and run:

```sh
build/tools/rust/bof3-textures/release/bof3-textures verify out/textures/packed --package out/textures/dragon-upload --json
```

The verifier reconstructs intended output from the package without publishing
files. It reads the actual output tree, decodes its supported views, compares
them with the intended edits, and checks every byte outside the intended change
positions. Header fields, archive padding and gaps inside edited resources are
included. The check refuses symlink traversal in output members. Missing files,
malformed archives, changed allocations and mismatched views produce failed
properties in the JSON report.

Read `byte_comparison` for the selected input and `files[].byte_comparison`
for each source. `matched_bytes`, `mismatched_bytes` and `unchecked_bytes`
sum to `total_bytes`, the original length. Each file lists contiguous
`mismatched_ranges` by zero-based offset and length in bytes. A short or
missing output leaves an `unchecked_range`. Extra bytes have their own
`extra_bytes` count and `extra_range`. Either condition fails the check.
An unreadable file leaves its entire original range unchecked.

For more than 128 mismatch runs in one file, `mismatched_ranges` is null.
Read `mismatch_bitmap_hex` instead. Bit `b` of hexadecimal digit `i`, starting
with bit zero at the least significant end, marks a mismatch at file offset
`4 * i + b`. This keeps reports bounded even for alternating byte damage.

`byte_checks_passed` describes only these byte and source-view checks. For example,
an intact edited icon with damaged neighboring code can pass the edited-view
comparison while failing unrelated-byte preservation. The report retains file
and resource hashes and failure details. Neither byte equality nor decoded views
establish which palette the game loads. Verification returns exit 1 while
required checks remain incomplete, even when the bytes match. Invalid input
or an invalid edit package returns exit 2. Use `coverage --strict` to expose
unresolved logical sources, dependencies and unsupported operations.

Coverage schema `bof3.textures-coverage/v6` lists sorted IDs and counts under
`categories[].physical_resources` and `categories[].logical_records`. Look up
their extents, hashes and evidence in `physical.ranges` and `logical.ranges`.
Compare `physical.inventoried_bytes` with `physical.bytes` for the selected
scope. The [counting rules](docs/catalog.md#coverage) include headers, gaps and
padding and count shared data once. Only a corpus run can establish coverage of
all `physical.qualified_corpus_bytes`.
`present` identifies a category with members. `unknown` marks a category with
no identified member in this input. `unclassified-graphics` retains the
`unresolved` disposition. The regional screen check compares the full US
inventory with the specific European warning file and frame size.

`unresolved_dependencies` groups outstanding edges by kind, status, target and
reason. A capture alone cannot establish a source binding. Historical
`runtime` observations include archive hashes and consumer conditions.
Missing observations do not affect byte counts, strict coverage, full support
or exit status. The commands run without an emulator. `visual_review` in a
verification report stays `not-run`. Record visual findings separately.
Regenerate older indexes and packages with the current executable.

Raw upload placement uses `SLUS_004.22@0x80162698` and the existing EMI image
owner. Each chunk contains 32 by 32 little-endian VRAM words. Descriptor masks
are `0x3f` for X, `0x1f` for Y, and `0x3f` for row span, with 32-word coordinates.
The consumer at `SLUS_004.22@0x80163378` submits a chunk only when its whole
rectangle fits within 1024 by 512 VRAM words. Catalog `skipped_chunks` lists the
zero-based chunks it does not submit. In `BIN/ETC/FIRST.EMI` entry 6, only chunks
0 and 1 are submitted; chunks 2 through 15 remain in the package and round trip
exactly. Word and PNG views retain the complete logical source grid, including
skipped chunks. Skipped chunks do not wrap to the top of VRAM.

The library preserves PSX palette words, including duplicate colors and STP.
Only color word zero is transparent in the diagnostic color conversion. STP
black remains distinct. Blending also depends on consumer draw state and the
background. A PNG cannot replace exact palette-word metadata.

Palette banks are type-0 spans wholly inside `0x80033800..0x80037000`, with
32-byte alignment and length. The original entry loader at `0x80162BAC` and
sector path at `0x801625E4` bind the source bytes to RAM. The staging routine at
`0x8014E284` copies this buffer for the upload at `0x8014E22C`. All addresses are
in `SLUS_004.22`. The staging routine clears the following four rows, so those
rows are excluded. A bank can contain several palettes; word preservation does
not establish CLUT boundaries, upload timing, or the appearance of an edited asset.

The library's `packed` module implements the mode-1 byte expansion consumed at
`SLUS_004.22@0x8014E7F8`. Six five-bit values occupy bit positions 0, 5, 10, 16,
21, and 26 in each little-endian word. Encoding preserves bits 15 and 31 and
unused tail values. The sprite-bank owner below binds these records to qualified bank sections.

The `lzss` module implements the mode-2 byte stream consumed at
`SLUS_004.22@0x8014E8FC`. It retains the four-byte opaque prefix and uses
LSB-first flags with a 512-byte dictionary. The initial cursor is `0x1ee`;
only dictionary offsets below it are initialized to zero. Reading an unwritten
offset fails. Final-reference bytes beyond the declared image length are
reported separately and preserved during encoding. Unchanged streams remain
exact, and edited streams must fit the original allocation. The sprite-bank owner supplies the source extents used by editable packages.

The `bank` module implements the outer stream consumed at
`SLUS_004.22@0x80164064`, with forward overlapping copies at `0x801642F4`.
Qualified type-1 entries loaded at `0x8003b800` have a six-byte header and an
`0xff` terminator. Decoded size must match the first header word and cannot
exceed 1 MiB. References before the output start are invalid. The loader reads
1024-byte input blocks. A terminator in an earlier block can leave later data
in the stream. The inverse keeps unchanged streams exact, preserves opaque
header and trailing bytes, and fits the new encoding to the original consumed
span by splitting literal runs when necessary. An edit that cannot satisfy
these bounds fails before publication. Sprite records are checked separately.
The qualified raw `BPLU349.EMI#0` payload bypasses this outer codec. Original
type-0 dispatch at `SLUS_004.22@0x801622A8` selects `0x801625E4`, which copies
sectors into the entry's destination through `0x80162C14`. Packing edits its
sprite-bank records directly and preserves bytes outside the edited spans.

The `bank_image` library reads the eight-byte records consumed at
`SLUS_004.22@0x8014e6d0`. The header stores a 16-bit width in VRAM words,
a 16-bit height, and a 32-bit mode. Mode 1 uses `packed`, mode 2 uses `lzss`,
and other modes submit raw words. This mode does not identify GPU bit depth.
Dimensions must fit 1024 words by 512 rows, within a 1 MiB decoded bank.
Callers supply qualified record extents. Encoding preserves dimensions and mode,
the surrounding bank, and codec metadata. Edited streams must fit a separately
qualified allocation. Without proven reusable tail bytes, callers must bound
encoding at the original consumed length. A following image or animation pointer
does not establish free space. The library preserves mode-2 final-token overshoot
separately from image bytes. The sprite-bank owner supplies these extents for package edits. Draw CLUT
bindings and runtime appearance remain unresolved.

The `sprite_bank` owner recognizes the three-root table selected by
`BIN/ETC/GAME.EMI#0@0x801c1254` and standalone roots in qualified original
`BIN/BPLCHAR/` entries. A standalone root starts with the image-table offset
`0x10` and exports the same `bof3.sprite-bank/v1` document with one root at
payload offset zero. Its storage is `us-raw-standalone-sprite-root`. The catalog
keeps `root-installation` unresolved because the physical entry and declared RAM
destination do not establish an active root table or entity.

Each root contains ordered image, palette, program, and selection sections.
The first relative offset delimits each table. Image and palette tables use
32-bit offsets, and program tables use 16-bit
offsets. Each table has at most 256 indices. The palette consumer at
`SLUS_004.22@0x80166c48` copies 32 words per selected record. The selection
consumer at `0x8014dc08` can skip an image upload according to entity state.
Selection tails stay opaque outside the qualified field-route slots described
below. Contained triples alone do not establish valid runtime indices or editable
records. Recognizing these sections does not assign a bank to a field or battle
category.

Input files are bounded at 128 MiB, indexed images at 1,048,576 pixels, and each
codec process at 20 seconds. Invalid extents, malformed images, changed snapshots,
escaped package paths, missing members, and existing destinations cause failure.

The [composition library](docs/composition.md) computes qualified rectangle and
quad geometry from an explicit entity and graph type. It preserves the original
flip dispatch, scale rounding, UV wrapping, texture-page correction and encoded
CLUT fields. Its indexed sampler handles rectangles and the consumer's
axis-aligned quads, including fixed-point triangle interpolation. Ordered source
frames retain exact color words. They do not infer source residency or reproduce
scene rendering.

The [selection library](docs/selection.md) resolves an explicit selector
against a root. `selections.json` uses `bof3.sprite-selections/v2`. Choose an
existing image and program pair from that root with enough steps to preserve
its initial cursors. Set `mirror_flag` to 0 or 1, or keep the stored value.
Preserve the root, selector, image-skip state, slot order and count. Other
field triples remain fixed. The naming preview uses only root zero, selectors
8 through 15. Battle packages expose all stored action triples up to each
root's table boundary, including facing, status and transformation blocks.

For PLP calls and high-bit executable actions, edit the corresponding
`party_calls` or `party_actions` list in `graphics.json`. The catalog
links the matching bank or resident definitions and programs.
The original incoming helper context for `BIN/PLCHAR/PL27A.EMI#3` root 2,
selector 5 remains separately identified. It does not establish retired stores,
palette choice, uploads or rendered appearance.

The `animation` library reads bounded program headers, step pairs, and cell
offsets using the US consumers at `0x8014d910`, `0x8014d978`, and `0x8014daec`.
It preserves cell payloads and allocation while re-encoding existing step pairs.
Forward transitions branch once on a duration byte at or above `0x80`, then fetch
the target directly. Initialization and reverse playback differ. The library
models the two forward variants and reverse loop in consumer updates, without
assuming a frame rate. `PlaybackMode` selects `ForwardLoop`, `ForwardStop`, or
`ReverseLoop`. Switching modes retains the literal byte cursor returned by
`Playback::cursor()`.

The reverse consumer at `0x8014da24` decrements the byte countdown, wraps a zero
cursor to the step-table end, and directly fetches the preceding token. High
durations remain durations in this path. Switching from forward initialization
to reverse first fetches the current token again. A zero duration lasts 256
consumer updates. Missing cell references cause an error, including high-token
operands that are valid forward targets but exceed the cell table in reverse.
`animation::Program::trace` returns ordered steps, byte cursors, cell
offsets, consumer ticks, boundary flags and a repeat index or a stop.
The US code scan found no direct reverse caller. A reverse trace that
would fetch an undeclared cell fails at that lookup.

The `resident` module binds the recognized type-0 `0x800d3800` table variant to
the original base initialization at `0x8014ebb8` and program selection at
`0x8014d878`. It also recognizes the exact original shared BATTLE/BOSS metadata
loaded at `0x800f0800` when its qualified archive contains the matching common
battle code. The code at `emi/battle/battle/03@0x801e6c84` skips its callback
when byte `0x801462e0` equals 5. Otherwise it sets the active base to
`0x800f0800`, calls the selected callback, and writes constant `0x800d3800`
after return. Group 0 draws hit effects, group 1 uses the interface strip,
and group 2 uses the dragon sheet. The selected routine, live palette row
and order of the uploads determine which source reaches the screen.

The two confirmation symbols in group 2 use selectors 18 and 19.
The menu initializes the first frame and draws it without ticking the
sequence. The unused second operand would exceed the cell table.
The bank exposes the first cell and preserves both step pairs. A request
to play either selector as an animation returns an error.

A 32-bit relative group table leads to 16-bit relative program
tables. Each table's first offset delimits its entries. References may be
repeated or out of order. Each program and its cells must fit before the
next distinct program address, within its group and payload. The parser bounds
sources at 1 MiB, group indices and total program indices at 65,536, and each
group's program indices at 256. An out-of-range normal operand must resolve
through an in-program lookup to a zero count in the declared offset table.
One further effect layout has a checked metadata hash, a program at bytes
132..688, a lookup at 190 and a zero count at 422. Parsed programs expose
these read-only aliases as `metadata_cells`. The declared cell count stays
fixed. The setup call at `0x8014c6fc` precedes the zero-part branch, so a zero-part cell does not
establish an invisible frame or absence of GPU effects. Cell records follow the
count byte at `0x8014c6f8` and the
five-byte stride at `0x8014c700`. Their size codes use the original dimension
table at `0x8017f53c`. Records must fit before the next distinct cell address or
the program end. Eligible relative selectors, step pairs and cell records are editable. A valid program or an edited record does not establish its use or
appearance.
Unresolved logical resources, categories, dependencies and inverse formats
block full support.


## Logical bank records

`query INDEX --records` selects logical records, including field placements,
sprite bindings, terrain and object primitives, encounters, effect calls,
glyphs, screen regions and save-icon frames.
The default query reports physical files and EMI entries. Both scopes support the
same filters. [Catalog records](docs/catalog.md) explains identities, byte
coordinates, structural references and coverage units.
