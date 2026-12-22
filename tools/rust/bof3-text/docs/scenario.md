# US field, scenario and effect overlays

[Overlay qualification](../crates/bof3-text/src/qualification/scenario.rs)
accounts for storage around the [inline text](formats.md#inline-overlay-text).
It runs on mode-zero entries in archives with the original US file identity.
The evidence comes from the stored bytes and the instructions that read them.
An allocation can exist even when no active selector reaches it. These checks
do not establish which optional paths a playthrough will take.

## Locate a range

For a RAM address in a raw EMI entry, subtract the load base and add the
entry's file offset. Offsets prefixed by `+` below are relative to the entry
unless they describe a field inside a record. Upper bounds are exclusive.
For the resident `SLUS_004.22`, subtract `0x80096800` and add the `0x800`-byte
PS-X EXE header. Its load size is `0x160800`.

| Load base | Entry selector | Owner |
| --- | --- | --- |
| `0x80195800` | GAME entry 0, check word `0x1E` | Field code, name records, scripts and dispatch tables |
| `0x80195800` | RTEST entry 0, check word `0x1C0` | Only the four-byte check word |
| `0x801F2C00` | WORLD entry 3, 9, 13 or 14, check word `0x34 + area` | AREA000 through AREA199 |
| `0x801F6C00` | SCENARIO entry 0, check word `0x105 + scene` | SCENA00 through SCENA19 |
| `0x801EEC00` | BMAGIC entry 0 or 3, check words `0x144..0x1C0` | Battle effects |
| `0x801EEC00` | Check words `0x18`, `0x141`, `0x142`, `0x143` | Community, save, battle result and game over |

SLUS `0x80161FDC` requests a disc slot. The resolver at `0x801620D8` indexes
the LBA table at `0x80182444` in US disc order. At `0x80162BC8` the loader
multiplies the EMI entry number by 16. It reads size, destination, check word
and mode at offsets 0, 4, 8 and 12. At `0x801623D8..0x801623EC` it compares
the staged first word with the check word after a load delay. On the raw
transfer path the call at `0x80162C4C` copies a sector and stores the remaining
length in the delay slot. At `0x80162C6C` the final byte count becomes
`(length + 3) >> 2` words for the call to `0x80165A78` at `0x80162C74`.

The [layout tables](../crates/bof3-text/src/qualification/scenario/layout.rs)
give the instruction limits and entry points for each image.
The [instruction reader](../crates/bof3-text/src/qualification/scenario/native.rs)
checks MIPS instruction forms, local branch and jump targets, delay words,
return boundaries, callback loads and switch tables. A switch must resolve
to aligned instruction addresses inside the selected image. External calls
must fall within the reviewed SLUS, GAME or BATTLE target ranges or match
the recorded calls into other overlays.
The reader checks the call site without assuming that every possible overlay
occupies the target address simultaneously.

For an indexed numeric record, the [operand reader](../crates/bof3-text/src/qualification/scenario/data.rs)
matches the signed low half of an address to its load, store or `ADDIU`.
It follows the base register back through address arithmetic to a matching
`LUI`. The record's field width, stride and count must fit its allocation.
Independent records cannot claim conflicting roles. A failed check discards
the overlay's proposed ranges.

## Field descriptors and scripts

GAME requests disc slot `683 + area` at `0x8019FBA8`. SLUS holds 200 pointers
at `0x8017F974`. Each selects a 68-byte [area descriptor](../crates/bof3-text/src/qualification/scenario/area.rs)
inside that area's image. Its local pointers must be word aligned. The
descriptor, its targets and the image end bound the variable-length lists.

| Descriptor offset | Consumer and storage |
| --- | --- |
| `+0x00`, `+0x04` | GAME `0x8019FD84` sets up the initial actor list. At `0x801A17FC` GAME obtains the descriptor, loads its event directory at `0x801A1804` and calls `0x801A3F3C` at `0x801A1814` with a NOP delay. |
| `+0x08` | Eight-byte model entries store a count and a quad pointer. The call at `0x8019CC1C` adds the table displacement in its delay slot. SLUS `0x8015ACD0` binds the pointer. At `0x8015AF10..0x8015B23C` it reads palette, vertices, normal and UV pairs from 40-byte quads. [External quads](field.md) start after the check word at `0x80117000` in a sibling entry. |
| `+0x0C` | GAME `0x801AC26C..0x801AC2E0` uses six-byte vectors of three halfwords. |
| `+0x10`, `+0x18`, `+0x1C` | Motion directories. At `0x801A1408` GAME indexes the descriptor and calls `0x801A8D38` at `0x801A1420`, moving S1 to A0 in the delay slot. Additional selectors occur at `0x801BE668`, `0x801AB728` and `0x801C58C4`. |
| `+0x14` | GAME `0x801BE1E8..0x801BE510` reads a low-nibble member count. Clear top bits give two bytes per member, otherwise one. Bits `0x30` both set add one action byte. |
| `+0x20`, `+0x24`, `+0x28` | At `0x801A007C..0x801A01B0`, GAME uses descriptor byte `+0x30` as the final index of 12-byte transition gates. A `0xFFFF` gate selects a pointer and count for 10-byte conditional rows. |
| `+0x2C` | GAME `0x801B5C6C` uses descriptor byte `+0x31` as the final index of eight-byte triggers. |
| `+0x38` | For AREA077 the load at `0x8019FC68` supplies the light matrix. The call at `0x8019FC7C` has a NOP delay. At `0x8017904C..0x80179060` five `CTC2` instructions set the GTE matrix. At `0x8019FCAC..0x8019FCCC` GAME also copies words at offsets `0x20` and `0x24`. |
| `+0x3C`, `+0x40` | Movement callbacks and an optional field callback. The AREA075 and AREA086 tables include SCENA10 addresses `0x801FD734` and `0x801FD814`. |

GAME reads actor commands below `F0` by high nibble at `0x801A4BF8` and
advances by the width from `0x801C8444` at `0x801A4D34..0x801A4D40`.
`F0` and `F1` take a predicate and argument. The low five selector bits must
index one of 17 predicates at `0x8018217C`. Commands `F4`, `F6` and `F9`
take one more byte. The other supported control commands occupy one byte.
`FF` ends the list on a command boundary. The reader checks storage through
that terminator even where a conditional branch can skip it.

The movement dispatcher at `0x801A8F94` and the label scanner at `0x801AC8F0`
use the cursor at work offset `+0x0A`. GAME indexes widths at `0x801C87FC`.
`0E` and `0F` take five bytes when bit 1 of byte 3 is set. `F8 07` takes
five bytes. The active `C1` handler advances three bytes at `0x801AB0E4`
and one at `0x801A8F70`, despite the label scanner's width of five.
`03` and `DE` dispatch through the callback table at `0x801A9310` and
`0x801AAA9C`, both with NOP delays. AREA077, AREA174, AREA175 and AREA198
have callbacks that consume additional operands. Their cursor increments
must match the instructions in the selected image.

## Field tables

GAME keeps 12 name bytes at the head of each fixed name record. The following
attributes use that record's stride. [SHOP](shop.md) entry 0 at
`0x801D0FD4..0x801D0FF4` computes `0x801CA28C + 23 × shop` for 50 stock
records. Each holds a count and up to eleven category and item pairs. GAME
`0x801ADDF0..0x801ADE50` selects one of seven tables at `0x801CB8DC` with
99 eight-byte level records per character. The paired PLP directories at
`0x801CD164` and `0x801CD1D8` use 19 overlays loaded at `0x801CE400`.
The loads at `0x801B36B0` and `0x801B2C78` precede indirect calls by eight
bytes. Each first entry is `0x44` bytes past its partner.

The [trader selector](../crates/bof3-text/src/qualification/scenario/market.rs)
at `0x801C7F5C` uses 28-byte rows with five callback addresses, a coordinate
pointer and an area number. In AREA016 the halfword search at `+0xC8` uses
a row bound at `+0xDC` and a 32-byte increment in the branch delay at
`+0xE4`. The stock lookup at `+0x15C` uses the bound at `+0x170` and a
five-byte increment at `+0x178`. The tile reader starts at `+0xE94`.
AREA104's numeric format starts at `+8` and occupies ten bytes with its NUL.

[Other field tables](../crates/bof3-text/src/qualification/scenario/fields.rs)
have area-specific consumers. For example, AREA120's bytes resembling
`%r%w` at `+0x1804` are indexed numeric pairs at `0x801F3AA4` and
`0x801F3AD4`. AREA173 uses 49 twenty-byte map rows at `+0x2314` and a
directory at `+0x26E8`. AREA191 and AREA192 each hold three sets of six
17-byte actor records. AREA199's loop tests index 31 at `+0x22C`, starts
at displacement 186 and steps backward by six in the delay at `+0x248`.

## Scenarios and credits

GAME indexes the signed scenario byte at `0x80146870`. Its first dispatch
directory at `0x801C8454` supplies the loads at `0x801A7848`, `0x801A78C4`,
`0x801A7940`, `0x801A79D0` and `0x801A7A64`. Two more directories at
`0x801CD4C0` and `0x801CD510` supply the loads at `0x801C1E10` and
`0x801C1E5C`. Those calls use a byte selector scaled by four, then `JALR`
with a NOP delay at `0x801C1E24` and `0x801C1E70`. SCENA00 lacks the third
directory.

[Scenario data](../crates/bof3-text/src/qualification/scenario/scenes.rs)
includes five-byte gate rows passed to `0x801A7AD8` with the count set in
the call delay. Actors of types 0, 6 and 9 take 17, 16 and 13 bytes at
`0x801A4D54`, `0x801A65A0` and `0x801A7330`. SCENA00 allocates three
arrays of 30 work objects at `+0x5E90`, `+0x6430` and `+0x69D0`. Each
48-byte object has twelve checked word stores.

The [SCENA17 credits](../crates/bof3-text/src/qualification/scenario/credits.rs)
scroll through sixteen pointers at a time from `+0x2C1C`. At `0x801F93A0`
the reader forms the directory base, skips empty cells and checks the
`0xFFFFFFFF` marker at `+0x3180`. The 172 pointers select 145 distinct
rows. The call at `0x801F93F4` shifts A1 in its delay and enters
`0x801F91F0`. It interprets `!`, `#` and `@` at `0x801F927C`,
`0x801F92A0` and `0x801F92AC` and reads widths from `+0x2BDC` at
`0x801F9348`. Those controls, their parameters and alignment stay separate
from editable glyphs.

## Battle dispatch and captions

While BATTLE entry 15 occupies `0x80096800`, its 232 selector bytes at
`0x800B6510` index 151 pairs at `0x800B65F8`. The first halfword names
the disc slot. At `0x800AE220..0x800AE238`, a value of `0xFFFF` skips
the request to `0x80161FDC`. The dispatcher loads the work pointer from
`0x1F800044`, reads byte 5 at `0x800ADFE0`, waits one instruction and
multiplies by eight. It loads the callback at `0x800ADFF4` and calls it
at `0x800ADFFC` with a NOP delay.

The byte table omits slots 2, 7 and 119 for MAGIC002, MAGIC015 and MAGIC111.
MAGIC076 and MAGIC112 lack their own slot in the pair table. Their effect
payloads are byte-identical to MAGIC077 and MAGIC080 respectively. The
[effect reader](../crates/bof3-text/src/qualification/scenario/effects.rs)
checks storage for these copies too. For work pools, the address, index
scale or pointer increment, loop bound and initial state must agree.

| Payload | Glyph source and boundary |
| --- | --- |
| MAGIC003 | The byte load at `0x801F01EC` reads widths 9, 5, 4 and 4 from `+0x1E9C`. At `0x801F0224..0x801F0240` the selector scales by 13 from `0x801F0AA0`. Each caption ends at NUL. The remaining bytes count up from one. |
| MAGIC060 | The reader at `0x801EF590` stops at NUL or twelve cells. At `0x801EF6A8` it subtracts `0x30` for a 31-column atlas. `FF` skips drawing. The twelve bytes at `+0x1F8C` fill the limit without a terminator. |

MAGIC003 stores `MISS` and its NUL at `+0x1EC7`. The three direct calls to
`0x801F0164` at `0x801EEDBC`, `0x801EEE38` and `0x801EF0D0` set A0 to
1, 2 and 0 in their delay slots. None selects the fourth caption. Its
allocation and width follow the same table rules as the other three.

MAGIC060 byte `0x5C` selects glyph 44, a question mark at UV (104, 84).
Byte `0x60` selects glyph 48, a crossed Z at UV (136, 84). The top-left
pixels in FIRST entry 3 lie at offsets `+0x2534` and `+0x2D04` in the
4-bit tiled font. The six UV pairs at MAGIC060 `+0x1F98` describe texture
coordinates on a 12-pixel grid. After cell twelve the load at `0x801EF72C`
reads the first UV byte before the limit at `0x801EF628` prevents a
thirteenth glyph. The separate `GET` literal at `+0x1F84`
has no aligned pointer to `0x801F0B84` and no matching instruction operand
in the image. `POINT` ends at its own NUL at `+0x1F81`. The next selected
glyph begins at `+0x1F88`. The unused literal stays protected.

In BATTLE entry 3 at `0x801D0C00`, the state byte at `0x801462E2` indexes
`0x801EACF4`. The load at `0x801D6CA0` leads to `JALR` at `0x801D6CA8`
with a NOP delay. Slots 2 and 5 select BATL_END `+0x58` and BATL_OVR `+4`.
BATL_END copies six callback slots from `+0x28`, including two null cells,
before the indirect call at `0x801EFDF8`. BATL_OVR stores nine coordinate
pairs at `+0xA0C`.

## Community and save

GAME calls the community entry point `0x801F03D0` at `0x801977EC` and
`0x80198470`. The [community image](../crates/bof3-text/src/qualification/scenario/auxiliary.rs)
in COMMU00 also occurs in AREA175 through AREA185. Its five task tables
contain local callbacks and addresses in separate `0x801D0C00` overlays.

| Target image | Offsets from its load base |
| --- | --- |
| COMMU01 | `+0x2C` |
| COMMU02 and COMMU02B | `+0x50`, `+0x2968`, `+0x4434`, `+0x515C` |
| COMMU03 | `+0x44` |
| COMMU04 | `+4` |
| COMMU05 | `+0x10` |

COMMU00 `+0x3B00..+0x3D1C` holds 60 nine-byte records. Four attributes
in the range 0 through 5 follow each five-byte name. Their loads occur
at `0x801EF194`, `0x801F033C`, `0x801EF5D8` and `0x801EF2B0`.
The adjacent selector runs at `+0x3908` and `+0x3D1C` have bounded values
but no direct reference in the community images.

SHOP entry 0 calls `0x801EF27C` at `0x801D6A08`. SHOP entry 8 and START
entry 9 store the same memory-card image. Its device names, wildcards and
`BASLUS` at `+4..+0x30` are protocol constants. The three TIMs at
`+0x1254`, `+0x1314` and `+0x13D4` have identical 16-color palettes and
four 16-bit words per row for 16 rows. The texture reader accounts for
the selected palette and pixels.

## Storage without a direct selector

Several US allocations contain unused records or alignment bytes. The
following checks constrain their location and shape. No runtime use is
inferred from their presence.

* AREA000 and AREA007 retain a repeated 12-byte gate after the selected
  list. AREA000 has no selected `0xFFFF` gate. Its two identical 12-byte
  alternative allocations could not contain the three 10-byte records
  implied by each nominal final index.
* AREA040 and AREA044 have an extra quad immediately before the next
  selected object. AREA041 ends with a pair copied from `+0x16D1`.
  AREA052 stores two additional 17-byte actors. AREA080 has eight
  four-byte color rows at `+0x11C4`.
* AREA086 and AREA117 store additional movement lists at `+0x1088` and
  `+0x1EAC`. AREA118 repeats a formation at `+0x2830`. In AREA131 the
  list at `+0xC58` ends after `A1 0E` and retains an eight-byte tail.
* SCENA05 ends with eighteen cleared words at `+0x6ABC..+0x6B04` after
  five verified pointers. The lowercase bytes `get` in SCENA12 at `+9`
  lie between the NUL of `%03d` and the aligned table at `+0x0C`.
  They have no independent terminator or reference. The same alignment
  check preserves the three bytes after SCENA03's actor at `+0x635C`
  and after SCENA10's numeric format at `+0x10`.
* MAGIC044 and MAGIC173 both store halfwords 2 and 6 between the last
  return delay and the callback list. MAGIC095 stores a diagonal matrix
  at `+0x1A2C`. GAME stores mirrored direction and coordinate tables at
  `+0x32B9C`, `+0x37B84` and `+0x37D84`.
