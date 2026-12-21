# Edit one texture or animation

Export a classified image, edit the PNG or [APNG](animation.md), then pack
it with its unchanged `.bof3tex` companion. You can move the pair to another
machine. **Keep both files private.** The companion includes every original
file the selection needs, including complete archives and sometimes the game
executable. It contains logical disc names and no host paths.

## Edit a texture inside a compressed bank

The following example uses the US `BPLD012.EMI` archive. Entry 7 contains
an outer compressed bank. Image 0 of root 0 also has its own compressed
stream. Use a new output directory for each command.

```sh
tex=build/tools/rust/bof3-textures/release/bof3-textures
input=out/extracted/BIN/BPLCHAR/BPLD012.EMI
mkdir -p out/textures
printf '%s\n' '{"root":0,"image":0,"palette":0}' > out/textures/bank-context.json
"$tex" unpack "$input" --target BIN/BPLCHAR/BPLD012.EMI \
    --entry 7 --offset 98304 --length 166846 --image png \
    --context out/textures/bank-context.json --output out/textures/bank-image --json
```

The equivalent ID is `SLUS_004.22:BIN/BPLCHAR/BPLD012.EMI#entry-007`.
The resolved record ends in `/decoded-bank/bank-image@00000058`. Its offset
is relative to the decompressed bank. An arbitrary physical slice of the
compressed stream cannot identify an image.

For a small reproducible edit, change index 10 at pixel `(41, 0)` to index 0
in the 256 by 8 image. Coordinates start at the upper left. Keep the original
indexed palette or use exact RGBA colors. Save the image and run

```sh
pair=out/textures/bank-image
"$tex" pack "$pair/texture.bof3tex" --image "$pair/texture.png" \
    --output out/textures/bank-packed --json
```

The reconstructed file is `out/textures/bank-packed/BIN/BPLCHAR/BPLD012.EMI`.
For an unchanged image, including a lossless editor re-save, every source
byte survives. An edit can change many compressed bytes. The library checks
the edited image after decoding, the surrounding decoded bank, the outer
stream framing, archive padding and any required cached EMI word. Both
compression layers must fit the original allocations. If encoding fails,
reduce the edit or select a different image. No archive is published on
failure.

### Use the party palettes

Use `party` when the active party supplies colors beyond the image's own
32-word palette. List all three **root numbers in physical slot order**.
For example, this party puts root 1 in slot 1 with root 2 immediately after it.

```sh
printf '%s\n' '{"root":1,"image":16,"party":[0,1,2]}' > out/textures/party-context.json
"$tex" unpack out/extracted/BIN/PLCHAR/PL034.EMI \
    --target 'SLUS_004.22:BIN/PLCHAR/PL034.EMI#entry-003' \
    --image png --context out/textures/party-context.json \
    --output out/textures/party-image --json
"$tex" pack out/textures/party-image/texture.bof3tex \
    --image out/textures/party-image/texture.png --output out/textures/party-packed --json
```

This PNG shows source texels used by the stored selections that upload the
chosen image. The library follows forward playback from step zero and takes
the union of the unscaled parts in source coordinates. Positions outside
that union appear transparent. Packing rejects edits there and retains their
original bytes. Use the indexed PNG to distinguish duplicate colors.

In this example, selector 85 uses program 52. Pixels `(68, 16)` and
`(148, 8)` both use index 43. The GPU reads word 11 of the next actor's
palette. The order `[0,1,2]` supplies Rei's `0x1109`. The order `[1,0,2]`
supplies Ryu's `0x7fff`. The order `[0,2,1]` leaves no following party
slot and fails before export. Only choose an order that matches the state
you intend to edit.

This view assumes palette zero was copied for each party member. It does
not include later battle STP changes, tints, extra actors, texture windows
or retained uploads. See [party source mapping](source-paths.md#party-palettes-and-image-sampling)
and [animation bindings](animation.md#use-party-colors-in-an-animation).

### Select a transformation palette

For a single-root transformation, use `sampled` with the palette selected
by the game. For example, form 13 uses palette 7 of DRG06. This selects
image index 5.

```sh
printf '%s\n' '{"root":0,"image":5,"palette":7,"sampled":true}' > out/textures/form-context.json
"$tex" unpack out/extracted/BIN/BPLCHAR/DRG06_00.EMI \
    --target 'SLUS_004.22:BIN/BPLCHAR/DRG06_00.EMI#entry-003' \
    --image png --context out/textures/form-context.json \
    --output out/textures/form-image --json
"$tex" pack out/textures/form-image/texture.bof3tex \
    --image out/textures/form-image/texture.png --output out/textures/form-packed --json
```

This view uses the same part and step rules as `party`, with the sheet
at V = 0. Only sampled positions are editable. The colors come from the
selected source palette before battle effects. The bank alone cannot
determine the [active form or genes](source-paths.md#transformation-palettes).
For CRYU image 14, use palette 0. Only the first 48 columns belong to
the selected parts. The remaining bytes contain index 64.

### Edit stored indices without a game palette

A local palette cannot cover indices above 31. To edit every stored byte,
including positions outside the sprite parts, select `indices` in place
of `palette`. For example, image 14 of BPLD012 root 0
contains index 64.

```sh
printf '%s\n' '{"root":0,"image":14,"indices":true}' > out/textures/indices-context.json
"$tex" unpack "$input" --target SLUS_004.22:BIN/BPLCHAR/BPLD012.EMI#entry-007 \
    --image png --context out/textures/indices-context.json \
    --output out/textures/bank-indices --json
```

The PNG uses an opaque grayscale ramp. Each index equals one decoded byte,
so index 64 appears as RGB `(64, 64, 64)`. This view makes no claim about
game colors, draw state or unused areas. Keep unrelated bytes intact.
Mode 1 stores values 0 through 31. Mode 2 accepts values 0 through 255
within the original compressed allocation. Pack the image with the companion
from the same export. To edit the stored palette words as well, use the
[directory workflow](bank-image-edit.md).

## Supply the selection

Use a [catalog](catalog.md) resource or record ID with `--target`. For a
physical location, give the logical source, exact file `--offset` and
`--length`, and `--entry` for an EMI. Omit the entry for the executable.
Offsets, slots and frame numbers start at zero. Use the extracted root
as the input when the image depends on another file.

Pass `--image png` and, if needed, `--context FILE` with one JSON object.
The resolver fills in choices only when the binding is unique. The result
includes the selected ID, coordinate space, original hashes, dependencies,
editable ranges and image geometry.

| Target | PNG context |
| --- | --- |
| Raw or compressed sprite bank | Select `root` and `image`, then one of `palette`, `party` or `indices`. A transformation palette accepts `sampled`. A bank-image record also selects the image. |
| Indexed upload | Use `bits` 4 or 8, a qualified `palette_resource` ID and the `first_word` offset in that palette. Keep the palette aligned to 16 words and within one row. |
| Direct upload | Use `{"bits":16}` to interpret the stored words directly. |
| Palette upload | Omit the context to edit the color words themselves. |
| Save icon | Select `frame` 0, 1 or 2, or use a classified frame ID. |
| Command icon | Select the executable record. Supply `texture_resource` for a choice of compatible sheets. The palette comes from `FIRST.EMI`. |

For example, this command selects a command icon with its sheet and
palette in `FIRST.EMI`.

```sh
"$tex" unpack out/extracted --target SLUS_004.22 --offset 736376 --length 1 \
    --image png --output out/textures/command-icon --json
```

A caller-supplied draw context describes an interpretation of the stored
bytes. It cannot establish which draw state the running game selects.
For animations, supply a complete [playback and draw context](animation.md)
and use `--image apng`.

## Preserve exact colors

Keep the image dimensions. Indexed PNGs with the original palette preserve
slot numbers, including duplicate colors. For a converted image the importer
keeps the original slot at unchanged pixels. A changed color must map to one
source slot. If several slots match, edit the original index plane instead.
Changing a texture's palette in an editor cannot write a new palette to the
archive. Select a palette upload directly to edit its words.

PSX channels expand from five to eight bits using `(v << 3) | (v >> 2)`.
Alpha 0 represents the transparent zero word, alpha 128 carries the STP bit,
and alpha 255 represents a nonzero opaque word. This convention preserves
STP black. Colors that need rounding and unsupported alpha values fail.

A still image may contain at most 1,048,576 pixels. Indexed PNG input is
limited to 2,162,688 bytes and direct PNG input to 5,308,416 bytes. The
animation guide lists the aggregate frame limits.

## Use the Rust API

Point a Cargo dependency named `bof3-textures` at the workspace member
`tools/rust/bof3-textures/crates/bof3-textures`. Keep the full workspace,
the sibling EMI crate and the qualification manifest in their packaged
locations. Import `bof3_textures` from Rust.

```rust
use bof3_textures::{Result, targets::{self, Export, Request, Selector, Source, Still, View}};

fn export_sprite(bytes: &[u8]) -> Result<Export> {
    let source = Source { name: "BIN/BPLCHAR/BPLD012.EMI", bytes };
    let request = Request {
        selector: Selector::Location {
            source: source.name.into(),
            entry: Some(7),
            offset: 98304,
            length: 166846,
        },
        view: View::Png(Still {
            root: Some(0), image: Some(0), palette: Some(0), ..Still::default()
        }),
    };
    targets::export(&[source], &request)
}
```

Use `Request::source_names` to gather the required inputs, then
`targets::resolve` to inspect the selection without exporting. Each
`Source` borrows one entire original file. `targets::export` returns the
resolved target and two owned byte vectors. Pass the edited image and
unchanged companion to `targets::repack` for a vector of named archives.
Pass the same pair and the reconstructed files to `targets::verify` to
check every byte independently. The library leaves storage and publication
to the caller. See also the [C and C++ buffer API](../crates/bof3-textures-capi/README.md).

Run the [Rust example](../crates/bof3-textures/examples/roundtrip.rs)
with only the two moved files. The example prints the verification report
and keeps the reconstructed files in memory.

```sh
mkdir out/textures/moved-pair
cp "$pair/texture.png" "$pair/texture.bof3tex" out/textures/moved-pair/
cargo +1.98.1 run --locked --offline --release \
    --manifest-path tools/rust/bof3-textures/Cargo.toml \
    --target-dir build/tools/rust/bof3-textures -p bof3-textures --example roundtrip -- \
    out/textures/moved-pair/texture.png out/textures/moved-pair/texture.bof3tex
```

The `individual-target` report lists each file's original and output hashes,
checked and changed byte counts, physical changes and affected uses. A
mismatch identifies the source and file offset. Use `Error::Conflict` for
inconsistent edits and `Error::code()` for the stable error category.
Use [strict coverage](../README.md) for a separate whole-disc assessment.

The `codecs` module exposes `indices`, `words_from_indices`,
`Palette::from_bytes`, `Palette::encode`, `word_rgba` and `rgba_word`.
These conversions preserve source slots and words. The game readers remain
internal.

## Validate the companion

Version 1 begins with `BOF3TEX` and a zero byte. Two little-endian 32-bit
integers give the version and JSON byte count. The JSON binds the selection
and interpretation to an ordered table of up to three original files.
The complete files follow consecutively, each once in table order. Their
lengths determine every boundary. Metadata is limited to 8 MiB and the
whole companion to 128 MiB.

Import rechecks the originals against the US manifest and regenerates the
metadata from their bytes. Changed selectors, widened edit ranges, duplicate
files, invalid lengths and trailing data fail. If the interpretation has
changed, export again from the original media with the current library and
reapply the edits to the new image. Keep the old pair until the new result
passes verification.
