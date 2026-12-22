# US BATE, SHISU and SISYOU menus

The [menu reader](../crates/bof3-text/src/qualification/minigames.rs)
checks three original US ETC archives. Each uses raw entry 0 at file
offset `0x800`, loaded at `0x801D0C00`. The archive and payload digests,
descriptor, size and check word must agree. SLUS `0x801623D8` compares
the staged word to descriptor +8. Below, four-digit hexadecimal addresses
have the prefix `0x801D`. Subtract `0x400` from a four-digit address to get
the archive offset. Ranges exclude the upper endpoint.

| Image | Check | Bytes | GAME entry 0 calls | Code | Routines | Delay slots |
| --- | --- | ---: | --- | --- | ---: | ---: |
| BATE | 14 | 33,864 | `0x801993F8` to 0D9C | 0D9C..86E0 | 62 | 890 |
| SHISU | 15 | 38,196 | `0x80199420` to 0D80 | 0D80..9688 | 87 | 1,031 |
| SISYOU | 1F | 13,963 | `0x801A7D64` to 0C18, `0x801A7D88` to 25D8 | 0C18..3F58 | 46 | 351 |

Each instruction body ends with a return and its delay word. From each
body's start, conditional branches, jumps, bounded switches and returning
call continuations account for the complete body. This establishes the
original stored code even for helpers without a known caller. It assumes
stable code and tables, valid selectors and ordinary returns. Coverage
does not imply execution, natural menu availability or correct display
after an edit.

The [inline layouts](../crates/bof3-text/src/readers/inline/layouts.rs)
own the names, labels and formats. The [format guide](formats.md) gives
their encoding and edit limits. The following boundaries distinguish
those allocations from the instructions, tables and work areas around
them.

## Training and preparation

In BATE the five-byte copy at 0F54 takes the string at 86F8. The one at
162C takes the string at 86F0. Both call the SLUS BIOS stub
`0x8017E3A4` with destination `0x80144DE4`. At 1704 the draw call passes
that destination and a width of five to `0x8014F800`. The source allocations
for `Beyd` and `Whelp` include NUL. The five-byte transfer from `Whelp`
stops before that NUL.

The four iterations at 17E8..1908 use the pointer array 8744..8754.
The draw at 182C receives a string from 8728, 8730, 8738 or 873C. The
four encoded fields occupy 5, 5, 4 and 6 bytes including NUL. Preserve
the intervening alignment. Calls at 1844 and 18B8 format unsigned
halfwords using 0C04. The fallback at 18DC uses 0C0C. Both paths draw
the result through `0x80150098`. The separate format at 0C14 goes through
1948 and reaches `0x8014FF0C` at 19BC.

BATE 1988 reads six icon IDs at 8754. The 1F1C and 1F38 loads index six
parameters at 875C. The training counter at 21D4..21F4 takes increments
from 8778. The signed comparison at 21C4 requires a nonnegative selector
from the caller. The two bytes following each six-byte table remain
protected, including the nonzero bytes `39 66`. The cleared work area
8ECC..8F18 holds comparisons at 18AC, selector bytes at 1EE4 and 2024,
limits at 2214 and counters at 21D4.

In SHISU, 29CC and 2B10 select from 21 increasing scale words at
9688..96DC. The first path clamps the upper index at twenty. The other
uses the byte at A033. Positions 9780 and 978C start two panel lists.
33C8, 3428 and 3490 load ingredient IDs at 9798 for GAME `0x801AF800`.
The loop ends after four items at 34E4. The six bytes at 979C include
the NUL after `SHISU`. The width call at 3504 and draw at 3534 use that
same address. Preserve `66 00` before 97A4.

SHISU 19E4..1A0C writes two color triples in 9EF0..9EF8. The work area
A028..A134 holds quantities, state bytes, counters and two sets of fields
0x78 bytes apart. See 0DD0..0E10, 1F18..22FC and 27FC..2950. For example,
2820 and 28DC clear A049 and A0C1. The color bytes at A0A5 and A11D
are initialized at 285C and 290C.

## State dispatch

Each listed load uses a scaled byte index to fetch a four-byte handler
word. These tables have no general selector guard. The reader checks
the target range and alignment for each image.

| Image | Table starts in physical order | Corresponding word loads |
| --- | --- | --- |
| BATE | 86E0, 8700, 870C, 8718, 8720, 8764, 8770 | 0DB8, 0E54, 0E90, 1014, 1558, 208C, 20C8 |
| SHISU | 96DC, 96F0, 96F8, 9700, 970C | 0D9C, 0E68, 0F40, 11D4, 18B4 |
| SHISU | 9720, 9734, 974C, 975C, 9768, 9774 | 2C28, 2DC4, 2FC0, 303C, 3188, 3270 |
| SISYOU | 41E0, 41FC, 4204, 421C, 4240, 4264 | 25F4, 26A4, 27A8, 2C04, 32F0, 3940 |

## Common panel routines

BATE 27C4..86E0 and SHISU 376C..9688 contain the same 6,087 instruction
words after relocation. From BATE to SHISU the code moves by +0FA8,
the initial formats and switch tables by −001C, the panel tables by +1024
and the shared work arrays by +0FE0. All other words match. Where only
a BATE address appears below, apply the corresponding displacement for
SHISU.

Each of ten formation records at 0C50 takes twenty bytes. 3E24..3F14
copies all 200 bytes. 3F6C..3F94 multiplies the index by twenty and
uses the count at +7 for the seven-byte label. 4234 and 4244 read three
pairs of signed coordinates from +8. The bytes at 0D18 select rows in
order 0, 1, 2. The word arrays at 0D28 and 0D68 contain thirteen and six
switch targets. Unsigned tests at 5FA4 and 7B00 guard the scaled loads at
5FC8 and 7B14 and jumps at 5FD0 and 7B1C. The gaps around these tables
stay outside the adjacent formats, including the two bytes at 0D9A
before the first BATE instruction.

GAME `0x801AF390` reads panel lists at `0x801AF408..0x801AF468`. Each
three-byte command gives X, Y and a tile number for `0x801AF2A0`.
The stored terminator is `00 00 FF`. Zero fill aligns the next list
to four bytes. The 23 lists occupy 8780..8B18. The table gives one
consumer for each physical list.

| List starts | BATE address construction |
| --- | --- |
| 8780, 8810, 883C, 8848 | 2BC8, 2EC4, 2EF0, 2F24 |
| 8860, 886C, 8878, 8884 | 493C, 4964, 4998, 4B2C |
| 8898, 88BC, 88C8, 88E0, 88F8 | 44B8, 44EC, 451C, 4EB8, 4EA4 |
| 8910, 893C, 8948, 8954, 8960, 896C, 8978 | 5CA4, 7004, 7034, 7024, 7054, 763C, 765C |
| 8984, 89E0, 8A3C | 3350, 623C, 8490 |

The status labels at 8B18 and 8B20 and the captions at 8B40, 8B48 and
8B4C exclude word alignment. Four-byte stat labels start at 8B28. The
groups at 8B84, 8CF4 and 8D14 have six-byte strides and use only the first
four bytes per label. The two icon arrays at 8B38 and 8D0C each have six
bytes and alignment. See 3134 and 5AB0. At 3540 the menu selects one
of twelve four-byte sprite descriptors at 8B54. 4008 and 4020 read three
coordinate pairs at 8B9C. 4920 and 4AEC use the two following words.

The 23 command labels at 8BBC..8C68 have an address table at 8C68..8CC4.
Nine five-byte groups at 8CC4 each give a count followed by up to four
indices. At 4CD4 the reader multiplies its third argument by five. 4E30
reads an index, 4E44 loads the corresponding pointer and 4E48 queries the
width through GAME `0x801AF20C`. The draw at 4E98 passes the pointer to
`0x8014F800` with count sixteen. No BATE caller has been identified.

In SHISU, 31B4 passes panel bytes +A and +B to 5C7C. The corresponding
pointer load, width call and draw occur at 5DEC, 5DF0 and 5E40. The
caller must supply a valid group. The original groups in both images
select every label except index 13. The pointer at BATE 8C9C or SHISU
9CC0 still addresses the stored `Bttn` string at 8C1C or 9C40.
The index has no known selecting group. The three other label tables
at 8E4C, 8E80 and 8EB8 contain five, four and five category addresses.
6F84, 7600 and 7E8C draw their selections.

BATE 6354..6434 selects one of four backgrounds with offsets 0, 22,
42 and 60 at 8E20. Each offset starts a run of indices at 8DD4. Each
index selects one of 43 four-byte rectangles at 8D28. 63B0..63D4 loads
the two texture coordinates, width and height. Each 32-pixel-wide column
ends when the accumulated height reaches 240. Two columns per variant
account for all 76 indices.

The shared cleared storage at 8F18..9048 starts with coordinate work
space at 4040..4458. 7BE4..7C38 writes two 128-byte arrays at 8F48 and
8FC8 and clears the unused ends. SHISU places this storage at 9EF8..A028.

## Master menu

SISYOU keeps its three formats at 0C04..0C18. The four panel lists at
3F58, 3FE8, 4014 and 4020 use the same triples as BATE. The address
loads occur at 1A40, 16DC, 1708 and 173C. The stat labels and two status
names at 4038..4058 exclude alignment. 2408 selects the sprite table
at 4058. Loads at 24B4..24D0 read all four fields of each descriptor.

The master index comes from `0x801448ED`. With indices 0–16, the reader
uses the following parallel arrays.

| Range | Stored fields and consumers |
| --- | --- |
| 4088..4154 | Six threshold and skill-ID pairs per master. 3C50..3C8C multiplies by twelve and loads both bytes. 3DD8..3DE4 advances by two. The original rows have increasing thresholds followed by vacant `63 FF` slots. |
| 4154..41BC | Six stat adjustment bytes per master. 2E60..3054 scales by six and copies the bytes. Two alignment bytes follow. |
| 41BC..41E0 | Seventeen dialogue base halfwords and alignment. 26FC passes a halfword to SLUS `0x80150224`, which uses it to read an offset from the bank at `0x80010000`. |
| 4270..4284 | Seventeen selectors and alignment. 3EF4 reads the byte. 3F30 stores it only when different from FF. |

The six callback groups occupy 41E0..4270. State bytes 4284..428B
start clear. 0C18..0C3C clears five bytes. 0DA4 and 0EB0 access the
remaining pair.
