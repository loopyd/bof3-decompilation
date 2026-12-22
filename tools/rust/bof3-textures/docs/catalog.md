# Catalog records

The index schema is `bof3.textures-index/v18`. Its `resources` array contains
original files and EMI entries. Its `records` array addresses logical views
inside those sources. Use [Find and edit graphics](graphics.md) for category
and dependency queries. The `binding.kind` field on a record with a binding
identifies the interpretation of its fields.

Follow `dependencies` from the consumer to the source. Multiple edges to one
target can encode different conditions. Check each `reason` for the selected
branch, including paths that retain a previous value or skip the draw.
The source's sorted `uses` includes the distinct IDs that reference it, except
self-references. It also retains indirect uses and descriptions. A use through
a group applies to the group as a whole. The caller's selectors determine
which programs run. Each record's `parent` separately identifies its container.

The only external targets are the text owner of a text bank, the audio owner
of an XA or mixed stream and the video owner of a mixed stream. The catalog
checks each owner against the resource kind and the owner's path.

## AREA object records

For one qualified archive, `bof3_textures::catalog::area_object_records` returns placement, mesh and quad records. A successful empty result means the reader found no supported records. `Record::area_mesh_selector()` returns the local selector only for a mesh. Retain the source identity, entry and record ID when following that selector across archives.

Use `codecs::area_sample` with the image and palette upload arguments, their payloads, a CLUT word and a UV pair. The result identifies the original texture byte, nibble, four-bit index, palette byte and color word. `codecs::area_page` requires a complete page. It returns 65,536 unpacked indices and 512 bytes of little-endian palette data. Missing data returns `None`.

These values describe initial uploads. The active palette and visible placements depend on runtime state. The [object guide](../../bof3-objects/README.md#inspect-source-texels) explains how to change a quad binding while preserving uploaded bytes.

## Disc transfers

In a full US tree, each EMI entry has a `transfer` with the SLUS disc slot,
archive LBA, first payload sector, sector count, handler and destination.
Sector numbers are absolute. The archive header occupies the first sector.
The entry order follows the descriptor table. An individual EMI lacks the
executable tables, so its transfer remains unbound.

Type 0 copies whole words. Type 1 expands 1 KiB input blocks into RAM. Type 3
queues 32 by 32 word chunks in order. The `upload` field identifies skipped
positions, which keep their previous VRAM words. Audio destinations list the
three layouts in selector order where applicable. With flag `0x20` the loader
stops at the first type below 6. Only entries marked `admitted_with_flag_20`
precede that stop. Status 3 requires a completed read and an empty queue.
A failed request cannot establish the contents of a completed bank.

The `overwrites` array on a VRAM destination identifies the preceding entry
and chunk at each replaced position in the archive. Absence of a preceding
entry means the incoming value depends on earlier loads.

## Embedded area tables

In a full US index, follow `area-directory-pointer` in SLUS to
`area-directory` in the selected AREA overlay. Each pointer selects
one 68-byte directory relative to load address 0x801f2c00. The first
twelve offsets and the four after the control bytes are relative to the
overlay. Null means the slot has no local target. The object table can
start at the directory itself when its length is zero.

The first offset of the embedded AREA directory selects the initializer.
The `command-lengths` dependency points
to GAME entry 0, where the high nibble of each ordinary command selects
its byte length. Codes 0xf0 and above have their own control flow.
Preserve these tables when editing actor and object selections.

## Resident programs

Trace completed RAM transfers by address. A single source owns a requested
range only when its last write covers that whole range.
The initial program pointer is `0x800D3800` and the AREA definition pointer
is `0x800E3804`. Each overlay's `callbacks` records the install, indirect
call and reset instructions. An installed callback can switch the program
pointer. Its reset selects `0x800D3800`, even after a nested switch.
A skipped callback leaves the current pointer intact.

Entity byte `+0x24` bit 0 selects the stream path when set. Otherwise
`0x8014D878` reads the active resident bank, halfword group `+0x2C` and
program byte `+0x4B`. The bank at a given address depends on the most
recent completed load. A bank without a local callback can reside in RAM
without being selected by its overlay.

## Actors and selection tables

Query `--records --kind animation-selection` to see the qualified field,
naming and battle slots. Each triple selects an image, a program and a raw
mirror flag. The tool checks references against the selected root. The
`selector-domain` dependency describes the conditions at the caller.
[Selection rules](selection.md) explain which slots each family exports
in `selections.json`. Edit the mirror flag or select an existing image and program pair.

The captured original `BIN/PLCHAR/PL27A.EMI#3` root `2`, selector `5` remains
separately identified by its incoming-context evidence. Its triple at decoded
offset `310043` selects image `0`, program `1` and a raw mirror flag. Image-skip
was clear at that checkpoint. The checkpoint precedes the root load and does not
establish retired reads or stores, uploads, other observed slots or rendered
appearance. Other exported slots use an image-enabled structural view without
claiming that entity state was observed.

Qualified three-root `PL` banks and their records have category
`field-character`. The parent's `stream_request.party_records` lists each
`root`, `selector_id`, `record_index`, `default_name` and `visual_variant`.
The EXE table at `0x80181B10` maps IDs 0 through 10 to records
`[0,1,2,3,4,5,6,0,1,0,7]`. Their five-byte defaults are Ryu, Nina, Garr,
Teepo, Rei, Momo, Peco and Whelp. The visual variant is an inference from
the source art and equal root bytes. A repeated name alone cannot establish
the age or form of a figure.

The high-bit branch at `0x8014D6F4` switches to a list of resident
actions. Each `party-action` is a four-byte executable record with a
little-endian sprite ID, a program selector and a mirror byte.
`party_slots` lists candidate [hint, root] pairs from `0x80181B34`.
Entity flag `0x02` can reuse the saved identifier at offset `0x64`.
The pointer table at `0x80181C7C` selects the list. The low seven bits
of the command index its rows. Table spans delimit the records in the
catalog. They do not prove which commands the original caller can send.
An all-zero row still searches for ID zero. AREA125 has that ID. A failed
lookup keeps the actor's previous group, page and palette.

GAME entry 0 routine `0x801C1400` calls the root initializer with an identifier,
read from `0x80144F5A + 3*row + slot`. Mode 6 reuses actors, other modes
clear the three slots. A zero enable word skips setup. For an enabled
slot, GAME reloads the identifier and copies the mapped `0xA4`-byte mutable record
from `0x80144968` to entity offset `0x74`. Combining the identifier reads
requires stable table bytes and saved-register preservation across the call.
The START entry 8 and STATUS entry 0 initializer at `0x801D15C0` copies default
records 0 through 6 at stride `0xA4` from `0x801EB514`. Its separate final copy
uses default record 7 at `0x801EB990` and the destination selector at executable
address `0x80181B1A`.

Query `--category field-character --dependency party-record` for these banks,
or add `--records` for their stored images, palettes, programs and cells.
Record edges refer to their physical parent. Follow the parent's GAME,
EXE and default-name dependencies in the full index. A single archive can
omit those sources. The field consumer establishes a conditional association.
Use `battle_request` for BPLCHAR loads. Use `area-actor`, `encounter-formation` and
`encounter-figure` for local actors, formation rows and battle templates.
A `boss-call` records a reachable mode choice. Multiple choices can share
one call address. `boss-mode` identifies the AREA, formation, request slot
and overlay setup routine. See [encounter selection](source-paths.md#encounter-selection).

Each `sprite-definition-table` resource has `sprite_definitions` metadata with
`definitions` and `tail_bytes` counts. Its storage is
`us-counted-sprite-definitions`. The byte count precedes the records in a
four-byte header; only its first byte is interpreted. Each record retains its
entry-payload offset and ID, CLUT selector, opaque byte, page, V base, depth byte
and group. The original `SLUS_004.22@0x8014DD3C` lookup selects the first matching
ID. Duplicate IDs remain distinct ordered records. `first_match` marks the
record the normal lookup can select. `reset_clut` assumes reset flags.

To check duplicate IDs, query `--records --kind sprite-definition --source AREA009`.
In entry 3, ID 27 occurs at byte offsets 92 and 108. The reader compares the
low 16 bits of the requested ID against rows at `base + 8 * index` in order.
The first match copies row bytes 4, 5, 2 and 6 to entity offsets 0x25 through
0x28, then widens byte 7 to the halfword at 0x2C. The two columns indexed
by ID at `0x80181484` supply the word at 0x70 and the byte at 0x2B.
Success returns zero. An empty table or a miss returns one without these writes.

The original initializer at `0x8014EBB8` stores definition base `0x800E3804` and
resident base `0x800D3800`. The page origin, V base and palette start resolve
to local uploads when their ranges contain those coordinates. Later writes,
page corrections and actor state can change the draw. The raw ID, group and
opaque byte are immutable.

A `sprite-lookup` record identifies the instruction that sets the ID or
the eight-byte attachment row in AREA198. The `call` field identifies
the call to `0x8014DD3C`. An immediate may occupy a delay slot. Follow
`rows` for input values, program offsets and optional mirror flags.
The offset points to the selector byte within the entry. The branch at
`0x8019DFEC` uses the list at `0x801C818C` to choose ID 530 or 27.
In a complete index, `no_match` lists the AREA tables in the branch
domain where the search would leave draw fields unchanged. It does
not assert that the caller runs in every listed area.

An `area-controller` has a primary handler and can have a secondary or
regional callback. In the complete index, `controller-dispatch` identifies
the GAME table and `controller-code` identifies the archive supplying the
entry address. Under `calls`, each `tables` item gives the indirect jump
site, entry-relative table offset and ordered targets. Each `external`
item gives a direct call or jump site and its destination outside the
local code walk. Conditional branches contribute both paths. The
dispatcher can skip the operation if a guard fails or no slot is free.
A verified code link alone establishes neither packet submission nor
the last writer of a sampled pixel.

For a supported resident definition, `artwork_sha256` compares the
original group bytes, index mode, index plane of each part and the
referenced palette words under reset flags. The comparison uses the
8-bit area sheet starting at VRAM word (448, 0) and colors staged at
(0, 496). Wrapping rectangles and out-of-range colors have no such
comparison. The hash does not describe a rendered frame.

The full index can identify a role from a matching first-choice sprite
ID and artwork in another area. Check the cited request in `evidence`.
The `local-draw` dependency identifies the first-match rule for that
area. A matching script or entity request is still required. Later rows
with the same ID stay stored. Editing one copy leaves the others intact.

`resident-group` records contain only the group's 16-bit relative
program-offset table. Repeated group pointers produce one record with all
`group-slot-N` uses. Verified `animation` edges identify the program offsets.
Each program has a structural `resident-group` edge back to the table.
Check the program's `decode` field before advancing frames. A pointer alone
does not establish selector validity or execution.

A sprite definition has a `resident-group` edge when its archive
contains exactly one decoded `0x800D3800` resident source and its group byte is
in range. The target group's `uses` lists the referring definitions. The edge
requires the matching sources to be loaded, active pointers `0x800E3804` and
`0x800D3800`, stable entity state, and flag `0x24` bit zero clear. Check the
linked texture and palette against the active upload. The complete tree
checks the normal resident base and staged palette. An absent,
ambiguous or out-of-range group leaves the edge unresolved.
Definitions can share a group. The final entity byte at `0x4B` independently
selects a program, so definition order does not identify programs or directions.

## Terrain and object records

`area_surface` reports dimensions, grid size, unique selected words and
coordinate-read spans. `surface-word` records contain four entry-payload
bytes. Their placement identifies grid cells, neighbor walls and feature
references. `surface-coordinate` and `surface-coordinate-pair` identify
editable four- and eight-byte spans. Every use of the same span shares one
entry in `surface.json`. The list includes setup replacements, switch
arms, decorations and scrolling controllers. Unselected words, gaps and
tails stay unchanged.

An `object-placement` links an initializer to an `object-mesh` and its
`object-quad` records. Equal offsets share one editable quad, even across
meshes. Later movement, lighting, culling and depth order need runtime
state. See [terrain and object edits](terrain-edit.md).

The `area-attributes` payload loads at `0x80032000`. Its EMI entry number
varies. GAME at `0x801C6FD4` checks X and Y against the first two bytes of
the surface payload and returns zero outside that rectangle. It reads the
high nibble for even cells and the low nibble for odd cells in row order.
The movement checks use this grid independently of the texture selector.
The tool preserves the full 5,000 bytes, including zero padding. A type 1
load can reuse part of this RAM for decompression scratch at `0x800327A0`.

Each `area_surface.request` identifies an original 16-bit `index`, disc
`slot` and `lba` for indices 0 through 199. GAME requests the new slot
`(s0 & 0xFFFF) + 683` when the index differs from the saved halfword at
`0x80143F00` and the state byte at `0x80143BB0` is 5. Otherwise it skips
both the request and the copy. Query `--dependency area-request`,
`--dependency area-slot-lba` or `--dependency area-palette-stage` to inspect
the matching GAME and SLUS consumers.

After status 3, `SLUS_004.22@0x8014E284` clears source rows 28 through 31,
then copies 32 rows of 512 bytes from `0x80033800` to `0x80037800`.
On the full tree, `staged_rows` lists the normal copy in row order. Each
`entry` gives the local EMI entry number and byte offset. An `incoming` row
keeps the previous contents of the source buffer. A `clear` row contains
zeroes. With flag `0x20`, all first 28 rows remain incoming. A request that
has yet to complete leaves the copy pending. Missing consumers leave these
bindings unresolved. Palette animation and subsequent VRAM writes affect
the colors used at draw time.

The original `SLUS_004.22@0x80154294` consumer selects a word at
`grid + align_up(2 * width * height, 4) + 4 * cell_id`, where
`grid = 0x80104000 + 4 * u16[0x80104002]`. The selected word reaches the coordinate
consumer at `0x80155560`. In the full catalog, `texture-source` and
`palette` point to the physical owners after the normal upload. Queries
on one archive leave those dependencies conditional because the request
and staging code reside in other files.

The palette stage holds base colors, an active copy and a dirty flag.
Setup applies writes and palette refreshes in table order. Trace the
exact palette ticks, texture moves and space consumed by camera-visible
gradient packets. A packet must leave at least one free byte. A dirty
upload takes the staged colors. A bypassed load keeps the preceding contents.

The battle fade applies a signed change to nonzero channels in rows 3
through 14 and then refreshes palette copies if the gate is open.
Channels stay in 1 through 31. Zero channels and STP survive. The AREA148
toggle darkens rows 10 through 12 when set and restores rows 10 and 11
when cleared. Entity STP writes skip the first color in the selected bank.

For the coordinate reader, let `s` be bits 28 and 29 of the surface word.
Bits 8 through 11 select the read below. Header offsets are relative to the
start of the AREA surface payload. Each header halfword counts four-byte words.

| Condition | Header offset | Byte offset from selected table | Coordinates |
| --- | --- | --- | --- |
| Bits 8 through 11 clear | None | None | Bits 0 through 3 give the U tile and bits 4 through 7 the V tile. Multiply each by 16. |
| Bit 11 clear, any of bits 8 through 10 set | `4 + 4 * s` | `4 * (word & 255)` | Bytes 3 and 2 give U and V. Add bytes 1 and 0 for the opposite corner. |
| Bit 11 set | `6 + 4 * s` | `8 * (word & 2047)` | Read UV pairs at byte indices (3,2), (1,0), (7,6), (5,4). |

Bit 15 controls semi-transparency. Apply the permutations for bits 18,
16 and 17 in that order. The packet stores the low byte of each component.
Bit 31 selects 4-bit indices when
set and 8-bit indices when clear. GPU types 1 and 2 use the alternate page
encoding. The reader writes one 40-byte packet per requested copy and skips
packet writes for a nonpositive count.

One original `BIN/WORLD00/AREA024.EMI#13` surface word at payload offset 58300,
grid record 563, has separate `texture-source` and `palette` edges.
Query it with `--records --source AREA024 --kind surface-word --dependency
texture-source`. Entries 7 and 8 list the record in their `uses` fields.
The original word `0x5380007a` produces page `0x0097`, CLUT `0x7980` and UVs
`(160,112), (175,112), (160,127), (175,127)` at the immediate return boundary.
Recorded CPU writes connect the constructed fields to the main-loop DrawOTag
entry. The subsequent native GPU payload matches the submitted bytes in the same
execution. A zero texture-window command precedes the packet. The RAM recording
ends at the DrawOTag entry, so later RAM writes remain unobserved. The packet's
vertices lie above the captured draw area. Actual sampling remains unresolved.

All declared entry 7 upload bytes match serialized VRAM. The nominal UV region
lies in chunk 54, and the selected CLUT row matches entry 8 words 768 through
1023. Other palette rows can differ after staging. Keep the transfer
sequence and phase with any comparison of those rows.

The surface word at payload offset 58940, grid record 723, selects the
same uploads. Its original word `0x13800095` reaches
the constructor with the complete metadata entry present in RAM. Recorded writes
connect its page `0x0097`, CLUT `0x7980` and UVs `(80,144), (95,144), (80,159),
(95,159)` to the matching GPU payload. Its encoded vertices lie inside the known
draw area with zero draw offset and texture window. Final serialized VRAM matches
all entry 7 upload bytes, including the nominal UV region in chunk 69, and entry
8's selected CLUT row. Final residency alone does not establish earlier texture
or palette reads, upload history or a unique source producer.

A combined edit replaces the 16x16 index patch with index 179 and entry 8 word
947 with `0x7c1f`. Independent original and edited media boots with the same
opening input schedule show a magenta surface patch in the opening mine. The
complete metadata entry and known packet remain equal in both final RAM captures.
This comparison does not trace the later GPU consumption or isolate the texel
and palette changes' contributions. See the [terrain edit guide](terrain-edit.md)
for the combined edit.

Resident metadata counts unique offsets per physical resource in
`decoded_programs`, `menu_symbols` and `unresolved_programs`.
For `menu-symbol-verified`, the consumer reads the first cell without
advancing the program. Edit its geometry through the cell document. Swap the
two selectors as a pair or keep them in place. Preserve both steps.

An unresolved span has `decode: unresolved-program` and
`pack: preservation-only`. Inspect its `animation-reference` reason before
editing neighboring data. An unresolved program or `shared-program-impact`
dependency blocks strict coverage. Coverage counts each shipped copy.

Qualified original US EMI types 6, 7, 8 and 10 have the physical kind
`audio-owned-container`, with storage `vab-header`, `vab-body`,
`audio-auxiliary-container` and `sep-sequence-container`, respectively.
Their source hashes, sizes and entry locators remain in
the catalog. The disposition requires an exact canonical source, including its
original TOC. Changed or unqualified sources are rejected.

These containers have `decode: delegated-to-audio`, `pack: preservation-only`
and `evidence_status: owner-qualified`. Textures preserves unused fields,
allocations, padding and opaque bytes. Ownership does not prove that every byte
is sound data or graphics-free. It does not establish bank pairing, loading,
runtime residency, or SFX and vocal roles. The original type-8 handler at
`0x801629F0` selects the audio slot's auxiliary destination. This establishes
ownership without identifying all auxiliary bytes as ADSR data. Archive gaps
and media streams retain separate ownership and coverage entries.

Use `query INDEX --kind audio-owned-container` to inspect these resources.
Coverage reports their container count and declared payload bytes separately;
they are not decoded graphics. Use the
[audio catalog](../../bof3-audio/README.md) for audio interpretation and supported
editing.

### XA and video sectors

Use `query INDEX --source .STR --json` or `physical.streams` in the
coverage report. Sector numbers are zero-based within each file.
Multiply by 2,336 to get a byte offset. Each track records its stride
and channel. Each SLUS cue gives the packed ID, the first sector,
the count and the drive's stop threshold. That threshold includes a
150-sector adjustment. Use the count and stride to locate audio.
S_XA00 channels 4 through 7 sit outside the US cue table.

CAPCOM30 lists the sector numbers, declared size and fill lengths for
each video frame. RGB24 display rectangles depend on two consecutive
frame numbers. The incoming frame supplies lookahead. Start and read
timeouts end the sequence without a flip.
The texture package preserves every stream byte. Use the audio owner
for XA edits and the media harness for video inspection. Sector checks
do not establish playback timing.

Use `query INDEX --records --kind animation-program` to find program records.
Omit `--records` to query physical resources. Both scopes support `--source`,
`--asset`, `--category`, `--storage`, `--kind`, `--palette`, `--animation`,
`--dependency` and `--evidence`. Source matches substrings. Other filters
require exact values. Use `--dependency source` to select records with a
physical parent or pass the parent ID to select that parent's records. The
`parent` field stores this source relationship. Dependency queries also match
edge kinds and target IDs.

`--animation ID` matches the named program and references to it.
`--palette ID` matches the palette and records or resources that refer to it.
A conditional link marks a possible draw source. Inspect its conditions and
check upload order. An unresolved CLUT without a target cannot match an ID.

Use `query INDEX --dependency glyph-layout` to locate the resident atlas in
FIRST entry 3 and its replacement in ENDKANJI entry 0. The first load follows
the boot request for slot 609. SCENA17 requests slot 608 during the ending
and waits for completion. Skipping a load retains the previous writer. Both
files have their own editable words. See [Edit a glyph](glyph-edit.md).

The `reader` field determines which bytes select a cell. Each record lists
all codes for that cell and its uncropped source offsets. The draw width
and horizontal advance are eight pixels, even on a 12-pixel grid. In the
table, division truncates toward zero, the remainder has the dividend's
sign and UV coordinates use the low eight bits.

| Reader | Byte mapping before crop | Additional controls |
| --- | --- | --- |
| Message, `0x8014F800` | For `d = byte - 48`, U = 8 × (d % 31), V = 72 + 12 × (d / 31) | `01` starts the next 12-pixel line. `05` saves the current flags and reads a replacement. `06` restores the saved flags. `07` inserts a name slot. |
| Compact, `0x8014FC90` | Same U as Message, V = 120 + 8 × (d / 31) | `01` starts the next 9-pixel line. `05`, `06` and `07` select cells. |
| Plain12, `0x8014FF0C` | Same mapping as Message | LF resets X and adds 12 to Y. |
| Plain8, `0x80150098` | For `d = byte - 32`, U = 8 × (d % 32), V = 8 × (d / 32) | LF resets X and adds 8 to Y. |

Both counted readers skip a cell for `ff` and consume the operand after
`15` as one extended symbol. Message adds 91 to the operand and uses a
21-column grid with a pitch of 12 on both axes. Compact adds 64 and uses
32 columns with a pitch of 8. Both grids start at (0, 0). The initial high
nibble selects a pair of bytes at `0x8017F580` or `0x8017F5A0`. Add the
first byte to V and Y and subtract the second from the height. High compact
selectors read through the end of the regular crop sequence into adjacent
executable data. A zero height still produces a packet. Changing the palette
keeps the crop until a new reader starts.

To trace glyph placement, check the reader, origin, flags, count, input
bytes and name buffer. Both 12-pixel readers add one to the initial Y.
Plain readers advance X even on LF, space and a leading zero. Compact
checks the initial byte and count before drawing. Message processes one
instruction first, so count zero allows 256 instructions. The reader
consumes a lookahead byte even at a count limit. Name slots start every
32 bytes at `0x801490D8`. A nested Message call shares the cursor, rereads
the crop and has its own 32-instruction count. Bound the instruction count
and reject any trace that encounters missing bytes or a cycle.

Retail readers queue page `0x2f` with a cleared texture window. Counted
readers select one of FIRST entry 8's sixteen CLUTs at row 480. Plain
readers use six selector bits. For selectors 16 through 63,
identify the last VRAM writer at X = 16 × selector plus the color index.
Without a known writer, the source color remains unresolved. Apply any staged palette
changes before sampling. BATL_END draws its messages, numbers and item
counts from the resident page. Its `results-window` links identify the
battle overlay that supplies the window primitive.

Each record ID contains its physical parent ID, coordinate space, kind and byte
offset. Equal bytes at different offsets have different IDs. Repeated table
pointers merge into one record with all table-slot uses. `parent` identifies
the physical resource, and `coordinate_source_sha256` binds the full byte array
that owns the offset. `sha256` binds the exact record bytes.

`decoded-bank` offsets address the decompressed bank, including its root table.
`file` offsets start at byte zero of the full original file, including
the executable's 2048-byte header. For SLUS, subtract `0x80096800` from
a loaded table address and add 2048 to obtain its file offset.
`entry-payload` offsets start at the original payload. Use the parent to
identify the file, original extent and hash.
Image extents include only consumed header and stream bytes. Palette extents
contain 64 bytes in sprite roots and 32 bytes in save-icon sources. Decoded program extents contain the header, steps and cell-offset table.
Unresolved program extents include the entire immutable allocation up to the next
distinct program or group boundary.
Cell extents contain the count byte and five bytes per part. Allocation tails
remain opaque.

Program and cell links describe structural references in both directions.
Where a first matching definition or a selection identifies a source, the
catalog carries candidate texture and palette links through the group,
program and cell. The active selector and upload order determine what the
game draws. The selection tail outside the exported slots remains opaque.
Save-icon frames link to the palette in their own entry. Follow
`save-header-consumer` and `card-write` from SHOP entry 8 to the save
writer. START entry 9 links to its read path. The header describes frame
order. BIOS playback timing is outside the catalog.

The `area-test` category covers the fixed IDs and map-test metadata in
MTEST and RTEST. Both the pair and label retain their original bytes under
`fixed-map-test-metadata-verified`. Each `area-test-pair` links to the ten original bytes
in its `area-test-label` and to the matching AREA dimensions. A label can
occupy all ten bytes. AREA186 stores (10, 10) with width 10. Preserve
that pair exactly. The US request paths have no display use for these
tables.

The separate [`bof3.texture-ranges/v1` protocol](byte-ranges.md) supplies reviewed
physical fields to consumers such as the text tool. Logical record extents do
not automatically qualify physical bytes. Consumers validate source, entry and
payload identities, evidence and bounds, and include the owner identity in
their retained-index fingerprints. See the [ranges commands](../README.md#qualified-byte-ranges).

## Coverage

`bof3.textures-coverage/v6` separates physical files and entries from logical
views. Each category lists sorted unique IDs in `physical_resources` and
`logical_records` with corresponding counts. Look up an ID in
`physical.ranges` or `logical.ranges` for the source extent, hash and evidence.
Query the index for dependencies and known uses of a shared palette.
Its physical range counts once, even if several sprites address the same colors.
Count each copy stored at a different offset or in a different file. Decoded
images, overlapping logical records and generated dumps add no source bytes.

Read `physical.scope` before comparing totals. `physical.qualified_corpus_bytes`
is the sum of the qualified US file lengths. `physical.bytes` is the length of
the selected input, either the corpus or one file. A single EMI can match its
qualification while `qualified_original_corpus` remains false.

For each `physical.ranges[]` file, compare `source.size` with
`inventoried_bytes`. The latter counts the union of stored payload ranges
(`payload_bytes`) and disjoint `preserved_framing` ranges (`framing_bytes`).
Offsets start at zero and each range ends just before `offset + size`.
Framing includes the EMI header, sector alignment gaps and trailing allocation.
Missing entries, invalid extents or overlaps invalidate the layout. The same
three byte counts under `physical` sum the file results. They measure the
inventory. Use `verify` to measure the reconstructed bytes.

A graphics family with identified members has disposition `present`. A family
without established membership has disposition `unknown`. An empty query
cannot prove absence. For a complete input, `physical.regional_screen_check`
compares the US inventory and boot path with the European `WARNING.EMI` layout.

The `unclassified-graphics` category collects records whose game role
is unresolved. It reports `unresolved` when populated. It reports `empty`
only when the complete qualified US inventory matches the catalog and all
graphics have a category. An empty result on a single archive stays `unknown`.

Inspect `blockers` and `unresolved_dependencies` before relying on an edit.
The `logical.dependency_count` total includes physical and logical references
and counts each distinct branch. `logical.graph_matches_catalog` checks the
schema, interpretation, categories and digest of the qualified resources and
records. Changing a selector or dropping a branch can invalidate the graph
even if another branch still references the same target. Opening a saved index
or package also rebuilds the catalog from the original sources or snapshots.
Strict coverage requires the qualified corpus, classified graphics, resolved
dependencies and supported decoding and packing. A binding known only from a
capture remains unresolved. Optional `runtime.observations` identify the
original and edited payloads, archive hashes and conditions for each consumer
check. Missing observations have no effect on strict coverage or verification.
Regenerate older indexes and packages with the current executable.

Catalog files and package manifests have a 768 MiB read limit. Each original
source file keeps its separate 128 MiB limit. Readers refuse files above these limits and reads whose size changes. The larger document limit allows the full corpus to retain
individual records without changing source-file limits.
