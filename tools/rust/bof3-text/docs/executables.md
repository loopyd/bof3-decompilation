# US executable text and protected storage

The [executable reader](../crates/bof3-text/src/readers/executable.rs)
identifies allocations by a digest with just the editable fields masked.
The [coverage reader](../crates/bof3-text/src/qualification/resident.rs)
requires the complete original digest, PS-X header, load address, entry PC,
stack and stored length. These are different checks. An edited copy can be
reopened without counting as an original. File position is `0x800 + VA - load`.
An exclusive end address never contributes a byte.

| Image on the US disc | Load | Entry | End of stored image |
| --- | --- | --- | --- |
| SLUS_004.22 | `0x80096800` | `0x8014AA0C` | `0x801F7000` |
| LOGO/LOGO.EXE | `0x801CE000` | `0x801CE724` | `0x801EB800` |

LOGO's header contains the Japan territory string. The US disc identifies
this copy. The header alone cannot qualify a Japanese release.

## Editing diagnostics

Use `analyze` to list the allocations, including the final NUL in each
capacity. Keep every original directive, width and argument position. A
shorter edit zero-fills its own allocation. Padding, paths and the pointer
words referencing each string remain unchanged. The following site groups
supplement the [executable text formats](formats.md).

| Address | Bytes | Output and reader |
| --- | ---: | --- |
| `0x8014A19C` | 5 | CD name returned at `0x801755FC` and `0x80175630` |
| `0x8014A528` | 20 | Directory record at `0x80177860`, `%08x %04x %04x %s` in order |
| `0x8014A5A4` | 26 | Position, length and name at `0x80177BA0`, three `%02x` followed by `%8d` and `%s` |
| `0x801CE000` | 16 | Boot message at `0x801CF0A4` |
| `0x801CE0C0` | 5 | CD name returned at `0x801CFE40` and `0x801CFE74` |
| `0x801CE204` | 13 | Shared diagnostic at `0x801D0AE0`, `0x801D0D68`, `0x801D11D8` and `0x801D18D4` |
| `0x801CE258`, `0x801CE26C` | 20, 6 | Literal and `%d` at `0x801D09EC` and `0x801D0A00` |
| `0x801CE2F4`, `0x801CE318` | 9, 22 | Literals at `0x801D1644` and `0x801D1BFC` |
| `0x801CE330`, `0x801CE348` | 23, 18 | Literals at `0x801D1DEC` and `0x801D1E34` |
| `0x801CE35C` | 21 | Hexadecimal `%x` at `0x801D309C` |

The name-returning routines have output kind `cd-name`. The calls that print
a literal directly have no format arguments. The format columns above show
argument sequences only. Preserve the source's own line breaks, tabs and
punctuation when an unchanged export is required.

## Reading the coverage ranges

SLUS starts by clearing BSS to `0x80190C60`. Ten reserved overlay slots have
a leading ID and zero-filled file storage. Their boundaries follow the EMI
destinations read by `0x801625E4` and copied by `0x80162C14`. Loading an
overlay changes RAM ownership. The on-disc slot bytes still belong to SLUS.

* In `0x8014AA04..0x801682E0`, the startup constants at `0x8014AAB8` and
  five copy targets at `0x801640C0` interrupt the instruction stream. The JR
  at `0x801640B8` indexes the latter. The computed branches within the
  unrolled copier use twelve-byte units. The dispatchers around `0x80164914`
  use separate tables with null separator words. The conversion jump at
  `0x8017E6B4` uses 45 pointers at `0x8014A950`. Both `d` and `i` resolve to
  `0x8017E700`.
* Direct calls outside resident code enter GAME, the slot 610 overlay at
  `0x801D0C04` from `0x8014EC94`, or the AREA189 entry at `0x801F2C04`
  following the world check at `0x801527F4`. The 200 pointers at `0x8017F974`
  identify area descriptors. Their `+0x34` field selects the local handler
  table used at `0x801513B8` and `0x8015175C`. GAME uses a separate directory
  at `0x80181164` for eight-byte records.
* Resident menus copy handler pointers to the active stack frame before
  selecting an entry. At `0x80150E80` the two destinations are `0x80150E98`
  and `0x80150F08`. The dispatch at `0x8015A90C` indexes the eleven GAME
  pointers at `0x801C83D8`. For `0x80155C88` the four nonresident
  destinations match the cell renderers in MAGIC102 entry 3. The two field
  command lists at `0x8017F8F0` and `0x8017F8FC` supply three and four
  handlers. These classifications depend on the selected overlay and valid
  indices. They make no claim that every branch executes.
* Psy-Q function boundaries, object markers and original branch targets
  separate library code from constants. The two square-root branch targets
  `0x80178730` and `0x801787C8` also serve as delay slots. The original
  `libgte/mtx_006.o` data and relocations distinguish the two diagnostics
  at `+0x290` and `+0x2C1` from the unreferenced bytes at `+0x2EA`.
  The latter stay intact. SDK IDs, BIOS executable paths, lookup alphabets,
  ISO signatures and directory keys are also protected.
* The two 888-word sector directories at `0x80182444` and `0x801D7DE4`
  agree. LOGO stores a writable VLC word at `0x801D7544` between code
  sections. The first 32 primary VLC records at `0x801DAC24` contain zero
  first words. That path reads the secondary table at `0x801D7788` and
  skips the unused second word of each record. The BSS loop ends at
  `0x801ECEC0`. Coverage stops at the file-backed end `0x801EB800`.

The coverage output retains narrower previously verified spans and their
reader descriptions. A checked storage range neither extends a text allocation
nor authorizes changes to code, tables, padding or unreferenced data.
