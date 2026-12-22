# US SHOP text and shared overlay addresses

The [SHOP reader](../crates/bof3-text/src/qualification/shop.rs) checks
the original payload digest, entry number, file offset, size, load address,
transfer mode and identifier. All four images below load at `0x801D0C00`.
Subtract that address from a RAM address and add the entry's file offset
to locate its bytes. Ends are exclusive.

| US archive in `BIN/ETC` | Entry | Disc slot | File offset | Bytes | First word |
| --- | --- | --- | --- | --- | --- |
| GAME.EMI | 1 | 610 | `0x39000` | `0x1134` | `0x20` |
| MTEST.EMI | 0 | 611 | `0x800` | `0x964` | `0x1C1` |
| RTEST.EMI | 1 | 612 | `0x1000` | `0x964` | `0x1C1` |
| SHOP.EMI | 0 | 613 | `0x800` | `0x1566C` | `0x13` |

SLUS compares the identifier at `0x801623DC`. Mode zero copies the entry
to RAM at `0x80162C14` when the load flags admit it. Flag `0x20` skips
these entries. The identifier in GAME is a separate field.

## Memory-card title

GAME entry 0 requests SHOP at `0x80198998` and waits for completion at
`0x801989A0`. SHOP entry 0 formats the title. Entry 8 supplies the header
producer and the [icon data](../../bof3-textures/docs/byte-ranges.md#save-icon-source-coverage).
The [inline text formats](formats.md#inline-overlay-text) specify the allowed
edits. Keep all seven plain `%s` conversions and the full 64-byte body.

The call at `0x801D69F4` enters
[`formatShopHeaderRow`](../../../../src/bof3/ui/formatShopHeaderRow.c) at
`0x801D7080`. The loop through `0x801D70AC` clears 64 bytes at
`0x80145AD4`. The formatter reads the hour once. It reads the minute
and level separately for each digit. The unsigned multiply by `0xCCCCCCCD`
and right shift of the high word by three give the quotient by ten.
The units index is the sample minus ten times its quotient.

| Format byte offset | Value | Read instruction | Argument at `0x801D71F0` |
| --- | --- | --- | --- |
| 34 | Slot at `0x801E6108` | `0x801D71CC` | A2 |
| 40 | Hour tens at `0x80144FC0` | `0x801D70B4` | A3 |
| 42 | Hour units from the same sample | `0x801D70B4` | SP + `0x10` |
| 46 | Minute tens at `0x80144FC1` | `0x801D70CC` | SP + `0x14` |
| 48 | Minute units | `0x801D70E0` | SP + `0x18` |
| 60 | Level tens at `0x8014496E` | `0x801D711C` | SP + `0x1C` |
| 62 | Level units | `0x801D7164` | SP + `0x20` |

At `0x801D52CC`, the final ASCII digit from the formatted filename plus
`0xD1` is stored as a byte. At `0x801D59F0`, the selected index plus one
is stored directly. Both paths call `0x801D69E0`. The title assumes a
slot from 0 through 9 and tens samples at most 99. Each remainder is at
most 9. The original formatter has no general bounds check for bad state.

Each word at `0x801E5434 + 4*i` points to the four bytes at
`0x801E540C + 4*i`. The original digit occupies `82 (4F+i)`, followed
by NUL and one alignment byte. The format begins at `0x801D0C98`, ends
with NUL at `0x801D0CD8` and leaves `65 70 74` untouched. The ten
three-byte digit allocations and the 65-byte format allocation stay fixed.

SLUS `sprintf` at `0x8017E3F4` saves the arguments. Its dispatch at
`0x8017E6B4` selects `0x8017EA94` for `s`. This advances the argument
pointer by four, obtains the string length through `0x8017E3B4` and
copies that length at `0x8017EBBC`. Each conversion contributes two
bytes. With 25 literal pairs, the result occupies 64 bytes. The store at
`0x8017EC1C` writes the trailing NUL to `0x80145B14`.

At `0x801D6A08` the caller passes 1, `0x13` and `0x80145AD4` to
`0x801EF27C`. The producer sets the four-byte header and clears
`[0x800C1844, 0x800C1860)`. The call at `0x801EF2E8` uses BIOS
`strcpy` through `0x8017E394`. It writes the title at
`[0x800C1804, 0x800C1844)` and NUL at `0x800C1844`. The first reserved
byte was already zero. The palette begins at `0x800C1860`.

## SHOP labels and protected data

The price formatter at `0x801D7E1C` formats ten times an unsigned byte.
It replaces output byte three with glyph `0x60` at `0x801D7FE4` before
the call to `0x8014FF0C` at `0x801D8000`. Preserve that byte position.
The filename key at `0x801D0C20` and directory wildcard at `0x801D0C94`
stay fixed. File operations use the key at `0x801D5268` and `0x801D5944`.
The directory scan compares the first 16 bytes at `0x801D6FB0`.

| String address | Consumer and storage |
| --- | --- |
| `0x801E5824` | `0x801D86D4` uses four adjacent four-byte stat labels. |
| `0x801E5880`, `0x801E59F0` | `0x801D9254` and `0x801DB0DC` use four stat labels each. Preserve the last two bytes of each six-byte row. |
| `0x801E58B0`, `0x801E58B4` | Money and clock markers. `0x801DA3CC`, `0x801DA598` and `0x801DA5B8` pass count `0xFF`. Each marker takes one byte and NUL. |
| `0x801E58B8` through `0x801E5960` | `0x801DA8EC` indexes 23 command pointers at `0x801E5964`. The pointer at `0x801E5998` names `Bttn`. The table records storage even for indices with no observed selection. |
| `0x801E5C68`, `0x801E5C70` | `0x801DF1F8`, `0x801DF230` or `0x801DF264` selects a four-byte body plus NUL. `0x801DF270` calls `0x8014FC90` with count 16. Preserve the following bytes, including `30 31 0B` after the second NUL. |
| `0x801E5D1C`, `0x801E5F60` | `NOTE` and `MSTR` each take four bytes and NUL. `0x801E1388` and `0x801E4964` measure the strings. `0x801E13C4` and `0x801E49A0` draw them. |
| `0x801E5F68` | `0x801E4804` and `0x801E48B4` pass a single glyph and NUL to `0x8014F800`. |

The original SHOP instructions occupy `[0x801D0EA0, 0x801E5144)`.
Following direct transfers, delay words, function starts and the 244
aligned local switch and callback targets accounts for the stored code.
This assumes ordinary returns. It establishes neither runtime reachability
nor arbitrary selector safety.

The tile reader `0x801AF390` loads byte two of each triple at
`0x801AF408` and `0x801AF45C`. It stops at `FF` and otherwise passes the
signed position and tile selector to `0x801AF2A0`. The lists at
`0x801E51E8` and `0x801E5C9C` match the referenced lists at
`0x801E5738` and `0x801E565C` byte for byte. The 17 pointers at
`0x801E5FC0` instead select byte lists of ability IDs. The reader at
`0x801E4CE8` stops on `FF` and compares IDs with party records through
`0x801E4D4C`.

Three small regions stay protected as inactive storage. The original US
images yielded no pointer or direct address construction for them.

* `0x801E5CE4..0x801E5CE8` follows the tile sentinel at `0x801E5CE3`
  and precedes the callback table read by `0x801DF994`.
* `0x801E5D24..0x801E5D2C` contains a second `SKILL`. The neighboring
  `NOTE` readers stop at its own NUL at `0x801E5D20` via `0x801AF224`
  and `0x8014F8FC`. The next callback table starts at `0x801E5D2C`.
  The editable `SKILL` is at `0x801E5B74`, with its pointer at `0x801E5B88`.
* `0x801E6004..0x801E600C` holds `A4120A13` and zero after the ability
  pointers. The packed table selected at `0x801E5024` starts at `0x801E600C`.

## GAME and the map-test tables

SLUS `0x8014EC6C` requests slot 610 and waits at `0x8014EC74` before
calling `0x801D0C04`. GAME entry 1 contains title code through
`0x801D1C4C`, eight callback pointers and twenty ten-byte rectangles.
The code includes the restore sequence after the loop at `0x801D0C74`.
The indexed call at `0x801D0C5C` uses the callback table. Reads at
`0x801D1858` through `0x801D18A8` supply UV, dimensions and palette data.

MTEST entry 0 and RTEST entry 1 each hold 200 coordinate pairs at offsets
`[4, 404)` and 200 ten-byte labels at `[404, 2404)`. The
[map-test catalog](../../bof3-textures/docs/catalog.md) checks both
coordinates against each AREA grid. AREA186 keeps `(10, 10)` even though
the width is 10. In each table 44 labels fill the row and 156 have NUL
followed only by zeros. Rows 111 and 112 include `UPPER` and `LOWER`
at `(6, 225)` and `(51, 32)`. Rows 167 through 174 include `BARD` and
digits 1 through 8. These fragments do not establish the encoding of the
surrounding bytes.

The US loader has no identified valid request for slots 611 or 612.
The static check covers the executable images and original raw RAM entries,
including direct calls, jumps, stored pointers and address construction.
The 65 distinct call sites of `0x80161FDC` and 15 calls into the party
wrapper exclude those slots under the following selector conditions.

| Request | Selector evidence |
| --- | --- |
| Disc and streams | `0x801620D8` calls `0x80162160` to read the directory at `0x80182444`. The other reader at `0x801637EC` uses stream slots 681, 434 and 682. LOGO reads slot 883 from its own directory at `0x801CEE1C`. |
| Party | `0x8016728C` adds a valid hint from 0 through 18 to 618, 475, 494 or 637. |
| Sound | SLUS `0x80161C04` and BATTLE `0x801D7300` use halfwords at `0x80181EB8 + 4*i`. All byte indices exclude 611 and 612. |
| Battle | `0x800AE230` and `0x800AE31C` use 151 eight-byte effect rows at `0x800B65F8`. Transformation requests follow the side pointers at `0x800B499C` using the valid form and hint indices. |
| AREA and scene | AREA indices 0 through 199 add 9 or 683. GAME `0x801A7814` adds 661 to a signed scene byte. Valid scenes run from 0 through 19. Corrupt values −50 and −49 fall outside that domain. |

In other overlays, `0x801D0D94` contains BATE digits, a START or STATUS
jump table, or GAME title code. Those uses require their respective images
to be resident. The two map-test tables have no verified US display reader
or text codec. Preserve all coordinate, label and tail bytes.
