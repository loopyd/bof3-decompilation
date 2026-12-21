# Sprite packet geometry

The [frame command](#frame-command) and [animation export](animation.md)
derive packet geometry from a cell and its draw context. The US consumers
at `SLUS_004.22@0x8014c6f8` and `0x8014cf9c` produce rectangles or textured
quad vertices in the original part order.

Use the entity referenced through scratchpad address `0x1f800044` and
the original graph type. The sampler requires at least `0x60` entity bytes
and rejects graph types 1 and 2. Bytes `0x24`, `0x27` and `0x28` determine
the encoded CLUT field. The field retains bits outside the physical palette
row range. Supply the source palette separately.

The packet wraps XY coordinates to 16 bits and UV coordinates to 8 bits.
These coordinates precede clipping. For a rectangle, the texture page
comes from the preceding draw-mode selection. Size codes use the 16-entry
table at `0x8017f53c`.

Without scaling, both part and entity flip flags clear or both set select
rectangles with different X placement. Exactly one set selects a quad. A nonzero
entity byte `0x48` selects scaled quads. The signed factors at bytes `0x40` and
`0x44` control X and Y independently. The original multiply retains its low
32 bits and rounds according to the factor's sign. Negative factors and product
overflow preserve that original behavior.

The quad path changes UV endpoints and can adjust the texture page when entity
byte `0x28` is nonzero. Scaled UV endpoints also change when a factor lies outside
`-122880..=122880`. Reversing or resizing an image alone does not reproduce these
rules. The presence of zero-area or wrapped coordinates in a packet does
not establish that the primitive appears on screen.

The caller must establish that the entity, cell and graph type belong to the
same consumer observation. Geometry alone does not choose an image, identify a
resident bank or resolve palette uploads. An exact source-bank match in RAM
establishes byte identity only.

## Source texels

Supply explicit GP0(E1h) draw mode and GP0(E2h) texture-window commands.
An unknown texture window cannot be assumed to be zero.

The sampler places the selected texture and palette at their qualified
upload coordinates in a 1024-word by 512-row grid. Every sampled word
must exist in those regions. A partial palette works only when it contains
every selected color word. Separate regions retain holes between uploads.
If two regions overlap at a selected word, their values must agree.
Bounds checks cannot determine transfer order or prove residency.

The sampler supports 4-bit and 8-bit indices and 16-bit direct color.
Direct color reads a full word and ignores the CLUT. A rectangle's page must match E1.
A quad selects its own packet page, which can differ from E1. Both paths wrap
sampled UV bytes and apply E2 masks and offsets. Indexed pages resolve the
selected CLUT word. X addresses wrap within a 1024-word row.
Color words retain transparent zero and STP bits. The source preview
records its signed origin and stores those words in an RGBA PNG.

Quads require an axis-aligned XY grid. Each UV corner can vary independently. The sampler
splits them into triangles in packet order, excludes bottom and right edges,
and handles reversed coordinates and UV endpoints. UV edge increments truncate
in 16.16 before row accumulation. Each span includes the first integer pixel's
edge correction and a half-texel sampling bias. Ideal image resizing can select
different texels. The model follows the [PSX GPU specification](https://psx-spx.consoledev.net/graphicsprocessingunitgpu/)
and retained [hardware interpolation probes](../../../../third_party/pcsx-redux-agentic/src/mips/tests/gpu-raster-phase20/raster-expected-phase20.h).

The sampler refuses empty rectangles, zero-area quads, quads spanning at
least 1024 X pixels or 512 Y pixels, other quad layouts, extended VRAM,
hardware rectangle flips and reserved depth fields.
It does not clip, shade, blend, apply framebuffer masks or determine layer order.
Per-part source selection does not establish assembled-frame or runtime accuracy.

The US window builder at `0x8017CA0C` retains the previous window for a
null argument. The rectangle `[0, 0, 256, 256]` clears the mask. Window,
depth and page determine the VRAM word and packed bit position. For an
indexed texture, the index then selects a color within the CLUT.
The [software rasterizer](https://github.com/stenzek/duckstation/blob/master/src/core/gpu_sw_rasterizer.inl)
illustrates the address calculation.

When several transfers write the same VRAM location, trace uploads,
writes and copies in submission order. A copy preserves the source of the
word it reads. A skipped transfer leaves the previous word intact. Treat
an interrupted transfer, a missing source or a partially overlapping move
as unresolved until a later write establishes the contents.

## Source frames

Supply parts in back-to-front order. Neither cell records nor a source
preview establish runtime submission order.

Placement uses the signed low 11 bits of each packet XY field before
drawing offsets or clipping. The top-left corner of the canvas gives the
signed origin. The canvas includes every rectangle's declared extent, even
transparent edges. A quad's bounds exclude its maximum X and Y coordinates.
The canvas starts with zero words. A later zero color word leaves an earlier
part intact. Every nonzero word replaces it, including STP black `0x8000`.

A `frame` preview requires 1 through 255 parts and at most 1,048,576
canvas pixels. Each part must meet the geometry and source bounds above.
Animation export also supports an empty cell in a trace with a visible
canvas. See [animation limits](animation.md#representable-changes).

The source preview omits color modulation, semitransparency, draw offsets,
clipping, framebuffer masks and other scene objects. The caller supplies
part order and source bindings. Matching the preview to captured commands
does not establish rendered appearance or edited-disc loading.

## Frame command

The `frame` command reconstructs the selected archive from a current edit package,
then samples one declared cell from a qualified three-root or resident bank. It uses
the same edit validation and allocation limits as `pack`. The package contains
its original snapshots, so the command does not reopen former source paths.

```sh
bin/harness textures frame EDIT_PACKAGE --asset RESOURCE_ID --context CONTEXT.json --output NEW_DIRECTORY
```

Choose the bank's physical resource ID from the package's `index.resources`.
For a three-root bank, its `sprite_bank` field identifies support. The context is
a JSON object with all the following fields. Unknown fields are refused.

| Field | Value |
| --- | --- |
| `schema` | `bof3.sprite-frame-context/v1` |
| `root`, `image`, `palette` | Zero-based indices in the selected bank's `sprite.json` |
| `cell_offset` | A declared cell's decoded-bank byte offset in that root |
| `palette_stage` | Optional `battle-stp` for [Whelp](graphics.md#battle-and-effects) or a [qualified transformation](animation.md#check-a-transformation-after-the-battle-palette-copy). Use `{"party":[0,1,2]}` with the [actual root order](animation.md#use-party-colors-in-an-animation) for the initial party. Omit to sample stored colors. |
| `entity` | An array of 96 through 152 unsigned bytes from the selected draw context |
| `graph_type` | The consumer's unsigned-byte graph type |
| `texture_origin` | `[x_words, y]` for the selected decoded image in VRAM |
| `palette_origin` | `[x_words, y]` for the selected 32-word palette in VRAM |
| `draw_mode`, `texture_window` | Unsigned 32-bit GP0(E1h) and GP0(E2h) command words |
| `part_order` | Every cell part index exactly once, in back-to-front order |

JSON numbers use decimal notation. `frame` limits the context file to 64 KiB. Every
selected texel and color must lie in the supplied image and palette regions.
The command refuses unsupported draw states and geometry, invalid record indices,
missing colors and every other sampler failure described above.
It does not derive runtime selectors or replace missing draw-state evidence.

For a resident bank, choose an asset with `resident_animation` metadata and use
schema `bof3.resident-frame-context/v1`. Keep `cell_offset`, `entity`, `graph_type`,
`draw_mode`, `texture_window` and `part_order` as above. Replace the root, image,
palette and origin fields with `texture_resource` and `palette_resource`, the
exact physical resource IDs from the same package. These resources may belong to
different archives. Omit `palette_stage`. The selected cell must be declared
in the resident bank.

The texture must have a qualified raw upload descriptor and the palette a
qualified staging descriptor. Texture chunks use their declared 32-word by
32-row positions. Skipped chunks and final-row holes provide no words. Palette
staging advances across 256-word rows. Coordinates come from the descriptors;
the context cannot override them. All sampled texels and palette words must
exist in those sources. Source selection remains the caller's assertion,
including when an edited cell samples outside an earlier observed UV envelope.

Create the output parent first and choose a new directory outside the package.
The command publishes `frame.png` and `frame.json` together. The report retains
schema `bof3.sprite-source-frame/v2`, the complete context, and original and
reconstructed hashes for each resource and unique archive. Resource entries
identify their role, source, EMI entry and byte extent. The decoded-bank hash is
present for three-root banks and null for resident sources. The report also
retains the source-color word hash, PNG hash, canvas origin and dimensions.
Its source bindings are caller assertions. The report does not certify upload
execution, runtime residency, scene rendering or edited-disc loading.

To change a frame, edit the package's supported image, palette or cell views and
run `frame` with a new output directory. The command creates a read-only
preview outside the package. For editable frames and durations, use
[APNG export](animation.md). If the interpretation hash is stale, export
a new package from the originals with the current executable.

## Qualified source associations

One association comes from observing the US
`BIN/WORLD00/AREA024.EMI#4` cell at payload offset `0x0c51`. Query its logical
record with `--records` and use `--palette` or `--dependency` to follow its known
sources. Entry 5 and entry 6 list that cell in their `uses` fields.

This observation uses two quads with 8-bit texture page `0x0089`, CLUT `0x7c02`
and a preceding zero texture-window command. Entry 5 chunks 6 and 22 match the
VRAM backing of the inclusive UV envelope `U=128..176, V=16..32` at both capture
boundaries. The envelope contains indices `0..31`, selecting entry 6 palette
words `32..63`. Index 17 selects source word 49.

The links are `conditional`. Other selectors can supply different palettes
or textures. This observation leaves open which UVs the rasterizer samples,
whether it samples the `V=32` endpoint and whether VRAM changes between
capture boundaries. It does not assign a character
identity or make a flattened preview editable.
