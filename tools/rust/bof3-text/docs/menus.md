# US status and community menus

Use the exact archive and EMI entry when [exporting a document](commands.md).
Several overlays share load address `0x801D0C00`. The loader compares the
descriptor and first payload word at `0x801623DC` and copies the declared
mode-zero payload at `0x80162C14`. Each table below uses **hexadecimal
offsets from the start of that entry** unless it gives a RAM address.

Keep the source file, entry, SHA-256, pointers, codec and capacity from the
export. Edit only `text`. The layout hash excludes exactly the editable
allocations. The source hash used at repack covers the whole file. Table
membership establishes storage even when a particular US path skips an
option. It does not establish that an edited label fits on screen.

## START and STATUS

The menu begins at file offset `0x58000` in START entry 8 and `0x800` in
STATUS entry 0. Both hold the same `0x1CCE2` bytes with checkword `0x12`.
The two files retain independent identities. Each `bof3.inline-text/v59`
document has 220 allocations. See [default names and menu
readers](formats.md#default-character-names) for call paths and observed
rendering. Select rows by address or file offset. Row numbers can change
with the schema.

### Control labels and button symbols

The copy at `+122B4` moves six 21-byte records from `+228` to the stack.
The reader at `+12400` selects by stride, loads the leading byte and
advances to the glyphs. It subtracts four times the count from the x
position and draws at `+12448` through `0x8014F800` with a six-glyph limit.

Each `game-prefixed-literal` occupies seven bytes. The first byte counts
the following zero to six glyphs. The editor rewrites the count and fills
unused positions with zero. The other fourteen bytes stay protected.
`string_offset` includes the count while `match_offset` and
`literal_spans` address only matched glyphs. This differs from the ten
formation rows at `+7C`, whose count follows seven bytes of text. Their
three signed coordinate pairs stay fixed.

The copy at `+1251C` reads eight three-byte button slots at `+2B0`.
Only the first byte of each is editable. Preserve both following zeros.
The first four face buttons, L and R reach `0x8014F800` at `+1263C` or
`+126A4`. The first numeral reaches `0x8014FC90` at `+126D0`. The second
numeral shares the copied layout. No draw of that slot was observed.

The keyboard routine at `+158CC` copies four adjacent five-byte labels
at `+300`. Its branches choose stack offsets 24, 29, 34 and 39 and pass
a five-glyph limit to `0x8014F800`. The full Start row ends immediately
before the wildcard at `+314`. That wildcard and the card filename format
at `+2C8` are file keys and cannot be edited. Separately, the final
pointer at `+1C5D4` supplies the one-byte period at `+1C5B4` to the
three by five marker loop at `+15E64`. The three previous slots are empty.

### Numbers and status labels

Each decimal format includes a final NUL in its capacity. Retain the order
and count of decimal conversions. The codec checks both the stored size
and the worst-case output for the original argument widths. Width is a
minimum. The direct digit and dash fields do not accept conversions.

| Entry offset | Capacity | Input and consumer |
| --- | ---: | --- |
| `50`, `58`, `31C`, `324` | 8 each | The two pairs take unsigned halfwords at `+ADF4` through `+AF38` and `+1A11C` through `+1A258`. Up to five digits plus four literal bytes go to `0x80150098`. |
| `60`, `64` | 4, 9 | Signed word or dash fallback at `+B68C` and `+B6AC`, drawn at `+B6D4`. |
| `70`, `74` | 4, 8 | Signed word at `+BDE8`, `+BE64` and `+CC74`. The fallback at `+BE84` formats only dashes and spaces. |
| `148` | 5 | Byte fields at `+CDE8` and `+CE24`, then `0x8014FF0C`. |
| `188` | 8 | Two decimal arguments at `+F360` and `+1024C`. The second argument is 32 or 128. |
| `1AC`, `1B0` | 4, 10 | One unsigned byte at `+10728` or two at `+10760` and `+10764`. The output limits are three or seven bytes. |
| `1BC`, `1C0`, `1C4` | 4, 2, 2 | Digit atlas literals through `+107BC`, `+107D8`, `+109CC` and `+10A24`. |
| `318` | 4 | Byte at `+19FD0`, formatted at `+19FDC` and drawn at `+19FFC`. |

The equipment table at `+1C0D0` retains its five pointers. ITEM and VITAL
are slots 0 and 4. The sort table at `+1C934` retains eleven pointers.
NormalAbil and CombatAbil occupy slots 9 and 10. The table readers load
pointers at `+101DC`, `+19678` and `+1971C`. The groups at `+1C960` do
not select the final two slots. The Config reader uses the count and x
byte of each eight-byte record at `+1C124`. Manual and Auto occupy rows 15
and 16. Their group starts at 15 with count zero. Keep the count and
position bytes unchanged even in these dormant records.

All 23 command pointers at `+1BE80` lead to distinct terminated labels.
The nine counted groups at `+1BEDC` select 22. Pointer 13 still addresses
a complete Bttn label. Each category pointer, sort pointer and command
pointer is verified against its own allocation.

Task flags at `+1A004` through `+1A080` select `+1C9D4` or `+1C9DC`.
Both fields have four glyph positions and NUL. The call at `+1A0A8` uses
`0x8014FC90` with count 16. The first field retains the literal
`{byte(0xA0)}` spelling of its unmapped glyph. The other field uses the
ordinary character table. The GENE label at `+1CA08` reaches the width
reader at `+1A654` and draw at `+1A690`. The three bytes after its NUL
stay outside the allocation.

### Protected storage

The first routine begins at `+32C` and the last return delay slot is at
`+1A910`. The original 27,002 instruction words include branches and
delay slots. Direct calls leave the image for the resident executable,
GAME and the save overlay at `0x801EEC00`. The two save-overlay targets
are `0x801EEC30` and `0x801EFCA8`. The second overlay must be resident
for those calls. Table validation checks each of the 320 handler words
against the aligned local instruction extent.

| Dispatch tables, inclusive start offsets | Representative indexed reads |
| --- | --- |
| `4`, `154`, `194`, `1C8`, `2E0` | `+5060`, `+5820`, `+86AC`, `+E368`, `+FEB4`, `+110D0`, `+150D0` |
| `1B75C`, `1B794`, `1B800`, `1B860`, `1B898`, `1B8B0` | `+B5C`, `+182C`, `+3E10`, `+6620`, `+7770`, `+80A8` |
| `1B918`, `1B978`, `1B98C`, `1C0E4`, `1C11C` | `+8B28`, `+A96C`, `+A9C8`, `+10A9C`, `+11824` |
| `1C508`, `1C624`, `1C730`, `1C83C`, `1C98C`, `1C9E4` | `+132A4`, `+1723C`, `+18138`, `+19218`, `+19930`, `+1A2E8` |

The block starting at `+1A914` contains eight 164-byte records. Only
their first five bytes are names. The initializer at `+9C0` copies ten
16-byte blocks and a final word per record. The adjacent tables use
20 rows each, with strides 92, 8 and 16 at `+1AE44`, `+1B574` and
`+1B614`. The selector in `+32C` computes the first stride as
`4 × (8 × 3 − 1)`. The loads at `+784` through `+7E0` and the copy
loop at `+72C` use the other two.

The GAME routine `0x801AF390` walks triples of position and tile ID.
The menu stores 23 terminated lists at `+1B998`, three at `+1C2DC`,
three at `+1C868` and two at `+1C9F0`. Each ends with `00 00 FF` and
zero fill to the next word. The first list at `+1C2DC` repeats the
72-tile list at `+1BC54` byte for byte. The remaining tables describe
sprite rectangles, selectors, signed coordinates, menu state and working
buffers. Keep inter-object bytes such as `0A 0B 00 00` at `+1B988`
and `54 42 4C 00` at `+1CA5C` intact. Neither has an original text
reference. [The reader](../crates/bof3-text/src/qualification/menus/status.rs)
lists their boundaries and the instructions accessing each state group.

## Community menus

COMMU00 supplies the handlers for these overlays. Offsets in the code
column include the first instruction and exclude the first byte after
the final delay slot. The addresses in the third column are in COMMU00.

| Archive and entry | Code | First callback slot | Additional storage |
| --- | --- | --- | --- |
| COMMU01 #7 | `2C..3FB8` | `0x801F25F8` | List cues, marker positions, gradient colors, row maps and request state |
| COMMU02 #8, COMMU02B #7 | `50..9EA8` | `0x801F268C` | Board weights, prices, tile positions, keyboard, name buffer and card state |
| COMMU03 #6 | `44..CC8` | `0x801F26A4` | Sound selector, local ASCII renderer, input state and label pointers |
| COMMU04 #6 | `4..B50` | `0x801F26C0` | Two menu dispatchers and state at `+B74`. The text comes from separate resources. |
| COMMU05 #7 | `10..D50` | `0x801F26F4` | Notification flags, row counts, icon coordinates and tile positions |

The card overlays use page 2 of three 96-cell keyboards at `+9EAC`.
The draw loop at `0x801D94D0` and the selector at `0x801DA114` share
68 ordinary cells. The other cells encode blanks or button pairs.
The two one-byte currency markers at `+A0AC` and `+A0B4` use
`game-exact-literal`. The calls at `+267C` and `+293C` draw one glyph.

The seven default name slots at `+A458` use five bytes each.
`0x801D92F4` examines the low eligibility bit in successive 164-byte
character records. The code at `+6E98..+6ED8` copies a selected row to
`0x801DB080`. The draw at `+85BC` uses a limit of five and the commit
path at `+9E44` reads the same buffer. The `game-fixed-glyphs` codec
accepts ordinary characters and the observed raw glyph bytes, represented
as `{byte(0xNN)}`. A shorter name clears unused bytes. Command bytes,
embedded NULs and unrecognized raw escapes are rejected.

The six pointers at `+D00` in COMMU03 address TITLE, STEREO, MONO,
PLAY with EXIT, BWD with PLAY and FWD, and EXIT in that order.
The local renderer at `0x801D1714` uses printable ASCII. The outer
slots at `+D00`, `+D10` and `+D14` point to `+3C`, `+C` and `+4`.
Their respective capacities of 6, 15 and 5 include NUL. Their table
positions and encoding are known. Only the three middle active labels
have observed display evidence. Preserve all six pointers and alignment.
