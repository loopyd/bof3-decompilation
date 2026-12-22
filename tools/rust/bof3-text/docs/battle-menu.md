# US battle menu image

The [battle menu reader](../crates/bof3-text/src/qualification/battle_menu.rs)
accepts the original 118,224-byte image at `0x801D0C00` in BATTLE and BOSS
archives. Both the archive and payload identities must match. Raw mode, entry
index, file offset and check word `0x10` must agree with the US descriptors.
SLUS `0x801623D8..0x801623E8` compares the first word to descriptor +8.
The payload occupies `0x801D0C00..0x801ED9D0`. All ranges exclude their upper
endpoint. In the tables below, D and E abbreviate the address prefixes
`0x801D` and `0x801E`.

## Local strings

The [inline reader](../crates/bof3-text/src/readers/inline/layouts.rs) owns
210 bytes of this image. It keeps each copy in its source archive. To get a
file offset, subtract the load address and add the entry's physical offset.

| Address | Allocation and consumer |
| --- | --- |
| D0C6C, D0C70 | Two bytes each including NUL. D90F8 formats the slash into `0x80145AD4` and D911C prints it between the numbers drawn at D90CC and D9140. D9524 formats the colon. D9598 reads the resulting buffer. Two alignment bytes follow each field. |
| D0C74, D0C78 | Four bytes each for `%4d` and `%3d`. The decimal formatter uses these at D9544 and D96CC. |
| EAEB0..EAEE8 | Seven eight-byte command labels. D23E4..D2454 calls D8450 with selectors 0–6. D84C8 multiplies by eight, D864C forms the base and D8654 passes the indexed pointer to `0x8014F800` with a width of eight. The single-command paths use the byte at `0x801462F4`. D2138..D2248 scans six button masks, writing zero or the index plus one. |
| EB000..EB09C | Twelve records at stride thirteen. DE94C indexes them for queued messages. Rows 1 and 3 contain five encoded bytes and NUL. Their last seven bytes stay clear and outside the editable allocation. The remaining rows each have a thirteen-byte allocation. |

The other direct draws at D7800 and D9024 select the party record at
`0x80145F04 + 0x140 × slot`. D8934 and D8CF8 use the enemy name at
`0x801EB6A4 + 0x118 × enemy`. E95F0 and EA710 take pointers from message
slots. EAAA0 and EAB20 take pointers from the ring. Those pointers can name
other resources. The caller must establish the active bank.

The combined slot numbering matters for indirect reads. D1678..D1718
uses `0x801EB2E8 + 0x118 × slot` for enemy slots 3–10. The first actual
record starts at EB630. DEA3C and E9698 use EB35C with the same bias to
reach EB6A4. Both unadjusted bases are inside the handler table. Neither
base holds an inline name.

## Instructions and handler tables

GAME entry 0 reads a halfword from `0x80143B92` at `0x80197A28`. Selector
five picks `0x801C7B68` at `0x80197A40`. The call through that cell at
`0x80197A48` enters D1014. D1080..D10B8 calls the state, enemy, message
and queue dispatchers. Other routes include BATTLE entry 15 calls
`0x80096ABC` and `0x80096B2C`, the SLUS task words at `0x80149B10`,
`0x80149B18`, `0x80149B24` and `0x80149B28`, the handler tables below and
locally constructed callback addresses.

The original instruction section D1014..EABB8 contains 26,345 MIPS words.
Its 3,122 control-transfer delay slots follow 1,367 branches, 919 direct
calls, 312 direct jumps, 431 returns, 90 register calls and three register
jumps. The three switches use unsigned comparisons at D5034, DF1F8 and
E5D38 with limits 14, 6 and 5. The word loads at D504C, DF20C and E5D4C
feed D5054, DF214 and E5D54. All three arrays target local instructions.
Direct branch and jump destinations stay in the section. Calls can leave
it. A division BREAK terminates its exceptional path.

These are storage boundaries. The [instruction records](formats.md)
cover additional bodies independently of the routes above. DEC28..DECE0
has no identified caller. Its 46 instructions scan a bounded input, emit
FF fill, copy the argument and store NUL in the return delay at DECDC.
This code contains no local string. The structural review assumes stable
code and tables, valid work storage and ordinary call returns. It does
not establish which instructions run or which external handlers are
present in a particular encounter.

The tables contain 507 aligned targets and three null words at D0F08,
EB298 and EB3E0. Selected targets belong to the local image, shared
BATTLE code, boss code or effects. The reader checks each field against
its target region. The table lists selectors and sites that form or load
each group. Unless a bound is given, the selector must already be valid.

| Table run | Selectors and reader sites |
| --- | --- |
| D0C04..D0C64 | D1140 and D17D8 copy six and four callbacks for battle state. D504C loads the fourteen-case switch. |
| D0C84..D0C98 | DE450 copies five callbacks. DE4F8 selects by message byte 1. |
| D0CA0..D0CB8 | DF20C loads the six-case switch. |
| D0CC0..D1014 | E5840 takes queue byte 6. E5B04, E5B9C and E5C30 use byte 5. E5CB8 uses byte 1. E5D4C loads the five-case switch. Continuing state tables use E63D4, E6944, E6AB4, E6C90, E74CC, E782C, E9088, E9110, E9210, E9450, E94E4, E9620, E9B30, EA1FC, EA664 and EA7F0. |
| EABB8..EABCC | D1C58 and D1C70 use the state byte at `0x801462E1`. |
| EABD8..EAC58 | State bytes starting at `0x801462E2`. D22C8, D24FC, D275C, D2AC4, D2B38, D3030, D31DC and D32E4 select successive groups. |
| EAC98..EAD30 | D3A44 uses `0x801462E3`. D3CA4, D4008, D4ADC, D4B18, D6790, D67CC, D6CA0, D6E00, D6F08 and D71C0 select further groups. |
| EB120..EB18C | DEEEC selects by active record byte 1. DF41C, DF8F4 and DF8D4 use the following groups. |
| EB1B4..EB230 | DFA40 selects by record byte 2. DFC00, DFC94, E0490, E0768, E12BC, E1474 and E1694 use the following groups. |
| EB258..EB288 | E19B4 selects by record byte 2. E1B88, E1CFC and E1EA0 use the following groups. |
| EB294..EB394 | E2184 and E2190 form the boss and ordinary bases. E21D4 tests `0x801462EA`. E2220..E224C indexes the selected table by enemy byte F0, then calls the target. |
| EB3B0..EB484 | E31EC selects by enemy byte 1. E32D0, E3314, E345C, E365C, E3A24, E3B8C, E3BF4, E44B4, E4784, E494C, E4B0C, E4DB0 and E4F88 use the following groups. |

## Numeric data and runtime storage

D7D48, DC070, DEAF0 and E533C copy byte arrays at D0C64, D0C7C, D0C98
and D0CB8. The copies take seven, eight, six and eight bytes respectively,
with each source aligned to a word. The code uses these as numbers.
D2138..D2248 reads six controller masks at EABCC. D387C and D38AC use the
two byte tables at EAC58. D9B00..D9BA8 takes pairs of drawing records
from nine 32-byte groups at EAD30.

D9A34, D9CD4 and D9E1C use the halfword pairs at EAE50. D2428 and D7AD8
read icon offsets at EAE94. D19C0, E9A20 and E9A30 use signed offsets at
EAEA4. The final eight bytes before EAEB0 have no identified separate
reader. The menu coordinates at EAEE8 use the same seven indices and
stride as the labels. D84D8 and D84FC read only the first two halfwords
of each record. D934C adds an unsigned byte to EAF27. Neither adjacent
lookup selects the seven preserved bytes EAF20..EAF27. Their purpose is
unknown.

At EAF2C..EB000, DA214 reads sprite fields and DAD3C, DADB8, DB440,
DCBF0, DCDC4, DCE94, DD864, DDD78 and DDDA0 use numeric lookups.
DEBD0 reads selectors 25–34 at EB09C. D1990, D1A0C, E8E88 and E8EC4
select coordinate pairs in EB0B0..EB120. Action byte tables between
the later handler groups have readers at DF954..DF9C0, E17E8, E1808,
E321C and E2E8C..E3028.

EB484..EB494 has no identified reader. Its three nonzero bytes line up
with the three request values other than FF at EB494. E6E8C, E6F64 and
E70CC use unsigned request indices. E67F8 and E68AC read frame lookups.
E7C9C adds an unsigned byte to EB4BF. Its following four bytes match the
four at EAF28. The unassigned bytes in these tables remain protected
with the exact image. No local text path uses them.

The final EB4C8..ED9D0 region is clear on disc. The routines below show
the work areas and their boundaries. Unused capacity between active fields
remains protected.

| Work area | Record layout and consumers |
| --- | --- |
| EB4C8..EB4F0 | Setup parameters and pointers. E7D9C..E7E3C, D1DF4, DE4B0, E58B4 and E21E8 publish these fields. |
| EB4F0..EB630 | DE560 allocates eight twelve-byte messages. DAC24 and DAF18 use four-byte ranking records at EB550. EB5A8 holds the result count. DE8C0 appends to sixteen eight-byte ring slots at EB5B0. |
| EB630..EBEF0 | E2198..E2264 walks eight 0x118-byte enemy records. BATTLE entry 15 `0x800AC270` writes names from [AREA templates](field.md#encounters). |
| EBEF0..EBF20 | Status words, ring head and pointers. See `0x800A4464`, D1844 and D12B8. |
| EBF20..EC2E0 | E7E54..E7EB0 copies party work records at stride 0x140. The allocation fits three. |
| EC2E0..EC330 | E58A4, D2D74 and DE920 use the queued-work pointer, flags and ring tail. |
| EC330..ED9B0 | E5874..E58E8 walks 48 queue records of 0x78 bytes. E590C allocates from that pool. |
| ED9B0..ED9D0 | BATTLE entry 15 `0x8009CC50` limits the count to eight. `0x8009CC70` and `0x8009CC90` write the byte and halfword of each four-byte result. D295C and D29C0 read the last result. |
