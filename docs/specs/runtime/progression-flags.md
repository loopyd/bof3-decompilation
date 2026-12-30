# US progression flags and developer presets

Use the [flag matrix](progression-flags.csv) to look up a save bit or compare presets in the US PlayStation release. The 1,536 scenario and shared positions and the 32 dragon gene positions appear in separate banks. Each row identifies a physical bit by bank and hexadecimal index. Preset IDs and scenario numbers are decimal. The role column summarizes observed behavior or an interpretation of code. The game supplies no names in these tables.

## Dragon genes

The [dragon gene table](dragon-genes.csv) maps the 18 US menu names and the other 14 bits of the ownership word. The [flag matrix](progression-flags.csv) includes all 32 positions under `Gene`. The separately stored little-endian word at `80145548–8014554B` occupies save payload offsets `+C70–C73`. Keep it separate from the contiguous 192-byte progression block. Gene bit indices are hexadecimal. Battle rows, columns, action numbers and status IDs are decimal.

**All 18 genes correspond to `0x0003FFFF`**, stored as `FF FF 03 00`. The upper bits matter. With `FF FF FF FF` the menus still list the same 18 genes, but Ladon’s check fails. AREA143 entry 13 at `801F399C` compares the entire word. Equality selects message 82 at `801490A8`. Inequality selects 83 and writes 6 to `801D4285`. These are raw game IDs. In the one-based dialogue index they correspond to entries 83 and 84. The probe starts after the choice branch and stops at `801F39DC`.

### Gene masks in START and STATUS

The initializer writes a whole word from offset `+58` of the selected 92-byte start record. For decimal preset j the absolute file offsets are `0x72E9C + 92*j` in START entry 8 and `0x1B69C + 92*j` in STATUS entry 0. The store at `801D150C` replaces any prior mask. A nonzero word calls `801651DC` with skill `97` hex (Accession), even if only an upper bit is set. An empty mask skips the call. Skipping does not prove removal of an already learned skill.

| Presets | Word | Genes present |
| --- | --- | --- |
| 00–03, 16–19 | `00000000` | None |
| 04–08 | `00000041` | Flame, Defender |
| 09–13 | `00010049` | Flame, Shadow, Defender, Fusion |
| 14–15 | `00030049` | Flame, Shadow, Defender, Fusion, Infinity |

The [mask trials](gene-mask-trials.csv) cover zero, all 18 genes, all 32 bits, every single bit and the complete gene mask with each position inverted. PCSX-Redux executed both overlays from `801D14E4` to `801D153C` with the mask supplied in record 0. The skill columns use decimal 151 for the call and −1 for no call. Separate runs selected each unmodified record in each overlay and matched the 20 full START initializer RAM captures. GAME entry 0 at `801A7C2C` preserved the word. SHOP entry 0 at `801D6BCC–801D6C68` copied it to `800C2670` in the save buffer. The test stopped before card I/O. SLUS test, set, toggle and clear calls with the gene base isolated every bit within the word.

### Battle selection and status list

BATTLE entry 15 at `800A4818–800A4888` expands the low 18 bits to a three-by-six grid at `800B7070`. The [selection trials](gene-selection.csv) set the cursor bytes at `801462E6–E7` and enter `800A5330`. With a gene present, the call to `801502D0` requests `4172` hex plus the bit index. The names come from BATTLE entry 11, bank 1, one-based rows 371–388. The three question marks are the US name for bit `0D`. Menu hints describe the text associated with each gene. The trials do not test splice combinations or resulting combat stats.

With the selection list empty, the confirm path at `800A54F8` stores the zero-based index at `801463C4`, advances `801463C7` to 1 and clears the temporary cell. The ownership bit stays set. An absent gene requests `4000`, takes the `107` sound path and leaves the first selection at 255. The status routine at `801EAF98–801EB034` in START and STATUS writes ascending **one-based** IDs at `801ED878` and zero-fills to 18 entries.

### Story grants and field pickups

Direct SCENA03 blocks at `801F9598` and `801FC188` set Flame and Defender respectively. SCENA08 at `801FB82C` sets Shadow and Fusion together. Each preserved unrelated bits with initial words `00000000`, `80000200` and `FFFFFFFF`. Jono names Infinity in AREA144 dialogue 64. The grant follows a separate callback described below.

SLUS selector `10` at `8015B83C` tests the indexed bit at the gene base. The field interpreter at `801A3F3C` selected the listed object 633 (hex `0279`) at each of 13 locations when clear and omitted it when set. AREA075 also requires shared `41` clear. Placement offsets are decimal within the entry. Condition and response offsets are absolute file offsets in hex.

The probe entered each linked response separately with the gene clear. Values 0 and 7 at `80145F09` selected message `20F9` and the action listed in the gene table. Values 1–6 and 8–10 selected `20F8` with action zero. The response interpreter left the ownership word unchanged.

The [award trials](gene-awards.csv) continue past the response. With `80145F09` zero, the probe read the original word from the placement record, put it at object offset `+7C` and called GAME entry 0 at `801A17A0` with the interaction subrecord at `+74`. It skipped message display from `801A1830` to `801A186C` and verified the restored word at `801A1878`. GAME at `801A7878` uses bit 14 of that original word to choose the callback table. The 13 field objects use `C000` plus the response index. Their callbacks come from `801C85F0 + 4 × action`.

Each callback queues decimal state 44, phase 0 and the zero-based gene index at `801448EB–ED`. The probe called GAME at `801A7CAC` with `80143BB0` zero. The state table selects `801A83DC`. Its call at `801A8434` passes `801448EC + 0xC5C` to the bit setter. At the name request `801502D0`, the word equals its initial value OR the gene mask. Replaying placement then omits the object. The probe supplied interaction records directly, including a repeat with all 18 genes already owned. That repeat tests idempotence even where the object would be absent.

### Infinity in Dragnier

In AREA144 entry 13, the object at (33½, 29½) uses word `8000`. Response 0 at file offset `B64D4` requests message `0048` and action 3. SCENA13 dispatches through `801FB350` and table entry `801FBFC4` to `801FB414`. This callback sets SCENA13 `1C` and queues gene `11`. The same GAME state 44 routine then sets word mask `00020000`. The award trials used record 4970 with SCENA13 `1B` set.

[Independent placement trials](infinity-placement.csv) separate the two saved bits. With SCENA13 active in region 2 and `1C` clear, `1B` selects 4952 when clear or 4970 when set. Setting `1C` removes both records. Changing only Infinity ownership does not change either placement. Neither record appeared with SCENA12 or in region 0. Clearing just the gene therefore leaves a completed pickup hidden.

The [emulator mission identifiers](gene-missions.csv) include SHA-256 hashes for the PCSX-Redux binary, mission script and captured result. The probes exercised original US overlay code in controlled RAM. They bypassed walking, message rendering, animation and intervening frame scheduling. Combat outcomes for multi-gene combinations remain outside these ownership tests.

## Read a preset

Columns `P00` through `P19` give the result of the initializer’s flag loops. A `1` sets the bit, a `0` clears it, and `keep` preserves the incoming value. A zero does not imply that gameplay ignores the bit.

For example, `SCENA00 0x0F` has mask `0x80` at RAM `0x80144E89` and save payload offset `0x5B1`. Preset 00 clears it. Presets 01 through 19 copy it from START file offset `0x73575`. Its individual story effect remains unknown.

| Bank | RAM inclusive | Save payload | Rule for preset j |
| --- | --- | --- | --- |
| SCENA00–19 | `80144E88–80144F27` | `+5B0–64F` | Copy eight bytes per scenario below j. Clear every row from j through 19. |
| Shared 00–7F | `80144F28–80144F37` | `+650–65F` | Replace all 16 bytes with shared row j. |
| Shared 80–FF | `80144F38–80144F47` | `+660–66F` | The flag loops leave these 16 bytes untouched. |

The save offsets start at the payload corresponding to RAM `0x801448D8`. They exclude memory card framing. For bit b, add `b >> 3` to the bank base and apply mask `1 << (b & 7)`. Each scenario starts eight bytes after the previous one.

The shared rows can remove earlier flags. For example, shared `0x43` is set at 10, clear at 11 and 12, and set again at 13. Shared `0x42` is set only at 11. Presets 14 through 19 produce identical values in the shared table. Local rows 15 through 19 contain zeroes. No valid preset copies local row 19.

### GAME reset

The `GAME_reset` column describes a separate routine at `801A7C2C` in GAME entry 0. It copies 16 bytes from `801C84AC` to `80144F28` at the loop ending at `801A7C9C`. It sets shared `03`, `19` and `1B`, clears the other bits through `7F` and preserves every scenario bank and shared `80–FF`. PCSX-Redux returned the same result with all bytes clear, all set, and each byte set individually against zeroes. The probe called the routine directly. The result does not establish that a preset or save load executes this routine.

## Loading a scenario

The `scenario_load` column describes what happens when GAME entry 0 loads the row’s own scenario. The loader clears bits `00–1F` and preserves bits `20–3F`. Other banks, including shared memory, retain their values until the scenario handler runs. For example, loading SCENA06 clears the mouse flag `06` and leaves lighthouse bit `29` alone.

The loader at `801A7704` (GAME file offset `12704`) stores the scenario number at `80146870`. The word store at `801A776C` clears four bytes at `80144E88 + 8*s`. The store at `801A7788` points `8014686C` at that address. The request at `801A7814` uses archive ID `0x295 + s`. The loaded entry at `801F6C00` starts with tag `0x105 + s`. GAME looks up a pointer at `801C8454 + 4*s` and calls the first function in that table at `801A7858`.

The `first_dispatch` column records additional operations through the return at `801A7860`. SCENA08 sets shared `43`. SCENA13 sets shared `43` and clears shared `42`. SCENA16’s destination selector tests SCENA08 bit `01`. Blank cells indicate no additional operation observed at this boundary.

PCSX-Redux loaded SCENA00 through SCENA19 from the US disc using the game’s loader. The probe supplied the scenario ID and area sentinel `FFFF`, compared the loaded tag and function pointer with each archive, and observed all 192 bytes. Separate runs filled the region with `A5` and `5A` before loading. The first handler returned with phase 1 for every scenario. Later phases and save restoration can change these values.

## Locate the machine code

The [US disc manifest](../../../config/original-us-disc.json) identifies the source files by SHA-256. Offsets below start at the beginning of each file. Both EMI entries load at `0x801D0C00` and contain the same initializer bytes.

| Object | RAM | START.EMI entry 8 | STATUS.EMI entry 0 |
| --- | --- | --- | --- |
| Initializer | `801D0F2C` | `5832C` | `B2C` |
| Shared copy loop setup | `801D1318` | `58718` | `F18` |
| Scenario copy and clear setup | `801D134C` | `5874C` | `F4C` |
| First instruction after both loops | `801D1474` | `58874` | `1074` |
| 20 location and party records, 92 bytes each | `801EBA44` | `72E44` | `1B644` |
| 20 local rows, eight bytes each | `801EC174` | `73574` | `1BD74` |
| 20 shared rows, 16 bytes each | `801EC214` | `73614` | `1BE14` |

The caller passes j in `a0`. The initializer uses its low byte. The shared loop stores one byte at `801D1338`. The local loop compares the destination against `80144E88 + 8*j` at `801D1370`. The copy path advances the destination in the jump delay slot at `801D143C`. The clear path writes eight zeroes at `801D1440–801D145C`. The loop ends at the shared base.

The main executable `SLUS_004.22` supplies the set, clear, test, and toggle helpers at `8015B580`, `8015B5A8`, `8015B5D4`, and `8015B5F4`. Subtract `0x80096800` and add `0x800` for the file offset. The helpers take the base in `a0` and mask `a1` to eight bits. They do not enforce the 64-bit scenario boundary. For example, the SCENA08 call at `801FA9CC` reaches SCENA11 bit `0x08` through index `0xC8`.

## Interpret the evidence

The evidence column grades the individual gameplay assignment. The helper and phase 1 columns cover every bit in the 192-byte block, including those with no identified gameplay role. A direct initializer call does not establish a retail menu route. A controlled change to a record does not establish a unique story meaning.

| Evidence | What the row establishes |
| --- | --- |
| tested | A controlled run showed a changed placement, response, map operation, destination, handler decision or flag value. |
| preset | At least one preset sets the bit. No independent use has been tied to this particular bank. |
| unknown | No preset sets the bit and no individual use has been established for this bank. |

A reference such as `SCENA00#0+0x30D0` means entry 0 of SCENA00.EMI at absolute file offset `0x30D0`. The suffix identifies the operation or addressing method. `active` uses the selected bank. `caller` derives a possible bank from a calling placement. `fixed` uses an explicit bank. `spill` crosses a row boundary. Map and exit references point to data records. SLUS references use the executable’s file offsets.

## Individual bit checks

Use the matrix columns to distinguish bit operations, interpreter effects and scenario assignments.

- `helper_round_trip` checks the physical bit in SLUS. Starting with all 192 bytes set except the candidate, the probe calls test, set, test, toggle, toggle and clear with the actual bank address and index. The two tests return 0 and 1. After each call the probe checks all 192 bytes against the expected state. A pass establishes addressability and isolation within the flag region.
- `phase_1_difference` identifies the scenario and fill byte for which changing that bit altered the sampled dispatch. For example, `07/FF` means SCENA07 with all other bits set. `none` means the two inputs agreed on the observations below. This column covers one area per scenario, so a flag can have a confirmed role elsewhere and still show `none`.
- `forced_field_sites` counts distinct [field conditions](active-bank-conditions.csv) where the selected records changed with that bank supplied. Shared flags have no active-bank count. An active-bank condition applies whenever the caller supplies that pointer. A story assignment also needs evidence that the scenario reaches the condition.
- `forced_native_sites` counts distinct instructions in [active-bank code blocks](active-bank-blocks.csv) for that index. The same site can operate on different physical bits when the active bank changes.
- `preset_route_sites` and `warp_sites` split the field count by how the probe reached the area. Use `controlled_example` for one result and [field effects](field-effects.csv) for all setups. A route can cross story boundaries when the probe supplies coordinates.

### Phase 1 comparison across all banks

For each disc-loaded scenario the probe called GAME at `801A782C` with phase 1, primary 0 and step 0. It used the state restoration described under [Reproduce a row](#reproduce-a-row). On both `00` and `FF` backgrounds it inverted each of the scenario’s 64 bits and each of the 256 shared bits separately. The area IDs below are decimal. These inputs exercise selected handlers and do not establish where the player can travel.

| SCENA | Area IDs in scenario order |
| --- | --- |
| 00–04 | 031, 022, 027, 045, 042 |
| 05–09 | 079, 094, 105, 012, 049 |
| 10–14 | 120, 101, 134, 145, 193 |
| 15–19 | 174, 004, 000, 000, 000 |

The comparison covers RAM `80143000–80146FFF`, the flag helper calls with their arguments and return addresses, the stop PC and the first two arguments at external calls. The expected RAM difference is exactly the inverted bit. If the handler overwrites it so that both runs agree, the matrix records a difference. For example, SCENA07 sets shared `4F` in AREA105 on both backgrounds. A difference can therefore identify a writer even when no branch reads the bit.

SCENA17 reached `80161808` in phase 1. SCENA18 and SCENA19 returned at phase 2. A separate dispatch supplied phase 2, primary 0, step 0 and area 0 for SCENA17–19. Inverting each local bit against both backgrounds left the state and progress bytes unchanged relative to the corresponding baseline. All three returned to GAME without a flag helper call. In SCENA18 and SCENA19 the primary table at `801F6D78` or `801F6DDC` selects `801F6CA4`. SCENA18 returns there immediately. SCENA19 first checks mask 8 in the halfword at `80145AA8`, outside the flag region.

## Isolated code blocks

Rows marked `block` link by bank and bit to the [native block results](flag-blocks.csv). These are the narrowest gameplay checks. PCSX-Redux executed the indicated US overlay bytes from `start`, with the candidate clear and set and all other flags clear. Each row gives the call site, operation, stop PCs and final byte containing the bit. For a test the stop is the first instruction on the selected path after the branch delay slot. For a writer it is the return address of the helper. The recorded helper arguments identify the physical bit. Replaying the writes must reproduce the whole 192-byte region.

The probe supplied the active bank pointer at `8014686C` and bank number at `80146870`. Shared-only blocks used bank number 20 as a test fixture. The input register column identifies additional arguments for blocks that rely on earlier instructions. The probe started primary, step, progress and `80143BB0` at zero and bytes `801448EB–EC` at 255. The state columns report values common to both runs. The blocks skip earlier prerequisites and later events. A tested writer confirms the operation at that instruction. Its story label may still be an interpretation.

- In SCENA05 the writes to `28–2B` occur alongside steps 8, 16, 22 and 30 respectively. In SCENA09 the block at `801F8310` selects primary 8, step 30 and sets `16`.
- AREA041 reads the bank and bit tables at `801F42CC` and `801F42D0`. Indices 1 and 2 select shared `83` and `84`. Both clear paths reach `801F2CE4`. Both set paths reach `801F2CA8`. This checks the reader separately from the callback table at `801F568C`.
- AREA112 clears shared `3C–3F` in sequence. AREA106 at `801F3C4C` clears the two timer bytes and sets shared `52` and `53`. AREA100 at `801F37FC` sets shared `93` and clears `94`.

### AREA049 placement gate

The main program in AREA049 entry 14 tests SCENA09 bit `09` at file offset `CBB1E`. With the eight interpreter state bytes zero and `06` clear, flipping `09` alone leaves the selected records unchanged. With `06` set and `08` clear, setting `09` removes 15 records at entry offsets 4901, 4920, 4937, 4944, 4951, 4958, 4965, 4972, 4979, 4986, 4993, 5003, 5014, 5025 and 5046. With both `06` and `08` set it removes only 4901. This record selects response 16, where bit `3B` changes the reply.

## Scenario decisions and writes

Look up a matrix row’s bank and bit in the tables indicated by `handler_evidence`. Blank cells leave the earlier evidence unchanged. A tested write establishes when a bit changes. A story interpretation in the role column may depend on other code.

- [Decisions](flag-decisions.csv) compare a clear bit with a set bit at the same test instruction. The two inputs differ only in that bit. Each pair changed the observed state, progress, next call, call argument, or sequence of flag operations. Operations include calls that leave the byte unchanged.
- [Writes](flag-writes.csv) give one example per flag and writer instruction. The bit changed from its initial value. Replaying the recorded helper calls reproduces the addressed byte at the stop. Several instructions can contribute to the same final byte.
- `field` identifies a controlled field callback described below.

For example, at AREA024 the SCENA00 test at `801F9B30` selects phase 2, primary 8 when bit `06` is clear and phase 2, primary 0 when set. Primary 8 step 0 sets that bit before calling `801BE1B0` with argument 2. A different path, primary 5 step 0, sets `00–03` together and returns at step 1.

In SCENA02 primary 6 step 3, bit `07` changes which flags the handler resets. With all other bits clear, both branches clear `24` and reach `8015C058`. Only the set branch also clears `2B`, `2C`, `3E`, `35` and `09–0B` and sets `34`. In SCENA06 primary 7 step 10, the handler sets `1A` and `1B`, advances to step 11 and requests AREA092. Step 18 can set `1B` separately.

### Reproduce a row

PCSX-Redux loaded each scenario from disc through `801A7704` with area `FFFF`. After the first handler returned, the probe saved RAM `80143000–80146FFF` and restored it before each dispatch at `801A782C`. It supplied the decimal area ID at `80143F00`, set `80146864` and `80143BB0` to zero and `801490A4` to 2. It filled all 192 flag bytes with `fill`, inverted the listed exceptions and, for decisions, forced the named bit clear or set.

The input and output state triples give phase, primary and step at `80146872`, `80146874` and `80146875`. Progress lists bytes `80146864–67`. The site is the RAM address of the call instruction in the caller’s overlay, checked against the disc bytes. `return` means GAME regained control at `801A7860`. A call or area request stops at callee entry, before that function executes. The table gives selected first arguments. An area request at `8019FA28` establishes the requested ID only.

Phase 1 probes supplied area IDs 0–199 in SCENA00–16. Phase 2 probes supplied selected primary and step combinations in SCENA00–15. The probe did not populate the area’s actors or play the preceding events. Some combinations may be unreachable through normal play. The tables retain distinct observed outcomes and omit pairs with no observed change.

## Direct scenario callbacks

The matrix marks these results `callback`. After the disc loader selected the bank, the probe entered each routine or block at the indicated RAM address. It used phase 1, primary and step zero, area ID 121 and initially clear flags unless specified. The area ID is a test input. Only the code inside each block and the observed helper calls establish the result. The probe allowed the session routines at `8015C058`, `8015C088` and `8015C100` to execute. State pairs below give decimal primary and step.

| SCENA | Entry or block | Observed result |
| --- | --- | --- |
| 01 | `801FE0A4` | Only `03` set and `04` clear selects 5/0 and returns 1. The other three combinations return −1. |
| 02 | `801FD290`, `801FD2B8`, `801FD65C` | Set `0D`, `0E` and `31`, respectively. |
| 05 | `801FD178`, `801FD208` | Only `06` set and `09` clear sets shared `26` or `25`, respectively, and reaches `8015DF18` with cue `0x202`. The other combinations return −1. |
| 06 | `801FCEC0`, `801FCF98` | The first selects 2/10 if `05` is clear and leaves 0/0 if set. The second sets `0C`. |
| 07 | `801FD3FC`, `801FD45C`, `801FD4C4` | Set `0A`, `0B` and `0C`, respectively. The outer two reach `801BE1B0` with 3 and 9. The middle one reaches `80166180` with 5. |
| 08 | `801FE3BC`, `801FE404`, `801FE44C` | After the position checks, each clear bit in `18–1A` sets itself and requests the corresponding cue `0x201–203`. A set bit skips the cue and reaches `801FE3F0`, `801FE438` or `801FE480`, respectively. |
| 09 | `801FC788`, `801FC7E8`, `801FC810` | Set `0E`, `10` and `14`, respectively. |
| 09 | `801FDC1C` | Clear `2C` selects 9/20 and returns 1. Set `2C` leaves 0/0 and returns −1. |
| 10 | `801FDA74` | Sets `19`. |
| 11 | `801FAA74` | With argument zero, clear `00` selects 1/0 and set `00` selects 1/60. Both return 1, regardless of `04`. |
| 12 | `801FC80C` | With argument zero, set `00` selects 2/60 and returns 1. Clear `00` leaves 0/0 and returns zero. |
| 12 | `801F7348`, `801F7518` | Both select 5/25 and reach `80196070` if `2E` is clear. Both return at 0/0 if set. |
| 14 | `801FA9C8` | Steps 0 through 5 set `15`, `16`, `17`, `19`, `1A`, `1C` and reach `801BE1B0` with 1, 2, 3, 6, 7, 0, respectively. |
| 14 | `801F7240` | With byte `80143F03` equal to 1, clear `18` sets itself and requests 4 at `801BE1B0`. Set `18` skips to `801F728C`. |
| 15 | `801FDF04` | Sets `0C` and changes the halfword at offset `0x7E` in a zeroed record to 1. |
| 16 | `801F6E30` | Clear `01` sets itself and selects 3/0. Set `01` leaves 0/0. |

### Chrysm pressure units in SCENA09

All five callbacks return 1 and select primary 8. With bit `3D` clear, each selects step 5 without setting its unit bit. With `3D` set, the callbacks select distinct steps and set the bits below. The pressure labels come from AREA119 messages. The callback runs establish the flags and state transitions only.

| Entry | Bit set | Step |
| --- | --- | --- |
| `801FD8F0` | `18` | 0 |
| `801FD978` | `19` | 1 |
| `801FDA04` | `1A` | 2 |
| `801FDA90` | `1B` | 3 |
| `801FDB1C` | `1C` | 4 |

## Shared mechanisms in field callbacks

These probes loaded US AREA entry 13 at `801F2C00` and entered the listed routines directly. Bit numbers are hexadecimal. Choices, selector values, counts and action numbers are decimal.

### Relay Point in AREA112

At `801F3730`, choice byte `801490C7` controls two shared bits. The **low bit of the choice is 35** and the high bit is 34. The table gives the result for all four initial bit pairs when SCENA13 bit `10` is set.

| Choice | Shared 34 | Shared 35 | Halfword at 801490A8 |
| --- | --- | --- | --- |
| 0 | clear | clear | 3 |
| 1 | clear | set | 4 |
| 2 | set | clear | 5 |
| 3 | set | set | 6 |
| 4 | keep | keep | 65535 |
| 5 | clear | clear | 8 |

The routine sets shared `33` even for choice 4. If SCENA13 bit `10` is clear, it then clears `33` and replaces the halfword with 2 for every tested choice. The two selection bits still follow the table.

### Dauna Mine in AREA109

Shared `0E`, `0F` and `10` contribute 1, 2 and 4. The reader at `801F2D04` returns the packed value plus one, including 7 and 8 for stored values 6 and 7. With arguments 28 and 6, byte `80145E98` equal to 3 and shared `1C` clear, the updater at `801F2D78` stores `(value + 1) % 6` by `801F2E54`. Values 5, 6 and 7 become 0, 1 and 2. Setting `1C` or supplying state 2 makes the updater return zero without changing the counter.

### Momo’s Tower in AREA042

At `801F3E00`, only the combination with both `0B` and `11` clear sets `0B` and writes 7, 10 and 900 to `801448EB`, `801448EC` and the halfword at `801448EE`. The other three combinations leave the zeroed timer fields alone at `801F3E6C`.

At `801F4188`, any missing switch among `12–15` takes the branch to `801F435C`. With all four set, only a clear `11` reaches `801F41F4`. A set `11` returns without entering that block.

### Fisherman’s rewards in AREA114

The routine at `801F2E48` reads selector `801454EC`. Grant A calls `801650B4` with group 3, item `0x2D`, quantity 3 and sets `96`. Grant B calls it with group 3, item `0x33`, quantity 1 and sets `97`. When both occur, B comes first.

| Selector | Condition | Result | Action | Next state |
| --- | --- | --- | --- | --- |
| 9 | Any | None | 1 | 1 |
| 10 | 96 clear | A | 2 | 5 |
| 10 | 96 set | None | 5 | 1 |
| 11 | Both clear | B then A | 3 | 5 |
| 11 | 97 clear, 96 set | B | 6 | 5 |
| 11 | 97 set | None | 5 | 1 |
| 12 | Key 0x0F present | None | 5 | 1 |
| 12 | Key absent, both clear | Key, B then A | 4 | 10 |
| 12 | Key absent, 97 clear, 96 set | Key and B | 7 | 10 |
| 12 | Key absent, 97 set | Key only | 8 | 10 |

The probe varied both flags and the presence of key `0x0F` in an otherwise empty 32-byte list at `8014544C`. It recorded the key byte, grant arguments, flags and registers `s0` and `s1` at `801F2FEC`, before the action call. The grant arguments describe requests. The probe did not measure final inventory quantities.

## What changes with the active bank

The [active-bank block table](active-bank-blocks.csv) covers native helper calls that load their base from `8014686C`. For each row the probe supplied each of the 20 bank pointers and corresponding scenario IDs. With all other bits clear, it ran both values of the indexed bit. All banks produced the listed stop PCs and final byte. The probe checked the effective bank, index, return address, helper instruction and resulting flag region. The stop conventions match the [isolated blocks](#isolated-code-blocks). BOSS018 represents the byte-identical entry 16 in BOSS019 and BOSS020.

A second run loaded each scenario at `801A7704` and retained its ID and bank pointer. The probe installed the overlay bytes for each block, invalidated the emulator instruction cache after each copy, cleared the flag region and supplied each bit value. All 76 rows reproduced their helper arguments, branch stops and final flag bytes for all 20 banks. Where a bit lacks field results, `controlled_example` gives one such direct block result if available. Overlay selection and the initial PC were supplied manually.

The block start matters. AREA034 at `801F2C88` reads active `03` for any supplied bank. The preceding branch at `801F2C80` requires scenario 8 on that path. This excludes the block as evidence of an ordinary use of SCENA10 or SCENA11 bit `03`. In AREA078 the two rows for `801F2C50` reflect two inputs. Choice 0 executes the instruction at `801F2C38` that selects `16`. Choice 1 arrives at `801F2C3C` with `a1` already equal to `17`. Both blocks write 30 to `80146864`.

In AREA012, a clear active `0E` reaches `801F2C24`, where the code subtracts two from an object halfword at offset `0x0A`. Set skips to `801F2C40`. In AREA082 a clear `04` reaches the action call with 3. Set reaches the instruction that substitutes 8. AREA099 toggles active `1F`. These results establish effects at the supplied block entries. A matching preset bit alone cannot place the event in that scenario.

The word at `8014686C` points to the active bank. A caller can select a different bank without changing the helper instruction. The following branches were exercised with each of the 20 bank pointers. The destination checks below tie the arena and dockside records to specific scenarios. The SCENA05 battle requests below establish which bank survives the boss load. Forcing a bank does not establish that the game visits the area with that bank active.

BOSS018, BOSS019, and BOSS020 have identical entry 16 payloads at file offset `AC000`, loaded at `800C1800`. The table gives the result for the object pointed to by `801EB4E8`. Its offsets are hexadecimal.

| Active bit | Branch entry | Initially clear | Initially set |
| --- | --- | --- | --- |
| `33` | `800C1D40` | Write `800C2C74` to +EC | Write `800C2C80` to +EC |
| `34` | `800C1CF8` | Write `800C2C5C` to +EC | Write `800C2C68` to +EC |
| `35` | `800C1890` | Set bit 35 | Restore the pair at +94 and +96 |
| `36` | `800C1A2C` | Set bit 36 | Restore the pair at +94 and +96 |
| `37` | `800C1BC8` | Set bit 37 | Restore the pair at +94 and +96 |

The restore path copies halfwords from `801FD700` to +94 and `801FD6FE` to +96. The first visit leaves those fields unchanged at the branch join. The pointer selection paths leave their input bits unchanged.

### SCENA05 battle requests

The emulator loaded SCENA05 from disc and entered each request at the listed call to `801C7A54`. At `801FB658` the request ID was in `801462EA`. GAME resumed at `80197D88` and called the disc loader at `80197DEC`. The probe waited for completion through `801A7794` and compared all 5,588 bytes at `800C1800` with entry 16. The bank stayed at `80144EB0` throughout the sampled stops.

| Request PC | Boss ID | Byte at `80146875` (decimal) | Archive index at `80146468` |
| --- | --- | --- | --- |
| `801FA090` | 18 | 25 | `1BD` |
| `801FA508` | 19 | 34 | `1BE` |
| `801FA69C` | 20 | 40 | `1BF` |

After each load the probe entered all three branches for `35–37` with the bit clear and set. The joins at `800C18E4`, `800C1A80` and `800C1C1C` left byte `80144EB6` at `20`, `40` and `80` respectively. A zeroed object retained zeroes when the bit began clear. With the bit set, the object received the supplied halfwords `1234` and `5678`. These checks skip intervening game states and use a substitute object. They establish the SCENA05 effect under direct callback entry. The battle timing and on-screen meaning of those fields remain unverified.

### Dockside callback

In AREA094 entry 13, code at `801F2CEC` (file offset `CD0EC`) tests active bit `16`. If clear, it sets the bit and reaches the call at `801F2D14`. If set, it skips that call and continues at `801F2D4C` to test bit `1A`.

## Which scenario selects each interaction

These controlled paths use the bank pointer set by GAME. All bit indices are hexadecimal. Coordinates, record offsets within an entry, response indices, and message numbers are decimal. The probe selected each placement and ran the linked response separately.

| Scenario and bit | Placement and prerequisites | Clear | Set |
| --- | --- | --- | --- |
| 06 `06` | AREA041 record 6527 at (20, 15), region 0, response 6 | Mouse prompt 83 | Short response 80 |
| 08 `12` | AREA021 record 935 at (11½, 25½), bit `0F` set, response 0 | Request for help 47 | Thanks 51 |
| 09 `3B` | AREA049 record 4901 at (29, 58), region 0, bit `06` set and `09` clear, response 16 | Message 178 and action 12 | Message 179 without the action |

For both values of each flag, only the scenario listed selected the placement among all 20 loader inputs. AREA077 works differently. Its record 14333 at (39, 7) requires SCENA06 bit `27` set and `2A` clear in region 0. The object appeared for all 20 active banks with those prerequisites. Response 0 uses the **active** bit `29`. Both branches select message 19. Only the clear branch requests action 11. The fixed placement bank alone cannot identify the response bank.

### Arena and dockside destinations

For the following paths the emulator loaded the scenario from disc. The probe entered the named transfer block, supplied the destination’s field data and prerequisite flags, then called GAME’s region selector at `801A0348` and placement interpreter at `801A3F3C`. These checks cover the destination behavior. They skip the earlier story events that lead to the transfer.

- SCENA05 at `801FB048` requests AREA079 at (195, 14). The region selector returns 9. With bits `1E` and `1F` set and `20` and `22` clear, bit `33` switches record 2331 to 2349 and bit `34` switches 2292 to 2310. All four combinations select independently. Each pair changes the first record byte from `72` to `73` and retains the position and object ID.
- SCENA06 at `801F8D04` requests AREA094 at (51, 33). The region selector returns 0. With `0D`, `0F`, and `11–14` set and `1C` and `1F` clear, the interpreter selects record 3112 at (53, 33). Callback slot 3 at file offset `CF6F0` points to `801F2CB4`. With choice byte `801490C7` equal to 1, the callback selects message 88 and follows the bit `16` paths described above. The probe invoked the callback directly.

## Field conditions by active bit

Use the [active-bank conditions](active-bank-conditions.csv) to look up a field condition independently of the scenario assignment. For example, AREA007 at file offset `B34F4` reads bit `19`. Setting it removes seven placement records and adds four in the recorded setup. Every forced bank produced that change. This does not make AREA007 a confirmed use of SCENA06 bit `19`.

The table lists only cases where the interpreter reached the condition with both bit values and the selected records changed. The bank column lists the successful inputs under the enclosing conditions. A missing bank does not prove that no other setup can reach the site.

- The condition offset is absolute within the EMI file. Added and removed offsets are decimal byte offsets within the specified entry, relative to its load base `801F2C00`.
- Response table `-1` means the main placement program. Other values select a response program. Message `65535` is the initial sentinel. The message and action columns give the halfword at `8014699C` and the byte at `8014699A`.
- The eight state bytes are decimal values at `80146864`, `80146865`, `80146866`, `80146867`, `80146874`, `80143F03`, `80146871`, and `80145F09`, in order. Other set bits are prerequisites in the selected bank.
- The interpreter starts at GAME entry 0, `801A3F3C`. The probe records selected commands at `801A4BF8`. For main placements it redirects the command handlers to `801A4D20` to isolate selection. An added record establishes selection, not the final rendered scene.

AREA079 entry 13 contains two inverted tests of bit `3C` at file offsets `CC717` and `CC76B`. With state byte `80143F03` equal to 7 and bit `3B` set, only a set `3C` reaches the inner test. Its clear branch therefore cannot select the records at entry offsets 1902, 1918, 1934, and 1950 while the bank and bit stay unchanged. This explains the missing inner row.

### Field effects after loading each scenario

[Field effects](field-effects.csv) pairs each of the 232 active conditions with every bank listed for it in [active-bank conditions](active-bank-conditions.csv). All 4,276 pairs changed selected records in the emulator. Each row compares clear and set with the same prerequisites. The probe checked the interpreter’s effective bank at `8015B66C` for that condition on both passes.

1. Apply the preset flag bytes with the untouched shared tail zeroed. Load the scenario at `801A7704` and check its tag and phase at `801A7860`. Keep the scenario ID at `80146870` and pointer at `8014686C` that GAME installed.
2. Restore the post-load state for each destination. For the 1,955 `exit` rows start at the preset area and follow each source area and decimal slot in `exit_slots`. For the 2,321 `warp` rows supply the destination directly. Both methods copy the field entry to `801F2C00` and supply the area ID. They skip walking, collisions, intervening story events and scenario redispatch.
3. Restore the post-load flags before each variant. Zero 16 bytes at `8014544C` and four at `80145548`. Apply the eight state bytes in the order above and the listed flag overrides, then change the target bit. Call `801A0348` with the listed region sample coordinates and verify the sixth state byte against its return value. These coordinates can differ from the object position.
4. Run the placement root with command handlers redirected as above. For a response, restore the handlers and enter the response root separately. A `linked` row selected the specified placement on both passes. A `response` row establishes only the response script result. All 300 `clear only` rows are AREA078 bit `3D`. Setting it removes the linked placement, so the set-side reply required direct entry. Message and action columns apply to response rows.

[Area exits](area-exits.csv) covers the 1,523 nonzero-span records in field table 8 with destination below 200. Each row gives the absolute source offset and zero-based slot. With byte `80146258` clear, the probe supplied the record’s x, z and source area to `801A0048`. It checked destination `80143F10` and both 16.16 coordinates at `80143F14` and `80143F18` against the record’s 8.8 values. Coordinates in the CSV are in map units. Matching the result at a supplied position does not establish ordinary access to that position.

For SCENA06 the exit sequence `045/15 065/16 087/7 076/1` led to AREA077. The probe sampled region 0 at (35, 29), set SCENA06 `27` and cleared `2A`. Both passes selected record 14333. The response at `CBE14` read SCENA06 `29` and retained message 19 while changing action 11 to 0. This ties the response to the same bank as its placement prerequisites in this setup. Other active banks can still run that response.

The AREA079 inner condition at `CC76B` was also checked separately in all 20 loaded scenarios. At (94, 31) with `3B` set, clear `3C` selected 1818, 1834, 1850, 1866 and 1882 and skipped the inner read. Set `3C` reached that read and selected none of the four inner records. The inner site has no independently switchable pair under a stable flag value.

## Remaining assignments

Of the 767 positions with no preset value of 1 and no established individual role, 580 have an effect with a forced scenario bank. The other 93 scenario positions lack a matching effect in either active-bank table. The remaining 94 are shared bits `2B`, `78` and `99–F4`. The reset and helper results cover them all. None of these observations proves a bit is unused.

Of those 580 positions, 477 changed field records with the scenario loader’s own bank. The probe reached 244 by supplying exit coordinates and the other 233 by loading the destination directly. The remaining 103 have native block evidence only. An exit sequence alone cannot assign an event to a story chapter. For example, the probe can take SCENA01 into the arena by skipping intervening events.

A separate check compared the 2,450 field rows for unresolved bits against direct calls to `8019FA28` in SCENA00–19 entry 0. A backward scan of up to 29 instructions including the delay slot recovered candidate area IDs below 200 at 354 calls, giving 148 distinct scenario and area pairs. None matched the scenario and area together for an unresolved field row. The scan does not follow control flow or resolve every computed argument. It cannot rule out indirect routes, world map travel or visits through exits.

Filter the matrix by `preset` to find the 31 bits that the initializer sets without an established individual use in their own scenario. Eight lack a matching index in the placement and response interpreter results. Native callbacks are a separate source of evidence.

| Scenario | Bit indices in hex |
| --- | --- |
| 00 | 0F |
| 01 | 0E |
| 02 | 39 |
| 05 | 15 |
| 09 | 35 |
| 11 | 0D |
| 12 | 0D, 0E |

The native blocks supply matches for four of these eight positions. AREA012 reads `0E`, AREA094 sets `15` and BOSS018 reads and sets `35`. That leaves SCENA00 `0F`, SCENA02 `39`, SCENA11 `0D` and SCENA12 `0D` without either type of match.

For the other 23 preset-only positions, 14 changed field records via supplied exit coordinates and nine required direct area placement. A normal transition into the corresponding area with that bank selected would provide stronger evidence. Treat the `unknown` rows as open even where entire bytes are cleared or saved together.

### Phase 1 probe limits

Of the 31 preset-only bits, the loader clears 19 and preserves 12. To isolate each bit after loading, the probe dispatched phase 1 through GAME at `801A782C` with each area ID from 0 through 199. It restored RAM `80143000–80146FFF` before each dispatch, filled the active bank with zeroes or ones, then compared that baseline with a single bit inverted.

No pair differed in the observed bytes at `80146872`, `80146874`, and `80146875`, the sequence and arguments of the four flag helpers, or the stop address. No helper addressed the candidate bit. These tests supplied an area ID without playing through the area. They do not cover all event states, direct memory reads, later phases, or effects inside the stopped calls.

The normal stop is the handler return at `801A7860`. The table lists every earlier stop at an external call. Each entry gives the decimal area ID and hexadecimal stop PC. The two columns refer to the baseline before flipping the candidate bit.

| Scenario | Other bits clear | Other bits set |
| --- | --- | --- |
| 00 | 1 at `801BE1B0`, 2 at `80154FD8`, 4 at `8015C088`, 25 at `8015DF18` | 1 at `801BE1B0`, 25 at `8015DF18`, 31 at `801BE1B0` |
| 01 | 0 at `80161BBC`, 7 at `8015C088`, 9 at `8015C088` | — |
| 02 | 15 at `8015C088`, 26 at `8015C058` | 26 at `8015C058` |
| 05 | 69 at `80161BBC`, 78 at `80161BBC` | — |
| 06 | 53 at `801C1DF0` | — |
| 09 | 39 at `801C601C`, 41 at `8015C088`, 53 at `801C601C` | — |
| 10 | 94 at `801A4BC0` | 131 at `8015DF18` |
| 11 | — | — |
| 12 | 134 at `8015C088` | — |
| 14 | 141 at `801C1DF0`, 142 at `801C1DF0`, 150 at `801C1DF0`, 172 at `8019601C`, 193 at `801C1DF0`, 197 at `801BE1B0` | — |

### Phase 2 probe limits

The [phase 2 inputs](phase-2-inputs.csv) give the area ID, primary and inclusive step ranges for each scenario. The last column lists the preset-only bits inverted one at a time for every step in that row. Blank entries indicate that only the general handler study used those states.

For each listed bit, the probe compared two backgrounds, all 192 bytes clear and all 192 bytes set. On each background it restored the dispatch inputs and inverted only the candidate bit. No helper addressed the candidate. Both sides produced the same state triple, four progress bytes, sequence of helper calls and arguments, and stop PC. At external stops the first two argument registers also matched.

This still leaves possible uses after the stop, under different event prerequisites, in unobserved memory, or through the active-bank field conditions. The initializer remains the only confirmed reason to assign these 31 bits to their respective scenarios.
