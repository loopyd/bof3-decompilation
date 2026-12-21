# Graphics source paths

The catalog distinguishes stored bytes, decoded records, RAM destinations and
draw-time sources. A declared load address identifies a destination. It does not
prove that an entry was loaded, remained resident or supplied a later draw.
Equal bytes at separate original locations retain separate resource identities.

## Coordinates and dependencies

| Source layer | Coordinates | Required relationship |
| --- | --- | --- |
| Original file or EMI entry | Physical file and entry offsets | Qualified original path, size and hash |
| Executable party actions | File offsets including the header | Identifier map, action list and first matching area definition |
| Outer compressed bank | Decoded-bank offsets | Qualified compressed entry and bounded decoder |
| Nested image, palette or program | Containing payload or decoded-bank offsets | Validated section and record references |
| Active RAM data | Runtime address | Observed or conditional load, current base and entity selection |
| Texture and palette in VRAM | Word coordinates and draw state | Upload, later writes, page, CLUT and consumer selection |

[Catalog records](catalog.md) defines the coordinate spaces and dependency
statuses exposed by queries. Decoded offsets cannot be added to an archive
offset to locate compressed source bytes. A compressed token can contribute to
several decoded records through back-references. A complete entry hash does not
partition its physical bytes into image, palette, metadata or nontext spans.

## Raw uploads and shared palettes

The type-3 recorder at `SLUS_004.22@0x80162698` divides the payload into
32×32 little-endian VRAM words per chunk. Descriptor masks are `0x3F` for
X, `0x1F` for Y and `0x3F` for row span, with 32-word coordinates. The
consumer at `0x80163378` submits a chunk only when its whole rectangle fits
in the 1024×512 word grid. Check `upload.skipped_chunks` before editing.
In FIRST entry 6, only chunks 0 and 1 reach VRAM. Chunks 2 through 15 stay
in the source grid and round trip without wrapping to the top of VRAM.

Qualified type-0 palette entries declare RAM spans inside
`0x80033800..0x80037000` with 32-byte alignment and length. The staging
routine clears the four rows after this span. The original loader and sector-copy path at
`SLUS_004.22@0x80162B08`, `0x801625E4` and `0x80162C14` connect entry bytes to
their declared destinations. The staging routine at `0x8014E284` and pending
upload consumer at `0x8014E22C` provide the conditional path to VRAM.
Completed loading, intervening writes and active palette selection are separate
dependencies. [Catalog records](catalog.md) describes the qualified FIRST,
title and area associations without extending them to other uses.

## Compressed and raw sprite banks

The [outer bank decoder](../crates/bof3-textures/src/codecs/bank.rs) handles qualified
type-1 streams declaring destination `0x8003B800`. Its original token consumer is
`SLUS_004.22@0x80164064`. The decoded bank can contain three sprite roots.
Qualified raw banks bypass this outer decoder, while standalone roots retain
their payload coordinates and require an installed header.

Each recognized root supplies image, palette, program and selection sections.
The original selector at `SLUS_004.22@0x8014DC08` chooses image and program
records independently and can skip the image upload. Nested image records use
the codec dispatch at `0x8014E6D0`. The header stores a 16-bit width in
VRAM words, a 16-bit height and a 32-bit codec mode. The GPU texture
depth comes from the draw command. [Sprite selection](selection.md) defines
the caller-supplied root, selector and image-skip conditions.

`stream-request`, `root-selection`, `image-stage`, `palette-stage` and
`resident-base` edges retain the conditional request and loading relationships.
`stream_request.party_records` relates PL roots to the field party. For
BPLCHAR and personal transformations use `battle_request`. Equal root bytes
retain distinct disc locations. An address alone cannot identify the last
writer or prove that a draw supplied its own image.

For normal battle entry, follow `encounter-load`. When the request runs,
GAME entry 0 at `0x80197BC0` masks the party byte at `0x80145024` with
`0x7f`. Bit 1 at `0x801462ec` selects BPLD when clear and BPLU when set.
Flag `0x10` at `0x80146325` bypasses the encounter request.
Battle callbacks can replace these banks later.

Trace RAM transfers in completion order. Pending requests and banks
skipped by flag `0x20` leave the previous state intact. A full party bank installs a 12-byte header at `0x8003B800`
and three roots. The fixed 16 KiB clear at that address removes the header
and its bindings. Keep every byte of that clear at zero.

`battle_request.roots` lists the half-open RAM ranges. A standalone write
invalidates every root it touches, even when it crosses a root boundary.
It supplies a new root only at an exact header address. Inspect
`root-overlap` for each matching party to identify surviving bindings.
GAME at `0x801C1254` uses the first matching identifier.

On transformation routes, `hints` lists the party rows that select a bank.
A null value means the loader takes the first word of the form table
regardless of the party row. For forms 3, 11 and 13, `MAGIC151` entry 3
uses this rule at `0x801EF44C`. It still reads the party row to install
the root at `0x801EF860`, then stages the palette at `0x801EF8A4`.

A reserved pointer or empty slot supplies no dragon binding. For selectors
120 through 124, the staging routine copies 32 words to both buffers and
marks the palette dirty. A later copy can replace them. To trace a pose
restore, start at facing plus four. Then add facing to 24 for status
mask `0x2080`, to 48 for `0x0800` and to 28 when `0x801DB524` returns nonzero. Check each selector against the
installed root before using it.

### Party palettes and image sampling

`GAME.EMI#0@0x801C1254` finds the first matching identifier in the
three bytes at `SLUS_004.22@0x80181B34 + 3*(hint & 0x7F)`. That ordinal
selects a root. The caller supplies the physical slot separately.
At `0x801C13DC` the game asks `SLUS_004.22@0x80166C48` to copy palette
zero into two 32-word blocks at `0x80035600 + 64*slot` and its
`+0x4000` mirror. The pending upload at `0x8014E22C` sends the mirror
block to VRAM before the image queue and drawing.

For mode 2, the CLUT dispatch at `0x8014CE78` uses `0x8014CF10`.
Selector `120 + slot` addresses row 495, column `32*slot`. The page
uses 8-bit indices. The stored index advances across adjacent blocks,
so a neighboring actor can supply a color. The next palette in the same
root has no implied position in that row. Later writes take precedence.
For instance, `GAME.EMI#0@0x80196B9C` can set STP on words 1 through 31
of the staged block without changing the stored palette.

The image queue at `SLUS_004.22@0x8014E6D0` dispatches mode 2 to
`0x8014E8FC`. Literal and reference stores at `0x8014E9B0` and
`0x8014EA14` retain all eight bits. A high byte alone says nothing about
whether a part reads it. Follow the [selector](selection.md) through
the program steps, cell table and part dimensions at `0x8017F53C`.
A high-duration jump can select another step without fetching the
same-numbered cell. The [party PNG](targets.md#use-the-party-palettes)
uses only source positions reached by those parts under its stated draw
conditions. The original companion retains the rest.

### Transformation palettes

The form table in `BATTLE.EMI#15@0x800B499C` selects a bank using the
form, side and, for some rows, the party hint. The palette selector is
a separate byte. Use the [sampled PNG view](targets.md#select-a-transformation-palette)
for these source sheets.

| Bank | Game selection | Source palette |
| --- | --- | --- |
| CRYUD00/01, CRYUU00/01 | Form 25 selects side D or U. Hint 5 selects 01. Hints 0–4 and 6 select 00. | 0, staged by `BATTLE.EMI#3@0x801E8438` or `0x801E8C78` |
| DRG01_00 through DRG01_04 | Form 14 selects the bank by hint. `MAGIC151.EMI#3@0x801EF218` stages the active actor's palette. | 0 for gene table row 10. The eight source slots contain equal words. |
| DRG06_00 | Forms 3 and 13 install one actor in slot 0. `MAGIC151.EMI#3@0x801EF8A4` stages its palette. | 7 for form 13 (row 9), or 0–6 for form 3 |

The gene resolver in `BATTLE.EMI#15` reads `0x800B4D4C` and publishes
form and palette at `0x800A6C00` and `0x800A6C08`. For form 3, the
code at `0x800A7584` counts positive signed values in the five bytes at
`0x800B6F60`. No positive value selects palette 0. A single positive
value at zero-based position `i` selects `i + 1`. Multiple positive
values select palette 6.

After the copy, `BATTLE.EMI#3@0x801DDAB4` tests status bit `0x80` and
can request another effect. With that bit clear, the normal staging path
continues to `GAME.EMI#0@0x80196B9C`. For mode 2 the tables at
`0x801C7AD8`, `0x801C7AE0` and `0x801C7AE8` give 2 groups of 16 words,
8 blocks per row and a stride of 32 words. The loop at `0x80196C38`
starts at word 1. The [battle palette view](animation.md#check-a-transformation-after-the-battle-palette-copy)
uses the row at this point. Later effects may change it.

### Image and bank compression

Each root contains image, palette, program and selection sections in order.
Image and palette tables use 32-bit relative offsets. Program tables use
16-bit offsets. The first offset delimits each table, which may contain
up to 256 indices. A standalone root starts at payload offset zero with
image-table offset `0x10`. Check `root-installation` for its installation
conditions. The palette reader at `0x80166C48` copies 32 words per selected
record. Reaching higher color indices requires a separate source binding.

Images fit within 1,024 VRAM words by 512 rows and a 1 MiB decoded bank.
The tool preserves the header, bytes outside the consumed stream and any
unconsumed tail. The next pointer alone cannot establish reusable capacity.

- **Mode 1** uses [packed five-bit values](../crates/bof3-textures/src/codecs/packed.rs). The reader at
  `0x8014E7F8` expands six values at bit positions 0, 5, 10, 16, 21 and 26 in
  a little-endian word. The encoder preserves bits 15 and 31 and unused values.
- **Mode 2** uses [LZSS](../crates/bof3-textures/src/codecs/lzss.rs). The reader at `0x8014E8FC` skips
  a four-byte prefix and reads flags least-significant bit first. The 512-byte
  dictionary starts at `0x1EE`. Only offsets below the starting cursor hold
  initialized zeroes. The decoder rejects reads from unwritten entries.
  The encoder preserves the prefix and any final-reference bytes written
  beyond the declared image size.
- **Other modes** submit raw words. Each PNG sample still represents one byte.

The outer bank stream has a six-byte header and an `0xFF` terminator.
The decoded size must match the header's first word and fit within 1 MiB.
Forward copies at `0x801642F4` can overlap. A reference before the output
start is invalid. The loader reads 1,024-byte blocks and the terminator
must be in the final block. The encoder preserves the original consumed
length by splitting literal runs where necessary. If the new encoding cannot
fit exactly, packing fails. Unchanged streams keep their original bytes.

For a raw three-root example, see BPLU349 entry 0. The type-0 dispatcher
at `0x801622A8` selects `0x801625E4`, which copies sectors through
`0x80162C14`. The package exposes `sprite.json` and the indexed planes
directly. There is no outer stream or `decoded.bin`.

## Encounter selection

An encounter table holds eight nine-byte rows followed by eight
0x88-byte classes. GAME at `0x801C6A7C` takes the low four random bits plus
one and selects the first cumulative weight that covers the roll. If no
row qualifies, it returns row zero. Empty tables put 255 in all eight
positions there. AREA134 and AREA137 have stored rows beyond roll 16.

Ordinary encounters use one more random value per nonempty position.
The game considers candidates in position order. GAME tests their locations and
clearance before BATTLE compacts the survivors at `0x800ABC30`. A signed
byte at `0x80146870` below eight requests BATTLE. Other values request
BATTLE2. The enemy sprite still uses its AREA definition.

Scripted encounters use the selected mode's row and scan 30 field entities
in memory order. BATTLE at `0x800AC754` matches handler 7 and position,
even when the activity byte is zero. A nonempty position reserves a
destination even on a miss. A hit copies 0x74 bytes before setting bit
0x40 on the host. Before the class load, the game resets fields and
updates the facing from the byte installed at `0x801462EC`.
The draw loop at `0x801E2170` skips inactive copies.

The scenario state and call site identify the mode. SCENA05 tests two
flags and SCENA15 uses the last byte of a ten-byte row. GAME maps the
mode to its formation and disc request. BATTLE calls the mode initializer
from `0x800B5108` and then uses the class dispatch table at `0x801EB298`
for active actors. The same overlay can serve different fights.

## Resident programs and draw-state tables

The original initializer at `SLUS_004.22@0x8014EBB8` sets the resident base to
`0x800D3800` and the definition base to `0x800E3804`. The resident selector at
`0x8014D878` reads a 32-bit relative group offset, then a 16-bit group-relative
program offset. Qualified definition records can conditionally reference these
groups. Their page, V base and CLUT selector fields are draw metadata, not
physical texture or palette identities.

The catalog also recognizes the qualified shared BATTLE/BOSS metadata at
`0x800F0800` when its archive contains the matching common battle code. The
original path at `emi/battle/battle/03@0x801E6C84` conditionally sets this base
around a selected callback, then writes constant `0x800D3800` after return.
The group-zero callback at `0x801E6724` uses the hit sheet and row 507.
Group one draws status symbols from rows 240–255 of the last FIRST or
START strip. The mask at `0x801E8FA8` selects bits 3, 4 and 6. Group two
uses the dragon menu sheet after slot 0 has completed. Slot 3 replaces
that sheet on exit. A skipped transfer leaves the previous bytes in place.

The BATTLE action code maps a command through `0x800B6510` or a grouped
key through the four pointers at `0x800B6AB0`. Both paths select an
eight-byte row at `0x800B65F8`. A slot of `0xFFFF` skips the archive
request. The handler may still require the matching boss overlay.
`0x801E590C` returns 255 if all 48 slots are occupied. Mode 2 calls
the selected pointer at `0x800ADFBC` when bit `0x800` admits the action.

Check the `effect-resident` binding for a program's request sites and
draw parameters. MAGIC003, MAGIC020, MAGIC052 and MAGIC138 also use the
shared battle bank. MAGIC131 uses the form bank at `0x8003B800`. In
program 1 the part at byte 16453 samples four words at X=340 on rows
232–239. Those rows survive the form upload. The last completed FIRST
or START strip supplies them.

Use `sprite-definition` and `resident-group` records together. Check the
active base, page, optional V correction, palette selector and subsequent
uploads. The definition lookup selects the first matching ID. Its page,
V offset, depth and CLUT fields can change independently of the group.
[Sprite selection](selection.md) describes the lookup.
[Composition](composition.md) requires explicit draw context.

## Embedded data and runtime producers

Qualified `SHOP.EMI` entry 8 and `START.EMI` entry 9 contain icon data alongside
producer code. Their separate source identities retain the palette and three
frame spans described by the [save-icon reader](../crates/bof3-textures/src/readers/display/save_icon.rs).
The header routine at `0x801EF27C` copies the palette and frame bytes into an `SC`
header. SHOP states 10 and 14 reach the writer on a successful open.
START calls the card reader and contains a separate copy of the producer.
Editing START alone leaves the SHOP output unchanged. A host-directed
START call and a directory read qualify the frame layout. BIOS playback
timing requires a separate observation.

The complete US inventory lacks the European `WARNING.EMI` name and exact
153,600-byte entry layout. The boot path starts SLUS, calls LOGO, clears
VRAM and loads FIRST, GAME and DEMO. Reset restarts at FIRST. For the
movie and audio streams, follow the [sector records](catalog.md#xa-and-video-sectors).

## Generated and copied pixels

Trace a sampled rectangle to its last completed writer. A move depends
on its source rectangle at the time of the transfer. A skipped move retains
the previous destination. A generated page depends on the producer, its
input parameters and the drawing path. Use the [effects guide](graphics.md#battle-and-effects)
to find the stored parameters for a particular branch. A packet constructor
or an isolated VRAM capture cannot establish those inputs alone.

Coverage checks the source and dependency graph. Verification compares
the intended and actual bytes and decoded views. Inspect rendered examples
separately for color, placement and timing. Neither automated check requires
an emulator.
