# Find and edit graphics

Build [bof3-textures](../README.md#build) and start at the repository root.
The examples use the original US PlayStation release (`SLUS_004.22`) in
`out/extracted`. Keep the source tree available for index freshness checks.
Use a new destination for each index, export and packed result.

```sh
tex=build/tools/rust/bof3-textures/release/bof3-textures
index=out/textures/graphics.json
mkdir -p out/textures
"$tex" categories --json
"$tex" index out/extracted --output "$index"
```

A category describes a game role. One resource can serve several roles.
By default, `query` returns physical resources. Add `--records` to find
individual cells, placements or calls. Use the record's `parent` to find
its archive and `dependencies` to follow the texture and palette suppliers.
A reference can lead to a different archive. Equal payloads in different
archives have distinct IDs.

Check `storage`, `decode`, `pack` and `evidence_status` independently.
Read each dependency's `reason` even when its status is `verified`.
The game can select a different resident bank or skip an upload.
A single archive can leave references to other files unresolved.
Use `unclassified-graphics` to find records without an established game
role. See [Catalog records](catalog.md) for the locators.

## Field, world and terrain

```sh
"$tex" query "$index" --category field-character --source PL27A.EMI --records --kind animation-selection --json
"$tex" query "$index" --category field-character --source SLUS_004.22 --records --kind party-action --json
"$tex" query "$index" --category npc --source AREA000.EMI --records --kind area-actor --json
"$tex" query "$index" --category world-map --source AREA016.EMI --records --kind world-marker --json
"$tex" query "$index" --category world-map --source AREA016.EMI --records --kind sprite-lookup --json
"$tex" query "$index" --category area-terrain --source AREA024.EMI --records --kind surface-word --json
"$tex" query "$index" --category animated-environment --source AREA000.EMI --records --kind environment-control --json
"$tex" query "$index" --category object-decoration --source AREA001.EMI --records --kind object-quad --json
```

For a party figure, inspect the selected root, party record and visual
variant. A party name can refer to several outfits, ages or forms. Follow
[selection rules](selection.md) for the image, program and mirror flag.
The [bank image workflow](bank-image-edit.md) applies to the editable roots.
Keep the original allocation and check which other slots share the root.

For a field command with bit 7 set, check `party-action` in the executable.
The character identifier and command select a sprite ID, program and mirror
flag. Follow the linked area definitions and programs. These actions can
draw from the active area instead of the ordinary character bank.

For an NPC, start with `area-actor`. Follow its guard, ID, definition,
resident group and program to the cell. Check `startup` for a failed
lookup or an initial read outside the group table. Hidden actors can
read state without submitting a packet. Replacing bytes that alias an
initial read can invalidate another actor and causes packing to fail.

For a master, follow `master-interaction` from the local dialogue
directory to the actor, placement or controller. A hidden trigger can
share the interaction with a separate visual effect. For a fairy,
check the local definition and the active village facility. For party
members initialized by a field script, `area-party` identifies the
character, slot and direction within the installed party row.

Follow `sprite-lookup` to the first matching definition in the active
area. The lookup's `condition` identifies the branch or selector source.
In AREA016, controller 14 requests ID 517 and initializes program 0.
Shared GAME calls can target definitions in many areas. Index the full
corpus to see their successful and failed searches together.

### Edit an AREA selection

Find the entry's `graphics` export in the manifest. For AREA001, inspect
the allowed values and current selections with these commands.

```sh
pkg=out/textures/area001-edit
"$tex" unpack out/extracted/BIN/WORLD00/AREA001.EMI --output "$pkg"
jq '.index.resources[13].graphics.choices[] | select(.offset == 631)' "$pkg/manifest.json"
jq '.selections[] | select(.offset == 631)' "$pkg/resources/00013/graphics.json"
```

Change only `value` in the matching row of `graphics.json`. For example,
direction 5 at byte 631 selects mirrored program 1. Keep the field, offset
and order. Reopen the packed output and compare both facings against a
neighboring actor. See [reopen packed edits](reopen-edits.md).

| Field | Effect |
| --- | --- |
| `actor-direction` | Select a direction pair from GAME. |
| `actor-program`, `actor-mirror` | Change the program nibble or mirror bit on a direct request. |
| `controller-sprite`, `controller-mesh` | Set the argument for controller 23 or 48. |
| `sprite-lookup` | Change the ID in an immediate. Choices preserve both executable attributes and enough program slots. |
| `lookup-program`, `lookup-mirror` | Change a regional arrival or direction row while preserving its key. |
| `attachment-program` | Change the local attachment program while retaining its host. |
| `ring-u`, `ring-v` | Move the sampling center of an AREA143 wall ring. |
| `surface-index` | Change the low tile index or the table slot that supplies it. Use the listed alternatives for this row. |

### Terrain and props

Use `area-terrain` for field and battle surfaces. `surface-word` records
identify floor, wall and feature uses. For a prop, follow `object-placement`
to `object-mesh` and `object-quad`. Follow the [terrain and object
workflow](terrain-edit.md) to change UVs, palettes, geometry or transfer
timing. A change to a shared quad affects each placement that uses it.

On the world map, check the marker selector and mask along with the
resident page and later overlay. A marker can change as the player moves.
For water and other animated surfaces, inspect `environment-control` for
timed copies and `area-controller` for code-driven scrolling. The
[terrain guide](terrain-edit.md) covers transfer sources, ticks, tints
and shared coordinates. Supply the timer, flags, camera and buffer state
to replay a particular draw with the Rust `environment` module.

For a terrain draw in a local controller, follow each `surface_reads` site
to its `words` and look them up in `surfaces`. A missing constructor means
the call updates existing packets. An empty selection skips a guarded draw.
The lists include alternatives and repeated reads. Use the site evidence
for the branch or loop that selects them. For a fade, the UVs and palette
stay fixed while the intensity changes.

Edit shared corners in the terrain entry's `surface.json`. The initializer's
`surface-index` choices change which tile a controller uses. AREA106 uses
the selected slot for both the tile and its intensity rate. AREA173 writes
new tile indices into the grid before refreshing live packets. Editing a
grid word changes its initial value. To change a later update, edit the
corresponding initializer table.

## Battle and effects

```sh
"$tex" query "$index" --category battle-character --source BPLD012.EMI --records --kind animation-selection --json
"$tex" query "$index" --category enemy --source AREA003.EMI --records --kind encounter-formation --json
"$tex" query "$index" --category boss --source SCENA00.EMI --records --kind boss-call --json
"$tex" query "$index" --category dragon --source BATTLE.EMI --records --kind dragon-icon --json
"$tex" query "$index" --category textured-effect --source MAGIC120.EMI --records --kind effect-primitive --json
"$tex" query "$index" --category procedural-effect --source MAGIC097.EMI --records --kind effect-primitive --json
```

A battle figure can require a different bank from its field counterpart.
Inspect the party request, action, variant and resident base before editing
the [compressed images](bank-image-edit.md). Personal transformations
and dragon forms can replace a root or change the palette. The current
party, action and facing determine which selectors the consumer uses.
Before a dragon transformation, `MAGIC151` requests facing plus 60 on
Ryu's current root. After the load it requests facing plus four on the
replacement root. In `BPLD27A`, the former selectors belong to root 1
(Ryu). Root 2 (Whelp) ends before selector 60.
For Rei, `MAGIC064` requests facing plus 56 on his ordinary root. Four
temporary entities use facing plus 56, 56, 60 and 60 with palette selectors
123, 125, 124 and 125. Slots 123 and 124 take root palettes zero and one.
Slot 125 holds a generated mask, white in the original. After the transfer Rei uses the
facing itself on the transformed root. The side and root ordinal determine
which of the four replacement banks loads.

To compare Whelp's stored palette with the observed battle CLUT, run

```sh
"$tex" query "$index" --category battle-character --source BPLD27A.EMI --records --kind palette-record --dependency display-palette --json
```

In BPLD27A entry 7, `sprite.json` contains the stored words for root 2,
palette 0 at decoded offset `0x412F0`. Use `display-palette.json` for the
32 staged words at CLUT `0x7BC0`. For active slot 0, `0x80166C48` copies
the palette into `0x80035600` and `0x80039600`. GAME `0x80196B9C` leaves
word 0 intact and sets STP on words 1 through 31 in the second buffer.
The dirty upload at `0x8014E22C` sends this row to VRAM (0,495).

The display view accepts all 16 bits of word 0. Other words must keep
bit 15 set. Packing copies their lower 15 bits and preserves the stored
high bit from the package baseline. To change that bit explicitly, edit
`sprite.json`. Conflicting changes to the same word fail. The
`captured-palette` binding retains the original observation across reopens.

For `frame`, set `"palette_stage": "battle-stp"` in the sprite context to
apply this projection. Supply Whelp root 2, palette 0, palette origin
`[0,495]` and an active slot-zero entity with root pointer `0x8007A80C`,
selector 120, mode 2 and byte `+0x24` mask 4 clear. Omit the field to
sample stored colors.

For an enemy, follow each position in the formation's `templates` to
`encounter-figure`. A null `normal_rolls` excludes the row from the weighted
roll. An ordinary row still has a separate roll and placement check for
each occupied position.

To change an enemy's appearance, edit an `encounter-sprite` selection in the
AREA encounter table's `graphics.json`. Use a value from the same offset in
`graphics.choices`. The replacement must use the same resident group, page,
V base, color depth, lookup attributes and special battle flags. The
palette can change. For example, changing AREA003 entry 10 at offset 366
from 50 to 212 affects both uses of template 2 in row 7 and every other
row using that template. Weights, positions, statistics and dispatch
numbers stay fixed. To change the shared image, edit its linked texture
or animation instead.

For a scripted fight, follow `boss-call` to `boss-mode`, then
`scripted-formation`, `encounter-template` and `host-actor`. Check
`candidate-mode` for excluded routes. Edit the host's listed program,
direction or mirror field to change its initial appearance. AREA024 mode
1 uses positions 6 and 7. In entry 14, offsets 6250 and 6262 control
the first host's program and mirror bit. The field actor also uses these
values. Later battle callbacks can change the pose. Follow
`replacement-of` for classes that reuse a live host's graphics.
A missing host skips the copy and supplies no new sprite.

### Enemy pose scripts

Follow `pose-script` from an encounter to its `enemy-pose` tables.
Each table lists its writers and original bytes. Follow `pose-source`
to find the sprite definitions or party selections used by the table.
An inactive copy has no editable fields. For example, the common
enemy script is active in both BATTLE files. The boss archives use
their own scripts.

Two `graphics.json` fields share each editable byte. Select by **both
offset and field**. `enemy-program` holds the low seven bits and
`enemy-mirror` holds the high bit as 0 or 1. Changing the mirror alone
keeps the program and cursor. The usual action offsets are 0, 2, 4, 6
and 8. BOSS055 also uses 10. MAGIC001 can read the overlapping pairs
at 10, 11 and 12 in BOSS002.

| Facing | Byte selected | Mirror flag |
| --- | --- | --- |
| 0 | Action offset | Stored bit |
| 1 | Action offset | Inverted bit |
| 2 | Next byte | Stored bit |
| 3 | Next byte | Inverted bit |
| Other | None | Unchanged |

For example, in BOSS001 entry 13, set `enemy-mirror` at byte 2428
to 1 to reverse the first two facings of Gary's initial pose. Leave
`enemy-program` at 25. In BOSS013 mode 16, the party switch can use
selector 17 from root 1 of PL012, PL015 or PL016. Edit that selector
in entry 3's `selections.json` to change one bank. Editing the script
in BOSS013 affects every matching bank. The script writes the final
mirror even when the program stays the same.

### Multipart boss poses

Follow the mode 55 encounter in AREA198 to `boss-part`, `part-sprite`
and `part-anchor`. The seven children use three sprite definitions.
BOSS055 entry 16 holds the program numbers and offsets. AREA198 holds
the animation, texture and palette.

In `graphics.json`, each `part-program` byte selects a program for one
pose. Check the part before choosing a program. Sprite 780 contains both
head and wing cells. At offset 18, changing 5 to 3 selects a different
head motion. Choosing 0 there puts wings in place of the head. View
the assembled frames after changing a shared program.

`part-x` and `part-y` move one child relative to its parent. The editor
allows up to 320 pixels left or right and 240 up or down. Store a negative
value as 65536 plus the signed offset. For example, setting offsets 7384
and 7386 to 65488 and 65471 moves the head 12 pixels right and 8 down at
native scale. `boss_part::position` takes the parent coordinates and
optional signed 16.16 scale factors. `boss_part::selection` returns
`None` when the child retains its program.

### Battle digits, labels and dragon icons

Query `hud-digit-small`, `hud-digit-large` and `hud-label` for the page,
source rectangles and spacing in each battle archive. Use the record's
parent to locate `graphics.json`. The battle and boss files have separate
copies of the draw routines. FIRST entry 3 supplies their shared artwork,
and entry 8 supplies the palette. Edit every copy where the new layout
should appear.

| Selection | What an edit changes |
| --- | --- |
| `hud-u`, `hud-v` | Move the strip origin. The last selector must still fit in the 256 × 256 atlas. |
| `hud-width`, `hud-height` | Resize small digits or labels. The fixed horizontal spacing in the source is six pixels for small digits and 24 for labels. |
| `hud-side` | Resize both dimensions of a large digit. The source spacing stays at eight. |
| `hud-advance` | Change the horizontal step on screen, including the step for a space. |
| `hud-label` | Select a label for queued state 1 or 2. The original order is 2 (Guts!), 1 (Max!), 0 (Miss!). The instruction for state 3 always passes zero. |

`hud::Strip::draw` formats small and large values with minimum widths
of four and three. Small value `0xffff` uses the format byte `0x3a`,
which selects the question mark. Large value `0xffff` displays 65535.
`hud::Slot::draw` takes the slot after its phase handler. Scratch flag
bit zero enables the draw. For state zero, phases below three roll
digits and later phases show the stored value. States 1 through 3
select labels and all other states skip the pass.

In the battle resident bank at `0x800f0800`, group 0 supplies strike
animations, group 1 supplies symbols and group 2 supplies dragon menu
stones. The confirmation symbols use `menu-symbol` selectors 18 and 19.
Edit the referenced cell in `animation.json`. The symbols can trade positions.
Keep both pairs fixed. The stones use the 8-bit sheet in BATL_DRA entry 0 with
palette entry 1.

For the Data and Best lists, follow `dragon-icon`. The draw calls at
`0x800b11dc` and `0x800b1908` use the low five bits of the fourth byte
in the stored combination. A byte of `0xff` skips the row. For the
supported selectors, read the remap at `0x800b6d68` to find the 40×24
rectangle in BATL_DRA entry 2 and its 16-word subpalette in entry 3.
For example, selector 0 uses rectangle 2 at `(80,0)` and words 32..47.
Check the other selectors that use the same rectangle before editing.

In the battle logic entry, change a `dragon-icon` selection in
`graphics.json` to an index from 0 through 13. For example, changing
byte 132456 from 2 to 7 moves form 0 to (40, 24) and selects words
112..127. Form 9 still uses index 2. `dragon-width` and `dragon-height`
crop all list icons in this code copy. They preserve the 40 × 24 grid.
`hud::list` reads a three-row window of a six-row history or twelve-row
saved list. The stone menu uses its own page and confirmation state.

### Battle effects

Use `effect-dispatch` to trace a command or grouped key to its handler.
An empty slot means the action uses resident code. Inspect the disposition
for the required boss or battle state. A row with both key lists empty
is stored outside the command mappings.

In MAGIC038 entry 3, change an `effect-program` value in `graphics.json`
to select one of the ten musical symbols in entry 4. Keep all sixteen
indices in order. For example, change the first value from 0 to 9 to
replace the first clef. Check the other uses of program 9 before changing
its cell. Page 29 uses entry 5 and the first sixteen colors of entry 6.
The object starts with mirroring off.

For KAIZAR, edit the selected form's palette in entry 2. Every fourth
active update copies nine words to indices 33 through 41 and sets STP.
The ten source blocks start at index 33 and end at 122. Check the whole
cycle. A change to one block can disappear on the next update.

An `effect-primitive` describes a GPU construction site. Check its source,
page, CLUT and draw conditions. For MAGIC120, edit the selected upload
and [palette](palette-edit.md), then compare before, during and after
the cast. The handler sets STP on words 1–15 and 33–47 in row 506.
It copies words 17–31 directly and clears words 0, 16 and 32.

Use the following fields in `graphics.json`. Keep each selection at its
original offset. The selection value replaces the input to the draw.

| Source | Field | Allowed values and shared uses |
| --- | --- | --- |
| MAGIC003 entry 3 | `effect-palette-x` | Choose 16, 32, 80 or 96 independently for the four wheel outcomes. |
| MAGIC223 entry 3 | `effect-palette-x` | Command 224 accepts 0 or 16 across all four phases. Command 223 always uses 0. |
| BATTLE entry 15 | `badge-u`, `badge-v` | U 0 or 64 accepts V 0, 8, 16 or 24. U 128 requires V 0. Check every linked spell and archive copy. |
| MAGIC064 entry 3 | `mask-red`, `mask-green`, `mask-blue` | Set each channel from 0 to 31. Both masks share this color. The packer preserves the high bit and the transparent first entry. |
| MAGIC064 entry 3 | `tile-u`, `tile-v` | U 0 or 88 and V 0 or 80 select the top left of an 80 by 72 tile. |
| MAGIC109 entry 3 | `copy-x`, `copy-y` | Each of the four directions accepts X 92 or 228 and Y 92 or 168. The initial 4 by 4 copy keeps its original actor position. |

The battle code draws each status badge as two adjacent pieces. Their
combined width is 48 pixels. After the delay, the height grows from 1 to 8
and holds through tick 27. The draw stops on tick 28. Follow the
`effect-badge` record to its callers, upload and CLUT.

### Inspect generated effects

Use `generated::transformation` with the decoded Rei bank, its resource,
the MAGIC064 code bytes and a `CastingActor`. The returned 192 by 256
word image starts at VRAM (832,256). It assumes all four copies were
submitted in their ordinary drawing state. Supply the allocated tint
selectors when status bit 0x80 takes effect. The mask colors stay fixed
under this tint. `generated::layers` returns the source rectangles, blend
pages and intensities in submission order for even phases 0 through 128.
Edit the bank or the generator inputs to change this page.

For MAGIC109, call `generated::ScreenEffect::frame` with the code, tick
and current buffer. Supply the initial direction of rotation from work
byte 0x0B. A skipped or finished effect returns `None`. Apply each
accepted `copy` to the same `Vram`, with intervening writes in GPU order.
Use `Warp::quads` with the full US executable for the signed ring positions,
UVs and intensities. Tick zero only seeds the page. At some radii a vertex
can address one word past the current copy. Keep that word's earlier
writer. The bottom of the source square can also extend past row 239
of a buffer. Clipping the copy to the visible screen loses those words.

### Scenario lighting and direct color

Edit entry 0 in `graphics.json`. Each setting takes a value from 0 to 255.

| Scenario | Setting | Affected vertices |
| --- | --- | --- |
| SCENA08 | `strip-light` | Inner edges of the wavy strips |
| SCENA08 | `fan-light` | Inner edges of the expanding or contracting fan |
| SCENA15 | `ghost-light` | Upper pair during the pulse. The two fades keep their own levels. |

Use `scene_effect::Ripple::start` with entry 0 or 6 and the 64 low bytes
from the random calls in order. Entry 10 takes an empty slice. Call `step`
once per draw update with the overlay, full US executable, projected center,
buffer, next random byte and signal at 0x80146864. States 2 and 8 wait
for signal 11. Apply returned copies in order before the quads. Keep VRAM
between steps. The halves at (832,256) and (832,384) are 64 words wide.
The left strip's U=64 endpoint reads outside the copy.

For SCENA15 use `scene_effect::Ghost::new` with area 173 or 174 and the
allocated actor index. Supply a 192 by 256 word image starting at (832,256).
Call `clear` for the accepted setup tile and `actor` for each accepted
actor draw in queue order. Frame origins are relative to the anchor.
Preserve prior contents when a submission is skipped. Pass the projected
center to `quad`. Pulse takes the phase byte before the increment.
Both fades take a zero-based tick from 0 to 55. The direct-color page is
0x13D. Edit the linked sprite, palette or lighting to change these draws.

### Indexed scenario draws

Edit `graphics.json` in entry 0 of the scenario, or entry 13 of AREA049.

| Source | Field | Effect |
| --- | --- | --- |
| SCENA00, SCENA04, SCENA08, SCENA10 and AREA049 | `effect-palette-x` | Select a 16-color bank on row 483. Use multiples of 16 from 0 to 240. |
| AREA049 | `scene-clut` | Select bank 0 through 15 on the same row for the second flash. |
| SCENA12 | `panel-light` | Change the intensity of all four parts together from 0 to 255. |
| SCENA15 | `scene-u` | Select U 0 or 24 separately for AREA173 and AREA174. |
| SCENA15 | `scene-light` | Set the common intensity from 0 to 255. |

Pass the overlay, constructor site, area, frame counter and absolute
projected height to `scene_packet::indexed` after checking the controller
state. A skipped area or frame returns `None`. Apply `quad.sampling()?.uv`
to each interpolated coordinate. The SCENA00 strip and SCENA12 panel
repeat a 16 by 16 tile starting at V 240. Use `sampling::sample_bank`
with `quad.colors()?` for the selected bank, including the 32-color
palette on the SCENA15 eight-bit page.

### AREA174 particles

In SCE15EF1 entry 0, set `particle-cursor` to an even byte offset from
0 to 36 for party member 4 or `particle-pose` to direction 0 through 7
for member 2. The resident actors use their current cells and palettes.

Keep a `particle::Capture` and a 192 by 256 page at (832,256) across
updates. Call `allocate` when the controller tries to acquire a clone.
It returns the wait in ticks. On success, submit the current resident
frame or the result of `Effect::party_frame` with the decoded PL247 bank.
Call `draw` only for accepted submissions, in draw order. A reused slot
can supply a different frame. Apply intervening writes before `readback`.
Pass one projected center per scan half. `Burst::new` takes the resulting
pixels and a function that supplies the random values in call order.
Each update returns the visible one-pixel tiles. Edit the source pose,
artwork or palette to change their colors.

Use `sampling::sample` to look up a texel in the supplied VRAM and
palette state. It reports the source word and, for indexed pages, the
index and staged color. A missing writer fails the lookup. These helpers
describe inputs to GPU packets. A final blended screen image also depends
on the other packets and the framebuffer at submission time.

`procedural-effect` includes untextured
draws. These have no local texture to replace. A missing local image alone
cannot tell you whether an effect is procedural. It may reuse a resident
page, generate texels or copy the framebuffer.

### Map copies and palette choices

Inspect the controller's `page-writer`, `texture-source` and `palette` links
before changing a moving surface. Apply the AREA upload, the admitted terrain
transfers and the controller copies in order. A skipped move leaves the previous
words in VRAM. Edit the source pixels in the owning texture. A copied rectangle
has no independent pixels to pack.

Use the listed choices in the initializer's `graphics.json`.

| Field | What the engine reads |
| --- | --- |
| `strip-frame` | AREA042 and AREA048 select an eight-word column in a timed sequence. |
| `copy-frame` | AREA103 reads one little-endian pair of X and Y offsets for both destination slots. The split scroll reads a separate rectangle at (368,416) after the linked terrain transfer. |
| `band-y` | AREA173 selects the source row every sixth tick. The lower-band path first copies the lower band to the upper one. The upper-band path skips this step. |
| `controller-clut` | A fixed draw reads a packed CLUT. The choice list reflects the available palette slots and color depth. |
| `effect-palette-x` | AREA075 reads the palette's X position in words, in steps of 16. |

Use `controller_copy` to replay transfers and `controller_texture::direct` to
select the page, CLUT and texture window by draw address and choice. AREA189
uses a loop index for the two sky layers. AREA199 reads eight table rows for
its panorama. Changing a fixed draw's palette leaves those selections intact.

## Fonts, interface, portraits and minigames

```sh
"$tex" query "$index" --category font --source FIRST.EMI --records --kind glyph-8x12 --json
"$tex" query "$index" --category interface --source FIRST.EMI --records --kind hand-cursor --json
"$tex" query "$index" --category interface --records --kind row-icon-slot --json
"$tex" query "$index" --category portrait --source BATE.EMI --records --kind portrait-selection --json
"$tex" query "$index" --category minigame --source COMMU02.EMI --records --kind casino-card --json
```

Follow the [shared glyph example](glyph-edit.md) to edit FIRST. Ordinary
glyphs, compact glyphs and extended symbols can refer to overlapping words.
Check the HUD digits and labels, windows, cursors and other consumers of
the same atlas. The text tool owns character codes and text layout.

For a portrait, select entry 8 in START or entry 0 in BATE, SHISU,
SHOP, STATUS or SISYOU. In `graphics.json`, each group of four selections
describes one of twelve 40 × 48 rectangles on page `0x1e`. Set
`portrait-u` to 0–216, `portrait-v` to 0–208, `portrait-palette` to
0–15 and `portrait-row` to 1 or 2. The encoder preserves the low
nibble of the palette byte. Selectors 0 and 9 initially share a rectangle.
Moving one selection leaves the other in place. Editing that rectangle's
pixels affects both.

Use `portrait::draw` with the archive path, logic payload and caller state.
Party and comparison readers switch 4 to 11 at signed scenario values
of 8 or more. SISYOU uses the low seven bits of the master state and
keeps 4 only for 5 and 12. Save slots read the selector directly and
skip 255. Selectors beyond the table return an error.

Install the completed archive in order, then call `portrait::stage`.
FIRST entry 12 covers entry 4 before the bootstrap completes. START
entry 3 supplies a new page and uses FIRST palette entries 9 and 10.
Other menus supply the page in entry 1 and rows 481 and 482 in entries
3 and 4. SISYOU restores only row 482. Trace the last active row 481
before editing colors for selectors 6, 8 or 11 there.

For an equipment, item or ability row, follow `row-icon-slot` to the
calling archive and entry. Change `row-icon` in its `graphics.json` to
0–22. A local slot edit leaves the other tables alone. To replace the
shared pixels instead, edit the eight-by-eight cell in FIRST entry 3.
Selectors 1, 3 and 15 use CLUT 0x780e. The others use 0x780c.

`row_icon::Request::draw` takes GAME entry 0, the caller payload and
the table's first byte offset. Items use the low four bits of their
gameplay class. Abilities use the first set bit of the low nine bits,
or slot zero when all nine are clear. `row-icon-input` identifies those
fixed attributes. Equipment slots run from 0 through 5.

Query `menu-list` for the caller, condition, flags and pieces. In the
calling entry's `graphics.json`, `menu-x` and `menu-y` store signed
eight-pixel steps as bytes. For example, 255 moves a piece left or up
by eight pixels. `menu-sprite` selects 0–61 on page 0x1e or 0–52 on
page 0x1d. The end marker and direct calls stay fixed.

To change a shared rectangle, query `menu-rectangle` in GAME entry 0.
Review its callers before changing `panel-u`, `panel-v`, `panel-width`
or `panel-height`. The rectangle must fit inside 256 by 256 texels.
Use `menu::Call::selected` and `menu::list_flags` with the caller state,
then `menu::pieces` and `menu::sprite` to read the edited tables.
START and STATUS use `menu::status_marker` for the separate draw of
rectangle 44 at CLUT 0x784c. SISYOU retains the previous row 481.

Query `panel-call` for a frame and follow its `texture-window` edge to
FIRST entry 3. The source repeats the 16 by 16 texels at (0, 240).
`panel::Call::draw` takes position, size, the input specified by the
call's style and the saved bank (0–3). Use the original panel bytes,
character row, argument or GAME entry 0 for that input. The equipment
path reads the item class, item ID and character bit. Keep the
`equipment-mask` bytes fixed because they also control gameplay.

The four high style bits trim individual edge corners. The low nibble
selects dim lighting at 1 or the translucent half of the bank at 2.
The shop wrapper forces bank zero. Follow the call's palette or stage
edge to the active row 481. Widths of 256 or more split the interior
into two draws. Apply `panel::window_uv` after interpolating each
quad's texture coordinates.

For a `scroll-call`, pass the position on screen, one mark byte per
list entry, first visible index, visible count and track height to
`panel::scroll`. The list must contain 1–255 entries. The reader
draws marks for nonzero bytes, then stretches an 8 by 7 patch from
page 0x1d over the thumb. Its top rounds to the nearest pixel and
its height rounds down.

Use `facility::manager_source` to distinguish the resident manager in
AREA175–185 from the COMMU00 reload. Follow `facility::step` through
the request, transfer poll and palette stage before entering a facility.
A wait, a return to mode 6 or a skipped transfer leaves the old pages
in place. Music and labels keep the incoming page at (896,256). Edit
job icons, window pieces, the music meter or queue pieces through
`graphics.json` in the selected logic entry. A repeated fill shares one
selector across four columns.

In AREA030, AREA089 and AREA129, edit fishing sprites, cursor phases and
strips in entry 4. Entry 5 selects the scrolling backdrop palette.
`fishing::catch` uses sprite 2 as stored only for catch 255. Identified
fish supply their own coordinates and colors. For sprite 13, apply
`fishing::bowl_copy` to VRAM when the layer 5 move runs on entry.
The bowl shows a direct-color crop of the selected framebuffer. Later
frames reuse that copy. Keep indexed pieces on page 0x1d below the
copied region, starting at V 120.

Casino modes 0 and 1 request COMMU02. Edit `casino-panel` in entry 8.
Both use pieces 0–8 for cash and pot. Mode 0 also uses labels 9–10,
and mode 1 uses board pieces 11–17. `casino::card` draws faces 1–9
with CLUT 0x7bc9 or back 255 with 0x7bc8. `casino::sheet_sample`
also exposes the patterned face at (0,0) and the blank at (96,40).
Neither is dealt. The patterned face shares indices with the back.
Mode 2 skips cards and wager panels.

Mode 3 replaces the card sheet with COMMU02B entry 0. Edit its window,
portrait and frame tables in entry 7. `casino::frame` returns offsets
in pixels. The two logic entries contain identical
tables, including dormant rows. Edits stay local to the selected archive.

## System screens and save icons

```sh
"$tex" query "$index" --category system-screen --source SCENA17.EMI --records --kind ending-fin --json
"$tex" query "$index" --category save-icon --source START.EMI --records --kind save-icon-frame --json
```

Edit title rectangles in GAME entry 1 through `graphics.json`. A crop
must fit the 256 by 256 page. A wide crop can include nearby artwork.
Selectors 0, 6, 17 and 18 have no US draw caller. Keep those bytes
unchanged. `title::Title::frame` returns the sprites in submission order
after DEMO loads. Pass the gated Start event and the fade completion
flag. Check `step()` for the handoff to Start or the attract sequence.

For `title::Attract`, apply the SCENA16 area callback and current display
flag before reading the sprite. AREA004 entry 14 supplies the logo.
AREA031 hides it. AREA002 can reuse those pixels with its own entry 11
palette, even when both original palettes have the same colors.

In BATL_OVR entry 0, edit the game-over sprites and six party positions
in `graphics.json`. The two right-hand sprites share X and width. The
upper pair share Y. The lettering must start at X 32 or later so the
wipe can begin 32 pixels to its left. Packing updates the mask and its
stop position together. Cropping can cut through the last letter.
`loss::regions`, `loss::reveal` and `loss::pose` return the source
rectangles, wipe geometry and party selection. Step zero is the initial
counter and the first wipe submission uses step one. After the lettering
appears, pass the input word to `Stage::game_over_input` to gray the
active rows 506 and 495. The base colors stay intact.

In SCENA17 entry 0, `ending-advance` changes a glyph's horizontal
advance. Check the whole roll with `ending::roll`. A change can shift
every later glyph on a line, including its logo. The reader visits 16
rows before testing the top row for the stop marker. The final visible
logo follows that marker in the pointer table. The last offscreen row
reads bytes from the next routine. These bytes and the pointers stay
fixed. Edit the glyph pixels in entry 2 with the 4-bit index plane and
the corresponding palette in entry 4.

The logo uses `ending-clut`, V, width and height. Changing its width
updates the advance. FIN uses entry 1, the 8-bit index plane and palette
entry 3. Edit its X, Y, width and height through entry 0. Packing
synchronizes the four callers. The ENDKANJI reload replaces the two
font pages while FIN remains available. `ending::capture` takes a
populated display buffer for the two direct-color background sprites.

Follow `title-region`, `start-label`, `game-over-region`, `attract-logo`
and `ending-fin` dependencies to the uploads active in that scene.
The title, menu and attract sequence can use different writers. The
ending also uses its own glyphs. For an indexed region, edit the index
plane and the selected CLUT. For direct-color words, retain the high
bit and use the exact word representation. A 16-bit view of an upload
alone does not establish that the game draws it as direct color.
Streamed video stays with the media tool.

The US boot path starts SLUS and plays CAPCOM30 through LOGO.EXE.
After clearing VRAM it requests FIRST, GAME and DEMO. Reset returns
to FIRST. These paths have no warning draw. The US inventory lacks
the European `WARNING.EMI` file and any entry matching its raw 320×240
layout. See `physical.regional_screen_check` in the coverage report.

To change the icons written into US saves, edit SHOP entry 8. Change
the three 16×16 `save-frame-N.png` index planes and the 16 palette words
in `words.json`. Keep the PNG palette unchanged. The writer uses mode
`0x13` and copies the palette to header offset `0x60`, followed by
frames 0, 1 and 2 at `0x80`, `0x100` and `0x180`. Verification reads
back all four ranges, including bit 15 of each palette word.

START entry 9 has a separate copy. START uses the card routines for
reads. Loading SHOP replaces that copy in RAM. Edits to START alone
leave SHOP saves unchanged. Creating saves, updating directory entries
and checking BIOS playback belong to the emulator workflow.

## Pack and check an edit

For a single archive, use its exact path inside the original disc tree.
For edits to several archives, unpack the full root in one operation.
Keep the manifest, original bytes and derivative previews unchanged.
The manifest's `exports` list gives each editable path by resource ID.

```sh
"$tex" unpack out/extracted/BIN/ETC/FIRST.EMI --source BIN/ETC/FIRST.EMI --output out/textures/first-edit
```

Apply the intended edits, then use a new output directory.

```sh
"$tex" pack out/textures/first-edit --output out/textures/first-packed --json
"$tex" verify out/textures/first-packed --package out/textures/first-edit --json
```

Check `byte_checks_passed`, `edited_reconstruction` and `unrelated_bytes`.
Each EMI table entry caches the first four bytes of its payload. When
you edit a payload, the packer refreshes that copy at file offset
`0x18 + 0x10 * entry`. An unchanged payload retains its original table
bytes. Verification checks the expected table updates and preserves
the gaps between entries.

Reopen the result with the [edit package](reopen-edits.md). Verification
exits 1 for this single archive. Only a complete corpus with passing byte
checks and strict coverage can exit 0. The optional observations in
`coverage.runtime` describe specific past runs.
An emulator is optional. Offline images cannot establish actual load order,
blending or playback timing.

## Review appearance

Start with the [reopened glyph comparison](glyph-edit.md#compare-the-reopened-glyph).
Record the source ID, file hashes, consumer, palette, anticipated change and a
control region before editing. Change one property and reopen the packed
result. Compare the original, reopened and difference views at the same scale.
Check every known use of a shared palette or tile. Verify transparent pixels
and STP against the source words because a background can hide differences.

For sprites, use a common canvas, anchor and part order. Keep the [draw
context](composition.md) fixed except for the property under review. Lay out
animation steps in program order and check the decoded durations, cell
references and loop target. Record the commands, images, findings and limits
alongside the verification report. Reject unexplained differences even if all
bytes match the intended edit. Keep uncertain cases open until the source and
draw context support a conclusion.
