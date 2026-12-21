# Sprite selection

## Sprite roots

The `sprite_bank::select` library function follows the original US helper at
`SLUS_004.22@0x8014dc08`. Supply decoded bank bytes, a root ordinal, the helper's
selector byte and the image-skip condition from the same consumer observation
or qualified conditional static path. Static qualification does not establish
execution.
The function decodes a supported three-root bank or standalone root before
resolving the selected slot. A standalone payload has root ordinal zero and
keeps every offset in its original payload coordinates. It does not include a
synthetic root table. Its RAM destination does not prove which active entity
selects it.

The main call at `SLUS_004.22@0x8014d868` uses entity byte `0x4b` when entity
byte `0x24` has bit zero set. The call at `SLUS_004.22@0x8014d564` instead passes
its incoming `a0` low byte. The other main branch uses a resident table and is
outside this function.

The helper reads three bytes at `selection_offset + 3 * selector`. Byte zero
selects an image. Byte one selects an animation program. Byte two is copied to
entity byte `0x2a` and controls mirroring. It is not a palette selector.

Pass `skip_image=true` when entity byte zero has bit one set. That path returns
`image=None` and retains the raw `image_index` without dereferencing it. Program
selection still occurs. Without the skip condition, an image index outside its
offset table causes an error. A missing root, an out-of-bounds triple or a
program index outside its table also causes an error.

The result preserves the selected program header address and bounded program
metadata. The original initializer later advances the entity's program pointer
past its two-byte header. This lookup does not initialize or advance playback.

The caller must qualify the valid selector for the root. Bytes that fit the
root extent can still be padding or another unrecognized tail record. This
function does not infer a table count, enumerate valid selectors, make tail
bytes editable or bind a physical source to an active runtime entity. It does
not choose a palette, submit image uploads, establish residency or render a
frame. Conditional image selection cannot be treated as an unconditional bank
or image dependency.

### Edit a selection

Read `selections.json` from the manifest. Each `bof3.sprite-selections/v2`
slot stores the root, selector, image-skip state, image index, program
index and mirror flag. Keep the first three fields, order and row count.
The package checks the image-enabled path even when a live actor could
skip the upload.

Use an existing pair of `image_index` and `program_index` from the same
root. The replacement must have at least as many steps as the original
so an initial cursor still fits. Set `mirror_flag` to zero or one, or
preserve the original value. SLUS at `0x8014C720` tests for zero, so the
stored value 2 also enables mirroring. Changed aliases must agree on all
three bytes. Unchanged aliases leave the edit intact.

The library function `sprite_bank::encode_selections` checks explicit
`SelectionEdit` rows. With `skip_image=true`, preserve the image byte.
Field banks also contain rows outside the known callers. These rows stay
fixed in packages. Battle banks expose the complete table for each root.

| Caller | Editable selectors | Conditions |
| --- | --- | --- |
| PL route update | 0 through 7 | GAME masks the updated direction. |
| PL direction | 8 through 15 | GAME adds eight to a direction in 0 through 7. |
| PLP action | 64 and 65 | ID 0 reads the action byte. Other enabled roles use a fixed call with a selectable alternative. |
| PLP paired direction | 66 through 69 | IDs 0, 3, 6 and 7 add the signed quotient (direction − 1) / 2, truncated toward zero. |
| PLP half direction | 66 through 69 | IDs 1, 5 and 8 shift right by one. |
| PLP alternate direction | 70 through 73 | IDs 0 and 7 add the same signed quotient. |
| PLP saved action | 80 and 82 | ID 0 starts 80 at byte cursor 2 and 82 at zero. |
| START naming figure | 8 through 15 | Only root zero feeds the rotating preview. |
| Battle action | 0 through the last stored triple | BATTLE at `0x800ADB24` and `0x800ADC5C` skips action 255. Check the direct selector or add facing to the action base as the caller does. See also `0x800AEFDC`. |
| Battle facing | 4 through 7 | Slots 576 through 579 use 0 through 3 after Rei transforms. |
| Battle restore | 4 through 7, 24 through 31 and, where present, 48 through 51 | MAGIC131 applies the status poses in order. The last successful selection wins. |
| Transformation | 56 through 63 | Rei and his temporary copies use the two blocks before replacement. Ryu uses the second block. |

A four-entry battle block uses the facing as its low two bits. See
`binding` on the `animation-selection` record for the root, selector and
candidate palette slots. A battle table contains 48, 56, 64 or 84 triples.
It ends at the root boundary or at a single `0xFF` followed by zero padding.
Neither the sentinel nor the padding can supply an image and program pair.

#### Controller and executable fields

Unpack the original PLP archive and edit `party_calls` in `graphics.json`.
Each entry identifies an instruction by byte offset and selects 64 or 65.
Keep the offset and call order. GAME uses one of two dispatcher lists
at `0x801CD1D8` and `0x801CD164`. The selected controller dispatches on the
actor's root and state. Disabled roles clear actor byte `0x12B`.

For a high-bit action, unpack the original `SLUS_004.22` executable.
In `graphics.json`, choose a program already listed for the same
identifier and sprite, or change its mirror flag. Preserve the sprite
ID, command, list position and all-zero rows. The matching AREA
definition supplies the page, group and CLUT. A failed lookup keeps
the previous group, page and palette.

#### Field route conditions

Original `BIN/ETC/GAME.EMI#0` routine `0x801BEE5C` has a route-update path at
`0x801BEFA0..0x801BEFC8` that masks the updated entity byte `0x08` with `7`.
It stores the byte, reloads the scratch pointer at `0x1F800044`, reads that
entity's byte `0x08` and calls `SLUS_004.22@0x8014D664`. The direct wrapper passes
the selector's low byte to `0x8014D54C` and initializes playback with a zero
cursor. Other paths in the routine can pass an unbounded existing byte.

Applying this range to a bank requires the fresh scratch pointer to keep
selecting the route actor and its `0x4C` word to identify the qualified root.
Nested helpers must preserve the relevant saved registers and stack. The
`0xA00`-byte forward copy to `0x800F0800 + 0xA00 * entity[5]` must remain within
valid buffers and must not alias the source, bank, actor, scratch or stack.
These premises qualify conditional edit slots. They do not prove that all eight
selectors execute in every root or assign compass, action or age names. The
entity's image-skip bit still controls whether the image branch executes.

```sh
bin/harness textures unpack out/extracted/BIN/PLCHAR/PL27A.EMI \
  --source BIN/PLCHAR/PL27A.EMI --output out/textures/pl27a-edit
# Edit mirror_flag in the exported selections.json.
bin/harness textures pack out/textures/pl27a-edit \
  --output out/textures/pl27a-packed
bin/harness textures verify out/textures/pl27a-packed \
  --package out/textures/pl27a-edit --json
bin/harness textures unpack out/textures/pl27a-packed \
  --package out/textures/pl27a-edit --output out/textures/pl27a-reopened
```

Use new destinations. Verification exits 1 for this single-file package.
Require `byte_checks_passed` and a verified edited reconstruction. The reopened selection
document reports the packed mirror byte. Image, palette and animation edits can
be combined with this edit before the outer bank is encoded. Other selection
bytes remain protected.

The qualified original incoming context at `SLUS_004.22@0x8014DC14` supplies
selector `5` and entity `0x80145E90`. Its root word points to `0x8007DEE0`,
root offset `272096` in the complete source-bound bank at `0x8003B800`.
The selected triple starts at decoded offset `310043`. Its mirror byte is at
`310045`. This is a preinstruction root-load checkpoint. It does not establish
retired triple reads or stores, other observed selectors, CLUT choice, uploads or
rendered appearance.

### Entry requests

The request passed to `SLUS_004.22@0x8014d6b8` can differ from the final
selector byte. That wrapper masks the request to eight bits. When request bit
`0x80` is set, the main path at `0x8014d6dc` uses the low seven bits to select
a four-byte record through the pointer table at `0x80181c7c`. Entity word
`0x64` selects the table pointer. Record byte two becomes entity byte `0x4b`,
and byte three becomes entity byte `0x2a`. The first two record bytes form an
ID passed to the metadata lookup at `0x8014dd3c`.

Check entity byte `0x24` **after** the request. A high-bit request with
bit one clear flips both low bits at `0x8014d758`. The dispatch at
`0x8014d858` tests the resulting bit zero.

- If set, pass byte `0x4b` to `sprite_bank::select` as the triple selector.
- If clear, pass halfword `0x2c` and byte `0x4b` to `resident::select`
  as the group and program. Field party actions use this path.

Follow the executable's `party-action` links to the matching definitions
and resident programs. The two library selectors expect the resolved
state. Neither replays changes to the entity or the action tables.

### Definition lookup

The metadata helper at `SLUS_004.22@0x8014dd3c` masks `a0` to 16 bits and
selects the first matching definition ID. It uses `a1` for the record byte
offset. Each write destination comes from a fresh load of the scratchpad
pointer at `0x1f800044`. The incoming `a1` does not identify that destination.
The helper also reloads the mutable definition-table pointer between fields.
Combining the resulting page, V base, CLUT selector, depth and group into one
draw state requires stable pointers and destination state across the lookup.
A successful lookup does not establish later resident-program selection.

## Resident banks

The `resident::select(source, group_index, program_index)` library function
follows the resident branch at `SLUS_004.22@0x8014d878`. Supply the resident
payload referenced by `0x801459f0`, the same entity's unsigned 16-bit value at
`0x2c`, and its program byte at `0x4b`. The function validates the recognized
resident layout before selecting a program.

Each 32-bit group offset is relative to the resident base. Each 16-bit
program offset is relative to its group. The first offset gives the table
size in bytes. Offsets may repeat or appear out of order. Each program
and its cells must fit before the next distinct program or the group end.
The reader accepts up to 1 MiB, 65,536 program slots in total and 256
slots per group. Keep any terminal offset separate from the program slots.

The `bof3.resident-animation/v5` document distinguishes three cases.

- `decoded` supplies a bounded sequence with the original step pairs.
- `menu-symbol` supplies the first step, the cell offset and an unused
  pair. In battle group 2 the confirmation callbacks initialize selector
  18 or 19 and queue the cell. They never advance to the second pair,
  which would address a cell beyond the table. Edit the cell or swap the two symbols.
- `unresolved` retains the reason and the entire read-only program span.

`resident::select` returns a `Program` for the first two cases. Calling
`sequence()` on a static symbol returns an error. Missing selectors and
unresolved programs fail selection. Other decoded slots remain usable.
Pass the program, source bytes, even byte cursor and playback mode to
`Program::display`. It returns the queued cell for a static symbol or
the ordered trace through a stop or repeated cursor and step.

Keep slot zero fixed. Move whole program objects between other slots
of a group only when the step counts match. Preserve each physical
offset's multiplicity. Changing one aliased step list changes every user.
A jump edit must select a valid target without introducing an
undeclared direct cell read.

The caller must establish the active resident base and entity together. Table
membership does not assign an action, game direction, playback mode, image or
palette. This lookup does not prove runtime reachability, upload residency or
rendered appearance.

## Trace playback

Call `animation::Program::trace(start, mode)` with a zero-based **step
index**. The returned frames report step, cell offset, byte cursor,
duration in consumer updates and boundary flag. `repeat_from` identifies
the first frame to repeat, or is `None` on a stop. Update frequency
depends on the caller. A duration of zero lasts 256 updates.

Initialization reads the requested pair directly. On later transitions,
`ForwardLoop` and `ForwardStop` follow a duration of at least `0x80` as
a branch once and fetch its target directly. At the end of the table the
first mode returns to step zero and the second holds the last cell.
See the US readers at `0x8014d910`, `0x8014d978` and `0x8014daec`.

`ReverseLoop` at `0x8014da24` reads the preceding pair directly, wrapping
at cursor zero. High durations count down normally. To switch modes
mid-program, use `Playback::advance`. It retains the byte cursor, so the
first reverse transition after initialization reads the same step again.
A forward jump target can fail as a direct cell index in reverse.

For a normal step outside the declared cell table, inspect
`Program::metadata_cells()`. The reader accepts only a bounded alias to
a zero-part cell in the table or the checked effect layout with a lookup
at byte 190 and a zero count at byte 422. Keep the steps, offsets,
lookup and zero count intact. The setup call at `0x8014c6fc` precedes
the part-count test, so an empty cell can still affect draw state.
