# Edit a source animation

Use this workflow for a decoded sprite or resident program with known draw
bindings. Keep the APNG and its `.bof3tex` companion together. The companion
contains the complete original files, so keep it private.

## Export a three-frame program

Run the commands from the repository root after building the texture CLI.
Use new output directories. The example requires the original US archive.

```sh
tool=build/tools/rust/bof3-textures/release/bof3-textures
source_file=out/extracted/BIN/BPLCHAR/BPLD012.EMI
context=tools/rust/bof3-textures/docs/animation-context.json
"$tool" unpack "$source_file" \
	--target 'SLUS_004.22:BIN/BPLCHAR/BPLD012.EMI#entry-007' \
	--image apng --context "$context" --output out/textures/animation
```

[The example context](animation-context.json) selects root 0, image 3,
palette 0 and program 2 at decoded byte 39932. Selector 5 binds this image
and program. The example supplies the palette, entity, part order and
60 updates per second. Live gameplay can use a different draw state or rate.

You can select the same resource by its original file location.

```sh
"$tool" unpack "$source_file" \
	--target BIN/BPLCHAR/BPLD012.EMI --entry 7 --offset 98304 --length 166846 \
	--image apng --context "$context" --output out/textures/animation-by-location
```

## Edit and repack

Open `texture.apng` in an editor that preserves exact RGBA values and
fractional delays. The three frames share a 36 by 32 canvas. Frame and pixel
coordinates start at zero, with the origin at the upper left.

For a reproducible edit, paint the sword tip opaque white in all three frames.
Use pixel `(7, 14)` in frames 0 and 2, and `(7, 15)` in frame 1. All three
positions read byte 1167 of the image at decoded bank offset 9672. Changing
only one position conflicts with the unchanged uses. Set the first delay to
`7/60` second and leave the other two at `6/60`. Save the APNG.

```sh
"$tool" pack out/textures/animation/texture.bof3tex \
	--image out/textures/animation/texture.apng --output out/textures/animation-packed --json
```

Without edits, repacking restores every byte of every original archive.
Edits must fit the original image and bank allocations. A source pixel can
also appear in other programs. Review the affected uses before deploying an edit.

## Select another program

Set `program_offset` to a declared program start in the decoded bank or
resident payload. Set `start_step` to the initial zero-based step index.
Supply exactly one [frame context](composition.md#frame-command) in `cells`
for each distinct cell reached during playback. Include every part once in
back-to-front order. Use an empty order for a cell with no parts.

All sprite cells must belong to the selected root. Resident cells require
the IDs of a qualified texture upload and palette upload. Supply every
required source. The companion preserves each original file once.

| Mode | Playback |
| --- | --- |
| `forward-stop` | Advance to the end or a repeated program state. |
| `forward-loop` | Follow forward jumps and wrap at the last step. |
| `reverse-loop` | Start with the selected step and follow the reverse cursor. |

The APNG repeats indefinitely when the trace repeats from slot zero. A
finite trace or a loop with an introduction plays once. The companion
retains the exact repeat point. Preserve the frame count, order, canvas
and loop count. The importer compares full frames after applying the APNG
offsets, blending and disposal rules. It rejects detectable frame swaps.
Redrawing two frames never changes their original step bindings.

## Use party colors in an animation

To bind a [party slot order](targets.md#use-the-party-palettes), set
`"palette_stage":{"party":[0,1,2]}` and `"palette":0` in every sprite
cell. Supply the same root, image, order and selector throughout the
program. For slot `s`, use texture origin `[320,80*s]` and palette origin
`[32*s,495]`. The normal page with blending mode zero has E1
`0xE1000085`. E2 `0xE2000000` leaves the texture window disabled.

In the entity byte array set the active bit, clear hide and image skip, and set
byte 5 to `s`. Bytes `0x24..0x28` inclusive hold `1,5,80*s,120+s,2`
for the initial party setup. Byte `0x4B` selects the triple and byte
`0x2A` must match its mirror flag. Store the installed root address at
`0x4C..0x4F` in little-endian order. For the three-root party banks,
add the root offset to `0x8003B800`. For example, PL034 entry 3, root 1,
image 16 uses selector 85 and mirror zero at program offset 137642.
Its last two frames read the next slot's color 11. If a later upload
changes the row, this initial binding no longer describes the draw.

## Check a transformation after the battle palette copy

For the [CRYU, DRG01 and DRG06 routes](source-paths.md#transformation-palettes),
set `"palette_stage":"battle-stp"` in every cell. Supply the visible actor,
page, selector, mirror and origins as above. The actor must have byte zero
bits 1 and 6 clear and bit 0 set. Include bytes through `0x81` and clear
bit 7 of byte `0x80` to exclude the extra status effect. Use the installed
standalone root address from the entry's load argument. Keep the same
slot, palette, image and selector throughout the program.

- CRYU and DRG01 use palette 0 in the acting slot.
- DRG06 uses slot 0. Select the exact palette from the form and genes.
  For example, DRG06_00 entry 3, form 13 uses root 0 at `0x8003B80C`,
  palette 7, image 5, selector 12, mirror 0 and program offset 214842.

The projection sets bit 15 on entries 1–31 of the copied palette and
leaves entry 0 untouched. The APNG carries that bit as alpha 128. Packing
a pixel changes the source index and leaves the stored palette intact.
Omit `palette_stage` to use stored words. Neither view models later effects
or blends the result over a scene.

## Representable changes

- Set `updates_per_second` to an integer from 1 through 65535. The importer
  multiplies each delay by that rate and rejects fractional updates.
  Normal steps accept 1 through 127 updates, or 256 updates encoded as zero.
  Control tokens and steps that overlap protected metadata stay fixed.
  Repeated uses of one timing field must request the same duration.
- Keep the original palette and part layout. A new color must select
  exactly one source index. Preserve alpha 0 for transparent zero, 128 for
  STP and 255 for opaque nonzero colors. Unchanged pixels retain their
  original indices even when two palette entries look identical.
- Keep blank margins and hidden parts intact. The importer rejects edits
  with no unique source or conflicting uses. The error identifies each
  affected frame and the shared source location.
- Use at most 256 frames, 1,048,576 pixels per canvas and 4,194,304 total
  decoded pixels. The same total limit applies to source samples, including
  overlapping parts. The APNG input limit is 21,037,056 bytes.
