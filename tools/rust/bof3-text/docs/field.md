# US field storage and text boundaries

[Field qualification](../crates/bof3-text/src/qualification/field.rs) runs only on
original US archives that match the disc inventory. It checks the raw transfer mode,
entry index, load address, size and first word against the EMI descriptor. GAME
entry 0 requests slot `683 + area` at `0x8019FBA8`. With the ordinary raw load
path enabled, SLUS `0x80162B08` reads the descriptor and `0x80162C14` copies the
payload. All offsets below are relative to that payload unless a different base
is given. Ranges exclude their upper endpoint.

The [texture reader](../../bof3-textures/docs/byte-ranges.md#area-surface-field-coverage)
supplies individual graphics reads. Text coverage keeps those records and fills
only the remaining spans that pass the storage checks below. Physical allocation
does not imply every selector runs, every cell renders, or edits are safe.

## Surface and attributes

The 48-byte header at `0x80104000` starts with byte width and height. Set
`N = width × height`. The following offsets are little-endian halfwords in
four-byte units. The [surface reader](../crates/bof3-text/src/qualification/field/surface.rs)
checks all boundaries in physical order.

| Header bytes | Stored fields and consumers |
| --- | --- |
| 0–3, 20–21 | Heights occupy `4N` bytes from offset 48. The walk grid at header +20 takes `N` bytes. The tile grid at +2 takes `2N` bytes. Both grids end with zero fill to the next word. SLUS `0x80154094`, `0x80154294` and `0x80154ABC` use these planes. |
| 4–19 | The tile grid ends immediately before the packed floor and wall words. Tile ID zero reserves a zero word. South and east walls can follow a floor at `0x8015438C` and `0x801543BC`. Four pairs of coordinate arrays start at the eight header offsets. SLUS `0x80155560` uses bits 28–29 to choose a pair, then mode bit 11 and an eight- or eleven-bit index to read four or eight bytes. Each indirect lookup must fit its own array. |
| 22–31 | Bytes 22–25 are clear. Setup `0x801583BC` writes two color halfwords at +26 and +28. SLUS `0x80154064` and `0x80154FDC` test +30. This field is zero or a negative multiple of 16 in the US images. |
| 32–35 | SLUS `0x80157F98` and `0x801584CC` dispatch setup and control commands through `0x8017F8F0` and `0x8017F8FC`. Byte 2 counts words including the header. Setup C0–C2 uses three words for palette fades, colors or floor replacements. Control 80–83 covers timed palette moves, gradients, timed image moves and packed rectangles. |
| 40–41 | SLUS `0x80158040` walks condition groups. Each count excludes its header. At `0x801576FC` commands 0 and 2 take two replacement words, commands 1 and 3 take one. A command gives Y, X, part flags and opcode. |
| 36–37 | SLUS `0x80158B64` indexes feature groups. Their word counts include the anchor. At `0x80155D18` byte 3 selects a handler from `0x8017F668`. Each feature has a separate byte count in words. |
| 42–43 | The optional signed plane ends at the payload boundary. It contains exactly `N` bytes if present. See `0x80154B84` and `0x80155038`. Bytes 38–39 and 44–47 of the header are clear. |

Each of the setup, control, switch and feature lists ends in its own zero word.
Feature handlers `0x80156000`, `0x8015707C` and `0x80157358` consume 20-, 32-
and 24-byte quad records. The last layout has two extra header words. Timed
quads and billboards at `0x80156C18` and `0x801579A8` use a period, frame count,
sorted tick bytes and word alignment before their four- or eight-byte frames.
The remaining supported decorations fit in a single selector word.

The sibling allocation at `0x80032000` contains 5,000 bytes. GAME entry 0
`0x801C6FD4` bounds X and Y using the surface header before computing
`y × width + x`. Even positions read the high nibble at `0x801C7038`, odd
positions the low nibble at `0x801C7050`. The unused low nibble of an odd
grid and all storage past its last byte must be clear.

## Resident animation

SLUS `0x8014EBE4` and `0x8014EBEC` publish `0x800D3800` and `0x800E3804`.
The latter follows a one-byte count and three alignment bytes. At
`0x8014DD6C` the lookup scales the record index by eight. The halfword
read at `0x8014DDCC` supplies only its low byte to `0x8014DDD4`. Its high
byte must be zero.

[Animation storage](../crates/bof3-text/src/qualification/field/animation.rs)
uses root-relative u32 group offsets and group-relative u16 program offsets.
The first offset in each directory gives its byte length. SLUS `0x8014D878`
performs both lookups. Shared programs occupy storage once. A program starts
with cell and step counts, then two bytes per step, then table-relative u16
cell offsets. The first cell follows the table exactly. Each cell starts with
a part count followed by five bytes per part, including the control, position
and texture coordinates. See `0x8014D928`, `0x8014DBFC`, `0x8014C6F8` and
`0x8014CD8C`. Every cell must end at the next offset. Programs align to two
bytes and groups to four with checked zero fill. This includes unselected
cells and preserves the fishing maps' existing aliased lookup inside the
first cell.

## Encounters

At `0x800E4000`, eight nine-byte rows hold eight template IDs or vacant
`FF` slots and a final weight. GAME entry 0 `0x801C6A7C` draws from 1–16
and accumulates weights at stride nine. Rows may have weight zero.
`0x801C6184` and `0x801C6AEC` select the formation. The eight templates
start at +0x48 with stride 0x88. BATTLE entry 15 `0x800AC704` searches
these slots. Every nonempty ID must select a populated template.

Only template bytes `[0,8)` belong to the [monster name reader](../crates/bof3-text/src/readers/monsters.rs).
`0x800AC270` copies this field. The remaining storage stays outside the
name allocation even in a vacant slot.

| Template offset | Numeric storage and readers in BATTLE entry 15 unless marked |
| --- | --- |
| 08–2B | Identifier, flags, byte and halfword parameters, including the lookup at `0x800ABEB4` and the copy at `0x800AC2B8..0x800AC4D0`. Bytes 0B–0D are clear. |
| 2C–33 | Two four-byte item records at `0x800AC3F4..0x800AC42C`. |
| 34–73 | Four 16-byte rules. Dispatch at `0x8009BC10` and `0x8009C04C` uses a selector and passes parameters to `0x8009C994`. Its loop reads the final eight bytes at `0x8009CBFC`. |
| 74–87 | Parameters at `0x800AD120..0x800AD1F8`, `0x800AC4E8..0x800AC5A8`, `0x800AC3D0`, GAME entry 0 `0x801C6308` and `0x801C6314`, then `0x800AC654`, `0x800AC670`, `0x800B004C` and `0x800B010C`. |

## External meshes and the AREA049 effect

Entry 13 at `0x80117000` has two layouts. For check words FC–103, the
[auxiliary reader](../crates/bof3-text/src/qualification/field/auxiliary.rs)
uses the same archive's entry 14. The SLUS table at `0x8017F974 + 4 × area`
gives its directory address. GAME entry 0 `0x801A6948` and `0x801A6D24`
read directory +8 and select an eight-byte mesh. SLUS `0x8015ACD0` binds
the pointer at +4 and `0x8015AD78` sign-extends the count byte.

| AREA | Directory offset | Mesh table offset | Mesh count | Physical quads |
| --- | --- | --- | ---: | ---: |
| 067 | 2740 | 2640 | 4 | 149 |
| 077 | 3ED0 | 39C0 | 3 | 44 |
| 104 | 3E20 | 3E08 | 2 | 36 |
| 108 | 3728 | 3698 | 3 | 116 |
| 121 | 3B70 | 3B50 | 2 | 81 |
| 135 | 3E68 | 3DAC | 6 | 101 |
| 145 | 3050 | 3000 | 3 | 147 |
| 173 | 2CD0 | 2C94 | 1 | 70 |

Directory and table offsets are hexadecimal relative to `0x801F2C00`.
Mesh lists cover every quad after the check word. AREA077 shares one quad,
and both AREA104 rows use the same list. SLUS `0x8015AF10..0x8015B238`
reads a palette halfword, four XYZ triples, a normal and four UV pairs,
then advances by 40 bytes.

Check word 104 selects the AREA049 code image. GAME entry 0 callback
cells `0x801C7E20`, `0x801C7E28`, `0x801C822C` and `0x801C8254` select
`0x80117004`, `0x80117610`, `0x80117A30` and `0x80117BF4`. Direct calls and
the thirteen handler words at `0x8011818C..0x801181C0` account for the
instruction bodies and delay slots from +4 to +0x118C. The tail holds
two coordinate pairs, two flag bytes with alignment, two rectangles and
the work cursor. See `0x80117C78`, `0x80117D00`, `0x80117D24`,
`0x80117EC0..0x80117F10` and `0x801172F4`.

## Fishing companion

AREA030, AREA089 and AREA129 share entry 5 at file offset `0x3E800` and
load address `0x800F5000`. The only local string is the five-byte
`*%2d` format including its terminator at +8. Preserve the alignment
bytes `64 72 0D` between that terminator and the first instruction.
Entry 4 calls `0x800F500C` and `0x800F7094` at `0x801E0C28` and
`0x801D89A0`. Direct calls and the four dispatch groups cover the
instructions through the return delay at `0x800F71EC`.

The eleven handler pointers occupy `0x800F71F0..0x800F721C`. Preserve
the following 16 bytes verbatim. Their purpose is unknown. The local
text paths never select them. The calls to `0x8014F800` pass strings from
the `0x80010000` bank, the `0x8001A000` bank through `0x801502D0`, or GAME
names through `0x80165D48`. The six format calls to `0x8017E3F4` use
`0x800F5004`, and the calls to `0x80150098` use the resulting work buffer.
The nibble mask at `0x80165EBC` bounds the icon read at `0x800F70D8` to
`0x800F722C..0x800F723C`. Four word-aligned state bytes and the four
selectors cleared by entry 4 at `0x801DDC74..0x801DDC8C` finish the image.

The selector pair at `0x800F724C` and `0x800F724D` starts at (0, 0).
The following transitions include paths that change the pair. Offsets
in the last column are relative to `0x800F0000`.

| Pair | Next pairs | Stores |
| --- | --- | --- |
| 0, 0 | 0, 1 | 50F8 |
| 0, 1 | 1, 0 | 5124, 512C |
| 1, 0 | 1, 3 or 1, 1 or 2, 0 | 53A0, 53E0, 544C |
| 1, 1 | 1, 2 or 1, 0 | 57A8 |
| 1, 2 | 1, 1 or 1, 0 | 58E0, 597C |
| 1, 3 | 1, 0 | 5B3C |
| 2, 0 | 1, 0 or 0, 0 or 2, 1 | 5C84, 5D0C, 5CD4 |
| 2, 1 | Unchanged | — |

At `0x800F5C54` the first decrement path sets the choice byte to one.
If the second input test also passes, the second decrement can return
the pair to (0, 0). It cannot increment the phase on that path.
Under ordinary call returns and no other writes, the four unsigned
lookups at 5028, 5064, 5154 and 5BC0 reach only the eleven handler
addresses. The icon read adds a nonnegative index to its own base.
Neither adjacent array indexes into the preserved interval.
