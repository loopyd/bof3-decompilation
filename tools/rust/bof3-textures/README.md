# BOF3 textures

`bof3-textures` finds, edits and repacks graphics from the original US
PlayStation release of Breath of Fire III (`SLUS_004.22`). Start with
[Find and edit graphics](docs/graphics.md) for characters, terrain, effects,
screens, menus and save icons. Follow the dependencies to see which other
consumers share a texture, palette or animation.

Choose a workflow for the edit.

- Use an [image and companion](docs/targets.md) for a single texture or
  [animation](docs/animation.md). Keep the companion private. It contains
  each complete original file needed to repack the image.
- Use a [directory package](#edit-packages) to edit several resources,
  change a palette or adjust a game record. Start with a single EMI or
  the US executable for a local edit. Use a full disc extraction for
  cross-archive queries and strict coverage.

Both workflows preserve file and entry sizes. An unchanged export rebuilds
every original byte. Publish edits to a new destination.

## Find a resource

From the full checkout, list the supported categories and inspect one original US archive.

```sh
bin/harness textures build
bin/harness textures categories --json
mkdir -p out/textures
bin/harness textures index out/extracted/BIN/WORLD00/AREA001.EMI --output out/textures/area001.json
bin/harness textures query out/textures/area001.json --records --json
```

Check the source, entry and consumer links before editing a shared asset. Use [AREA objects](../bof3-objects/README.md) for mesh selectors, linked placement records and per-corner UV edits. The [graphics guide](docs/graphics.md) covers image and palette edits.

## Build

The workspace uses Rust 2024 and requires Rust 1.98 or later. The commands
below use the pinned 1.98.1 toolchain and the locked dependencies in your
Cargo cache. Run them at the repository root or the root of the extracted
source package.

```sh
cargo +1.98.1 build --workspace --offline --locked --release \
	--manifest-path tools/rust/bof3-textures/Cargo.toml --target-dir build/tools/rust/bof3-textures
build/tools/rust/bof3-textures/release/bof3-textures --help
```

Cargo writes the workspace products to `build/tools/rust/bof3-textures/release/`.
To build one package, replace `--workspace` with `-p PACKAGE`.

| Package | Product | Usage |
| --- | --- | --- |
| `bof3-geometry` | `libbof3_geometry.rlib` | Shared mesh, quad and placement layouts used by the texture and object libraries. |
| `bof3-textures` | `libbof3_textures.rlib` | Import `bof3_textures` in a [Rust client](docs/targets.md). |
| `bof3-textures-capi` | `libbof3textures.a` | Link [C or C++ on Linux x86-64](crates/bof3-textures-capi/README.md) with the matching [bof3textures.h](crates/bof3-textures-capi/include/bof3textures.h). |
| `bof3-textures-cli` | `bof3-geometry` | `libbof3_geometry.rlib` | Shared mesh, quad and placement layouts used by the texture and object libraries. |
| `bof3-textures` | Run the commands below. |

For Cargo clients, point the `bof3-textures` dependency at
[`crates/bof3-textures`](crates/bof3-textures/Cargo.toml). Use `targets` for
buffer operations, `catalog` for queries, `ranges` for stored byte roles,
`interchange` for directory packages and `verification` for reports.
`codecs` exposes index and color conversions. The game-specific readers
are private. Only the CLI depends on `clap`.

The Rust and C buffer workflows process PNG and APNG in memory. Publishing
a directory requires GNU `mv` with `--no-copy` and `--no-clobber`. Creating
a source ZIP requires `zip` and `unzip`.

## Repository commands

In the checkout, `bin/harness` builds the workspace offline and forwards
texture arguments to the CLI. Setup builds all products. Doctor checks the
products, source freshness, header, toolchain and ZIP tools without building
or installing anything.

```sh
printf '%s\n' '[{"setup":{"component":"textures"}}]' | bin/harness
printf '%s\n' '[{"doctor":{"component":"textures"}}]' | bin/harness
printf '%s\n' '[{"textures categories":{"arguments":["--json"]}}]' | bin/harness
```

Read each response's `exit_code` and `stderr`. Texture commands return
their JSON report in `stdout`. The standalone CLI works without the harness.

## Source package

Create a source ZIP with installed `zip` and `unzip`.

```sh
mkdir -p out/textures
build/tools/rust/bof3-textures/release/bof3-textures package out/textures/bof3-textures-source.zip
```

Choose a new path. The ZIP contains the texture workspace, the EMI crate,
lockfiles, the MIT license, US qualification data, guides, header, examples
and interface tests. Links to the audio and text manuals and GPU probes
require the full checkout. The ZIP excludes game media, image pairs and
build outputs. By default, `package` reads the checkout used to build the
CLI. Use `--source-root REPOSITORY_ROOT` to select another checkout.

Extract the archive, then use the build command above from its `bof3-textures`
directory. The build requires the declared Rust toolchain and the locked Cargo
dependencies. Offline builds require those dependencies in the local Cargo cache.
The package does not vendor them or install tools.

## Inputs and commands

Use the [US qualification manifest](../../../config/original-us-disc.json).
For a complete tree, extract the disc with the repository media tool. XA files
must contain 2,336 bytes for every 2,048-byte logical sector. Extract again
if the STR files are truncated. Tree qualification checks the original paths,
sizes and hashes. It skips generated entry directories beside their original
EMIs and root XML, WAV and `license_data.dat` files. It rejects other extra
files and symlinks and limits traversal to 65,536 entries.

```sh
bin/harness media disc extract -i 'inputs/external/Breath of Fire III (USA).cue' -o out/original-us
```

From the repository root, set `root` to the extracted tree. Keep it available
when querying the index. Create the output parent first and choose new paths
outside the inputs for the index, package and packed tree.

```sh
tex=build/tools/rust/bof3-textures/release/bof3-textures
root=out/original-us
mkdir -p out/textures
"$tex" categories --json
"$tex" index "$root" --output out/textures/index.json
"$tex" query out/textures/index.json --category font --source FIRST.EMI --json
"$tex" query out/textures/index.json --records --kind sprite-definition --json
"$tex" coverage "$root" --strict --json > out/textures/coverage.json
"$tex" verify "$root" --json > out/textures/verification.json
```

To check an edit across the full corpus, unpack once, change the relevant
views in the package and run the following pack and verification commands.

```sh
"$tex" unpack "$root" --output out/textures/edit
# Edit the views listed in out/textures/edit/manifest.json.
"$tex" pack out/textures/edit --output out/textures/modified --json > out/textures/pack.json
"$tex" verify out/textures/modified --package out/textures/edit --json > out/textures/edited.json
```

For a smaller package, supply the path of an original EMI or `SLUS_004.22`.
Use `--source` with its original relative path when several locations contain
identical bytes. The [reopen guide](docs/reopen-edits.md) continues this example.

```sh
"$tex" unpack "$root/BIN/BATTLE/BATL_DRA.EMI" --source BIN/BATTLE/BATL_DRA.EMI --output out/textures/dragon-upload
```

The CLI writes JSON reports and query results to standard output and errors
to standard error. Exit 0 means the requested operation succeeded. Exit 1
means strict coverage or verification is incomplete. Exit 2 indicates invalid
input or an operation failure. A single-file verification returns 1 even if
all selected bytes match. Inspect `byte_checks_passed` and the individual
properties before using a local result.

## Edit one image

For a PNG, select a classified target by ID or by logical path and exact
file extent. Use `--context` to select among images, depths or palettes.
This example selects image 0 and palette 0 of root 0 in BPLD012 entry 7.
Choose a new file for the context and new directories for both outputs.

```sh
printf '%s\n' '{"root":0,"image":0,"palette":0}' > out/textures/sprite-context.json
"$tex" unpack "$root/BIN/BPLCHAR/BPLD012.EMI" \
	--target 'SLUS_004.22:BIN/BPLCHAR/BPLD012.EMI#entry-007' \
	--image png --context out/textures/sprite-context.json --output out/textures/sprite
```

Edit `texture.png` and keep its `.bof3tex` companion unchanged. During
`pack`, `--image` takes the edited file path. The tool checks all bytes of
each reconstructed archive before publishing. The report covers the
selected target and its required files.

```sh
"$tex" pack out/textures/sprite/texture.bof3tex \
	--image out/textures/sprite/texture.png --output out/textures/sprite-packed --json
```

For [compressed party images](docs/targets.md#use-the-party-palettes),
supply the physical party order when an index can read another actor's
palette. The companion preserves bytes outside the selected sprite parts.

For an APNG, the context also selects a program and its draw state. The
following harness commands use the [three-frame example](docs/animation.md)
with a disc extracted at `out/extracted`. Run the second command after the
first succeeds.

```sh
printf '%s\n' '[{"textures unpack":{"arguments":[
	"out/extracted/BIN/BPLCHAR/BPLD012.EMI",
	"--target","SLUS_004.22:BIN/BPLCHAR/BPLD012.EMI#entry-007",
	"--image","apng",
	"--context","tools/rust/bof3-textures/docs/animation-context.json",
	"--output","out/textures/harness-animation"
]}}]' | bin/harness

printf '%s\n' '[{"textures pack":{"arguments":[
	"out/textures/harness-animation/texture.bof3tex",
	"--image","out/textures/harness-animation/texture.apng",
	"--output","out/textures/harness-packed","--json"
]}}]' | bin/harness
```

See [target selection and repacking](docs/targets.md) for location arguments,
context fields, supported edits and the Rust example.

## Qualified byte ranges

```sh
"$tex" ranges "$root/BIN/ETC/GAME.EMI" --json
"$tex" ranges --stdin --json < "$root/SLUS_004.22"
"$tex" ranges --identity --json
```

`bof3.texture-ranges/v1` reports reviewed graphics fields in original EMI
payloads and the US executable. Each response binds physical stored ranges to
source and payload hashes, entry descriptors, evidence and the owner's
interpretation. `--identity` reports that interpretation without reading input.
Unknown inputs return `source: null`. Unresolved bytes stay unclassified.
See [byte ranges](docs/byte-ranges.md) for coordinates, qualification and limits.

## Catalog

In `bof3.textures-index/v18`, each physical resource ID combines the release,
original path and slot or file locator. `query` selects physical resources by
default. Add `--records` to query logical views such as cells, placements,
selectors and draw commands. A record's `parent` names its source. Use its
coordinate space and source hash when interpreting offsets in decoded banks.

Query supports `--category`, `--source`, `--asset`, `--storage`, `--kind`,
`--palette`, `--animation`, `--dependency`, and `--evidence`. Source matching uses
substrings. Other filters match exact identifiers. Filters combine with AND.
Resources remain in original-file and slot order. Empty results do not prove
that a category is absent from the game.

Each dependency names a target, reason and evidence status. Several branches
can refer to the same target. Read each condition, including the paths that
skip a transfer, retain a previous value or submit no draw. The target's
`uses` includes direct and indirect users. A verified conditional branch
does not imply that a particular save or scene selects it.

See [Catalog records](docs/catalog.md) for bindings and
[Graphics source paths](docs/source-paths.md) for the load order and codecs.
Query checks the inventory, source content, interpretation and graph against
the originals. The interpretation includes the US manifest, EMI reader,
classification rules, codecs and reconstruction logic. CLI formatting
changes alone leave it intact.

Keep your original files and the build that created each
edit. Before upgrading, use that build to pack and verify pending edits.
If the current build reports a stale interpretation, rebuild the index and
export a fresh package or image pair from the original files. Reapply your
edits to the new views and verify the result. Never copy an interpretation
hash into an older manifest or companion.

## Edit packages

Open `manifest.json` in the exported package. Find the resource ID in
`exports` and use the paths listed there. Directory numbers are package
ordinals. They can differ from the original EMI slots. Keep the manifest,
snapshots, schema names, record order, offsets and allocations intact.
The `bof3.textures-package/v19` manifest binds the catalog to the original
snapshots and the baseline for the current edit.

| Edit | Package view | Guide |
| --- | --- | --- |
| Upload words or indices | `words.json`, `indices-4.png`, `indices-8.png`, `colors-16.png` | [Shared glyph](docs/glyph-edit.md) |
| Palette bank | `words.json` | [Opening-scene palette](docs/palette-edit.md) |
| Sprite planes, palettes and programs | `root-N/image-N.png`, `sprite.json` | [Compressed sprite](docs/bank-image-edit.md) |
| Displayed Whelp colors | `display-palette.json` | [Battle and effects](docs/graphics.md#battle-and-effects) |
| Image and program pairs, mirroring | `selections.json` | [Sprite selection](docs/selection.md) |
| Resident groups, steps and cells | `animation.json` | [Resident banks](docs/selection.md#resident-banks) |
| Local draw state | `definitions.json` | [Resident programs](docs/source-paths.md#resident-programs-and-draw-state-tables) |
| Surfaces, coordinates, tints and transfers | `surface.json` | [Terrain and objects](docs/terrain-edit.md) |
| Actor, effect, screen and interface fields | `graphics.json` | [Find and edit graphics](docs/graphics.md) |
| Save palette and three ordered frames | `words.json`, `save-frame-N.png` | [Save icons](docs/graphics.md#system-screens-and-save-icons) |

### Words and indexed images

Use unsigned 16-bit words. Preserve the word count. In indexed PNGs,
keep the original dimensions and palette order. A 4-bit upload accepts
indices 0–15, an 8-bit upload 0–255. Keep holes in the grid zero. Diagnostic
grayscale shows index values. Use the draw's palette and texture depth to
interpret those values. A read-only `preview-N.png` uses the baseline atlas
and the palette resource, depth and first word listed in `previews`.
Reopen the packed output to refresh these previews.

`colors-16.png` stores each VRAM word as one 8-bit RGBA pixel. RGB uses
exact 5-bit expansion, `(value << 3) | (value >> 2)`. Alpha encodes the
source word. It is 0 for zero, 128 with STP set and 255 for other nonzero
words. STP black stays distinct from zero. Packing rejects rounded RGB,
other alpha values, nonblack pixels at alpha 0 and black at alpha 255.
The draw mode and background determine how the game blends colors.

Each save-icon source has a 16-word palette and three 16×16 index planes.
Keep the original PNG palette when changing indices. Change the colors
in `words.json`. SHOP entry 8 and START entry 9 are separate copies.

### Banks and records

`sprite.json` uses `bof3.sprite-bank/v1`. Edit each palette's 32 words,
existing step pairs and cell parts. Each image PNG is twice the record's
VRAM word width and carries one decoded byte per pixel. Mode 1 accepts
0–31. Mode 2 and raw images accept 0–255. Both compression layers must fit
the original consumed spans. Preserve descriptors and use
`selections.json` for the qualified triples. Other selection bytes stay
fixed. The bank's `raw.bin` and any `decoded.bin` are read-only.

A recognized resident animation bank has an editable `animation.json` document
with schema `bof3.resident-animation/v5`.
A `decoded` program has editable step pairs. In each group keep slot zero
fixed. Reorder other `programs` entries only among sequences with equal
step counts. Preserve every original offset and its multiplicity. The two
`menu-symbol` confirmation selectors can trade positions. Edit their
cells and preserve the unused pairs. See [resident selection](docs/selection.md#resident-banks)
for the selector and playback rules.

For decoded programs, edit `duration` and `operand` values from 0 to 255.
Preserve all offsets, ends, group counts, program counts and step counts.
Durations below 128 select cells. Higher values select a forward step
target. Preserve each step's frame or control role and keep all references
valid. Programs that read zero-part cells through metadata keep the
aliased step pairs, lookup words and count bytes fixed.

The document's `cells` list contains one entry per payload offset. Keep its order,
`offset`, `end`, and part count. Each part contains a `size_code` from 0 to 15,
`horizontal_flip`, signed `x` and `y` anchors from -128 to 127, and unsigned `u`
and `v` from 0 to 255. Width is `8 * (1 + (size_code & 3))`. Height is
`8 * (1 + (size_code >> 2))`. Keep `opaque_flags` unchanged. It preserves bits
4 through 6 of the original record. `horizontal_flip` stores bit 7, whose effect
also depends on the entity's flags and drawing path. V also depends on the
entity's V offset. The consumer determines the page and CLUT.

Qualified type-0 sprite-definition tables at `0x800E3800` export
`definitions.json` with schema `bof3.sprite-definitions/v1`. The first header
byte counts eight-byte records beginning at payload offset 4. Each record retains
its little-endian `id`, `clut_selector`, reserved byte, `page`, `v_base`,
`indexed_8bit` byte and `group`. The original lookup at `0x8014DD3C` selects the
first matching ID. Edit only `clut_selector`, `page`, `v_base` and
`indexed_8bit`, each from 0 to 255. A nonzero depth byte selects the 8-bit
branch. Keep IDs, groups, offsets, counts, the three zero header bytes and
record byte 3 unchanged. The table's `raw.bin` is read-only.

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

`graphics.json` uses `bof3.graphics/v7`. Edit the exposed arrays, preserving
record counts and locators. Check the constraints on each selection.
A placement, its geometry, its loaded texture and the final palette can all
live in different entries. Follow the [field](docs/graphics.md#field-world-and-terrain),
[battle](docs/graphics.md#battle-and-effects) or
[interface](docs/graphics.md#fonts-interface-portraits-and-minigames) guide.

### Shared edits and output

Overlapping changes must agree. Word views request complete words and index
views combine at byte boundaries. Changed aliases of a palette, program,
cell or sprite image must agree on the complete record. Unchanged aliases
leave edits intact. Packing reports conflicts before publishing the output.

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
recognized external owner for every affected dependency. Reopened packages
report all changes relative to the qualified original.

Prefer the listed views. Direct `raw.bin` edits are limited to upload words,
palette banks, resident programs and cells, and the save-icon image ranges.
They obey the same field and alias checks as the structured views. Preserve
the raw bytes for sprites, area surfaces, definition tables, `graphics.json`
resources and fixed or delegated sources.

Use `frame EDIT_PACKAGE --asset RESOURCE_ID --context CONTEXT.json --output NEW_DIRECTORY`
to preview a selected sprite-bank or resident cell after validated package edits. It
publishes `frame.png` and a source-bound `frame.json` report without changing the
package. Supply the entity bytes, selected records, draw commands and part order
explicitly. Sprite banks need upload coordinates. Resident cells use separate
raw texture and palette resource IDs with qualified upload descriptors.
See [Frame command](docs/composition.md#frame-command)
for the context fields and limits. Edit the package's source views to
change the frame.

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

A damaged header or altered gap fails preservation even if every edited
image decodes correctly. Check `structure`, `dependencies`, `decode`,
`unchanged_reconstruction`, `edited_reconstruction`, `unrelated_bytes`
and `byte_checks_passed` individually. Only a comparison against a package
with edits can verify edited reconstruction.

Coverage schema `bof3.textures-coverage/v6` lists sorted IDs and counts under
`categories[].physical_resources` and `categories[].logical_records`. Look up
their extents, hashes and evidence in `physical.ranges` and `logical.ranges`.
Compare `physical.inventoried_bytes` with `physical.bytes` for the selected
scope. The [counting rules](docs/catalog.md#coverage) include headers, gaps and
padding and count shared data once. Only a corpus run can establish coverage of
all `physical.qualified_corpus_bytes`.

`unresolved_dependencies` groups outstanding edges by kind, status, target and
reason. A capture alone cannot establish a source binding. Historical
`runtime` observations include archive hashes and consumer conditions.
Missing observations do not affect byte counts, strict coverage, full support
or exit status. The commands run without an emulator. `visual_review` in a
verification report stays `not-run`. Record visual findings separately.
Regenerate older indexes and packages with the current executable.

The texture tool preserves qualified text and audio containers byte for byte.
Use the [text](../bof3-text/docs/README.md) and [audio](../bof3-audio/README.md)
tools for those edits. The video in `LOGO/CAPCOM30.STR` belongs to the
media workflow. Its XA audio and the three `BIN` XA streams belong to the
audio tool. See [XA and video sectors](docs/catalog.md#xa-and-video-sectors)
for the sector checks and ownership boundaries.

Each original file and each companion can contain up to 128 MiB. A still
image or an animation canvas can contain up to 1,048,576 pixels. See the
[animation limits](docs/animation.md#representable-changes) for frame and
total pixel limits. The tool rejects malformed images, changed snapshots,
invalid extents, escaped paths, missing members and existing destinations.
