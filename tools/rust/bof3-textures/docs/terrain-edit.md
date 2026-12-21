# Edit a terrain texture and its palette

Change a 16x16 index patch in original US `BIN/WORLD00/AREA024.EMI` entry 7
and one color in entry 8. The normal AREA upload associates this patch with
surface record 723 in entry 13. The observed page is `0x0097`, the CLUT is
`0x7980`, and the UV bounds are `(80,144)` through `(95,159)`.
See [catalog records](catalog.md) for the source and consumer qualifications.
This combined edit has produced a magenta surface patch in the opening mine.
Review the other uses of that index before changing its color.

Build the executable using the [build instructions](../README.md#build).
Create the output parent and keep each destination new and outside its inputs.
Export the qualified original archive:

```sh
build/tools/rust/bof3-textures/release/bof3-textures unpack out/extracted/BIN/WORLD00/AREA024.EMI --source BIN/WORLD00/AREA024.EMI --output out/textures/terrain-package
```

Find exports by their resource IDs in `manifest.json`. Numbered package
directories do not identify an archive or entry independently of the manifest.
The upload's `words.json` is a row-major 512x256 word grid. Each word holds two
8-bit indices. The selected patch occupies word columns 168 through 175 and
rows 144 through 159. Palette row 486 starts at entry 8 word 768.

Replace both indices in each selected word with 179. Change that index's color
from `0x7e10` to magenta `0x7c1f`, with STP clear:

```python
import hashlib
import json
from pathlib import Path

root = Path("out/textures/terrain-package")
manifest = json.loads((root / "manifest.json").read_text())
exports = {item["resource"]: item for item in manifest["exports"]}
prefix = "SLUS_004.22:BIN/WORLD00/AREA024.EMI#entry-"
texture_path = root / exports[prefix + "007"]["words"]
palette_path = root / exports[prefix + "008"]["words"]
words = json.loads(texture_path.read_text())
palette = json.loads(palette_path.read_text())
assert len(words) == 512 * 256 and len(palette) == 2560
positions = [y * 512 + x for y in range(144, 160) for x in range(168, 176)]
original = b"".join(words[i].to_bytes(2, "little") for i in positions)
assert hashlib.sha256(original).hexdigest() == (
    "c4a2bc09272deb630786bd5071669fd33593cca3d5933f2ebace37559068c01b"
)
assert palette[768 + 179] == 0x7e10
for i in positions:
    words[i] = 0xb3b3
palette[768 + 179] = 0x7c1f
texture_path.write_text(json.dumps(words) + "\n")
palette_path.write_text(json.dumps(palette) + "\n")
```

Keep the other editable views and read-only previews unchanged. Pack and verify:

```sh
build/tools/rust/bof3-textures/release/bof3-textures pack out/textures/terrain-package --output out/textures/terrain-packed --json
build/tools/rust/bof3-textures/release/bof3-textures verify out/textures/terrain-packed --package out/textures/terrain-package --json
```

Require `edited_reconstruction.status` to be `verified`,
`unrelated_bytes.status` to be `byte-identical`, and `byte_checks_passed` to be
`true`. This single-archive check exits 1 because it covers AREA024 alone.
Inspect the three fields above to rule out byte failures.
The edit must preserve every byte outside the selected texture and palette words.

Reopen the packed output with its edit package to inspect the recovered words:

```sh
build/tools/rust/bof3-textures/release/bof3-textures unpack out/textures/terrain-packed --package out/textures/terrain-package --output out/textures/terrain-reopened
```

Use the media tool's [fixed-size replacement](../../bof3-disk/README.md#replace-a-file-in-a-copy)
to put the new archive into a new disc copy. Preserve the original media.
Other consumers of this texture patch or palette color can also change.
The pack report lists known dependencies. Compare original, reopened and
difference images at the same phase. An optional runtime capture can show
which of the source-qualified branches a particular playthrough took.

## Select a surface

The `surface` export in the manifest points to a `bof3.area-surface/v4`
document. Look up the `surface-word` record by its entry offset. The
`placement` lists identify the grid cells that share the same four bytes.
For a grid index `i`, the column is `i % width` and the row is
`i / width` rounded down.

The tool compares signed corner heights with the neighboring row and
column to identify south and east walls. A wall can follow a floor or
another wall in the source. A `feature` carries a separate anchor,
condition and geometry range. Keep the placement, anchors, grid, heights
and geometry unchanged.

At `0x801543C4` the east-wall reader checks for a zero word. Zero releases
the wall slot and skips the draw. `east_wall_releases` maps each fixed byte
offset to the affected grid cells. A south wall in another cell can use that
same word as texture data. Leave the shared word at zero. Conversely, an
active east wall must keep a nonzero word. Query `--records --kind
east-wall-release` to see the original offsets and their dependencies.

Edit a record's `word` to change its packed surface selection. The
[surface decoder](../src/area.rs) resolves the UV corners, page alternatives
and CLUT. When `word & 0xF00 == 0`, the low byte selects a 16×16 tile.
Otherwise, the [coordinate table](catalog.md#terrain-and-object-records)
supplies four or eight bytes. Edits must keep coordinate reads within the
originally selected ranges. The packer checks the resulting references
and rejects changes to protected data or to the set of selected records.

To move a shared tile, follow its `surface-coordinates` dependency to the
matching byte offset in `coordinates`. For a `rectangle`, edit `origin`
and `extent` as unsigned U,V pairs. Each origin plus its extent must fit
in a byte. For a `pair`, edit the four unsigned U,V pairs in `corners` in
reader order. Keep the kind, offset and array length unchanged. Rotation
and reflections apply after this lookup. Check every linked surface and
an adjacent tile after reopening the packed result.

## Edit a switch or decoration

An `area-switch` selects a replacement word using the group's condition.
Edit the corresponding `records[].word` in `surface.json`. The
`replacement.target` gives the shared grid offset when present. A packet
update can still target a visible ring slot when no floor is allocated.
Leave the switch condition, cell, part and trigger unchanged.

In `decorations`, keep each record's offset, anchor and quad count fixed.
Change the `opcode` only within the same row of this table.

| Draw | Compatible hexadecimal opcodes |
| --- | --- |
| Textured strips | `01`, `02`, `03`, `05`, `06`, `07`, `09`, `31` |
| Solid masks | `12`, `14`, `16`, `1A`, `1C` |
| Fixed texture selectors | `3F` through `4A` |

Check the new region for transparent pixels. On opcode `21`, edit the
four RGB byte triples in each `colors` group. The encoder preserves the
fourth byte of each vertex color. For a solid mask follow `overlay-color`
to the last setup writer or the original header at offsets 26 and 28.

Use `tints` to edit signed RGB `delta` values for a fade or RGB555 colors
from 0 through 32767. A `base` pair gives the two header colors. A
`header` or `gradient` has two pairs, normal then alternate. Gradient
pairs run from the top to the bottom of the screen. The packer preserves
the high bit of every stored color.

## Retime a transfer

Match a `timings` entry in `surface.json` to an `environment-control`
record by its offset. Change `ticks` or select an existing `sources`
pair from the same control. Each pair gives the source word column and
row in VRAM. Keep byte ticks strictly increasing and retain the frame count.

| Control | First tick | Last tick |
| --- | --- | --- |
| `0x80` palette copy | At least 1 | Period |
| `0x82` VRAM copy | At least 0 | Period minus 1 |

Keep the destination, rectangle size and period fixed. Setup and fade
refresh pick the first palette threshold at or after phase plus one.
During playback a palette copy needs an exact match. A VRAM move picks
the first threshold at or after phase. A disabled frame, missed palette
tick or skipped packet retains the previous contents. Check the full
cycle and the next wrap, including later writes to the same destination.

For a scrolling `area-controller`, edit the indicated shared coordinate
to change the primary quad. Its fractional overlay uses a separate
UV calculation. The callback adds the initial timer offset once, advances
Y only on enabled frames and retains the fractional position on wrap.

## Edit a mesh quad

Follow the `object-placement` record through the mesh to its quad IDs.
The manifest's `graphics` path identifies `graphics.json` in the source
entry, which can differ from the placement entry. Each physical 40-byte
quad appears once, including quads shared by several meshes.

Use `palette` values 0 through 15 for the subpalette in row 483. The
four `vertices` and the `normal` are triples of signed 16-bit components.
Each `uv` pair contains two unsigned bytes. Preserve the quad count,
order and offsets. Check every placement after packing. Vertex changes
can affect culling and lighting even if the texture bytes are identical.

In `placements`, set `direction` to 0 through 7. Each `position_q16`
component is a whole or half cell from 0 through 255.5 multiplied by
65,536. A `selector` indexes the local `meshes` array. The selected count
must fit the placement's original packet budget. A guarded placement
may skip allocation. `object::Placement::entity_address` returns `None`
when the dynamic list has no free slot.

In `meshes`, keep `count` positive and no larger than the original.
`first_quad` is a RAM address. Choose a 40-byte step from an original
list in the same AREA and keep the entire range in that list. Set
`lighting` to a Boolean. Set `blend` to a mode from 0 through 3 or to
`null` to clear the blend override. The packet then uses mode 2.

## Edit world markers and the day cycle

Keep each `markers` selector fixed. Set `uv` and positive `size` in pixels
within the resident 128 by 256 strip. The two page encodings select the
same strip at (768, 256) with row 494 as the staged CLUT. Use
`world::Panel::layers` with the script bytes, `graphics.marker_table`,
visibility byte and origin to inspect the control or caption sprites in
emission order. A visibility byte with no bits in `0x1b` hides the panel.

The two control rows use the first matching input assignment. The
six-button remapper selects a mask in the first six rows. The second
scan also tests the low halfwords of the next two function pointers
if all six miss. An unusual saved word can select fixed data at
indices 31 or 32. These reads, the spare metrics and the pointers
stay byte-identical.

AREA189 has sixteen signed RGB triplets in `fade_table`. At phases
912 through 959, `environment::area189_fade` uses one triplet per
three steps for palette rows 484 and 485. The other transition at
432 through 479 uses a formula. Between transitions, retain the
staged colors. Reset the phase at 960.
