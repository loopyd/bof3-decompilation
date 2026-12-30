# End-to-end PS1 reverse-engineering workflow

## Phase 0: define the question

[Define](../SKILL.md#route-the-task) target, scope, deliverables and proof. Replace "understand engine" with testable hypotheses and bounded replays: identify PsyQ calls, recover a function/callers, explain a system/structures, map overlay loading, produce matching C or compare revisions.

## Phase 1: provenance / immutable inputs

[Record provenance](runtime-and-replays.md) in `templates/case-manifest.yaml` format: case ID, extraction tools/commands and hashes of disc tracks, executables, overlays, BIOS, symbols, replays and sibling revisions. Keep originals read-only.

Use `out/`: snapshots `out/reverse/snapshots/<encoded-target>.json` (`bof3_harness({"action":"analysis rz-project"})`), index `out/index/`, matching `out/matching/`, `out/permuter/`, `out/asm-diff/`. Otherwise use `.agent-work/psx-rizin/<case-id>/`.

## Phase 2: disc / filesystem inventory

[Inventory](overlays-and-assets.md): parse `SYSTEM.CNF` to boot path; inventory every ISO entry and raw track range, including `.BIN`, `.DAT`, extensionless files. Per candidate record magic/entropy, PS-X EXE magic, MIPS calls/jumps, RAM-looking words, strings/paths/assertions, alignment/padding, loader read sizes/CD sectors, and raw/compressed/encrypted/relocated/interpreted state. Raw MIPS scanning is triage, not proof.

## Phase 3: address model

[Map addresses](psx-abi-and-addressing.md) before naming:

| identity | source offset | runtime range | alias range | lifetime | evidence |
|---|---:|---:|---:|---:|---|
| main payload | file + `0x800` | header text address | KSEG aliases | process | PS-X EXE header |
| overlay A | raw + `0` | loader destination | KSEG aliases | level 1 | write breakpoint |

Classify addresses: file offset · sector/LBA + intra-sector · executable payload offset · runtime VA · physical RAM · overlay-relative. Use a PS-X EXE parser for header conversions; never apply the 0x800 formula to an arbitrary overlay.

## Phase 4: static baseline

[Map](rizin-playbook.md): extract EXE payload, map at text load address, analyze conservatively; export baseline JSON before manual edits. Review startup, GP/stack init, BIOS calls/vectors, `.ctors`, library startup/heap, main loop, callback registration, CD/file loader, overlay manager, controller input, VBlank, GPU ordering tables, and sound/CD-XA paths.

## Phase 5: function boundaries

[Rank roots](rizin-playbook.md): entry → direct `jal` targets → callback pointers → jump-table targets → runtime-executed addresses → symbol/signature matches → plausible prologues (lowest). Validate incoming/outgoing edges, delay slots, tail calls, shared epilogues, literal/data pools, merged neighbors, and non-returning functions. Store commands, disassembly, xrefs, decompiler text, trace observations as function-local artifacts, not screenshots.

## Phase 6: calls / args / returns / globals

[Per call](psx-abi-and-addressing.md): a0 to a3 definitions → stack arg stores → `jal`/`jalr` delay slot → target's first arg reads → v0/v1 consumers → all call sites → runtime values across representative replays. Separate facts ("a0 read at offset 0x18") from inference (`[INFERRED] a0 is a Player pointer`). GP may vary by module/function; never force one value across overlays.

## Phase 7: structures / offset ledger

[Log accesses before types](symbols-signatures-and-types.md), keyed by `(base-role, allocation/lifetime, offset, width, signedness)`. Correlate static offsets with watchpoints/replay transitions; names must explain all known reads/writes. Distinguish arrays from structures; derive stride from MIPS multiply/shift and verify `index * stride + field`.

## Phase 8: indirect control flow / xrefs

[Trace each `jalr`/register jump](command-reference.md#xrefs): backward-slice target → table base/index → element width → absolute/relative/relocated → bounds/default → enumerate targets → breakpoint/replay validation → reviewed manual xrefs. Cover state dispatch, vtables, callback arrays, BIOS/library callbacks, overlay entry tables, switches, and script opcodes. A RAM-looking word never proves an xref.

## Phase 9: symbols / library ID

Before renaming, [search and import symbols](symbols-signatures-and-types.md) by source priority. Track provenance per name. PsyQ ID requires exact signatures plus call graph, constants, MMIO/BIOS use, strings/assertions, parameter behavior and sibling-build matches. Mark colliding short wrappers ambiguous.

## Phase 10: overlay lifecycle

[Prove](overlays-and-assets.md) source on disc, read/decompression size, destination, cache flush, relocation/fixups, entrypoint registration, and unload/replace event. Build replay timelines; compare raw files to runtime dumps to expose decompression, relocation, or mutable data appended to code.

## Phase 11: replay-driven dynamic analysis

Use minimal deterministic built-in and recorded scenarios. Follow [runtime capture](runtime-and-replays.md) for function entry/return logs. Instrument indirect targets, overlay writes, alloc/init, field reads/writes, file/CD reads, input, frame/VBlank and DMA/GPU/SPU. Narrow the window before full CPU traces.

## Phase 12: instruction reconciliation

[Reconcile](command-reference.md#core) Rizin `pdf`/`pd` instructions, xrefs,
proposed C and runtime facts; preserve disagreements. Check delay slots, signedness,
pointer aliasing, GP-relative globals, switches, shared tails/epilogues, 64-bit
register pairs and GTE macro semantics.

## Phase 13: matching decompilation

After semantic recovery stabilizes, follow [decomp-build-diff.md](decomp-build-diff.md). Pin compiler/assembler/linker versions, section order, symbol map and split. Match one function at a time; record flags/score. Asm diffs show compiler behavior, not semantics. Rerun scenarios after replacement where feasible.

## Phase 14: audit / handoff

[Deliver](../SKILL.md#deliver) `inventory.md`, `address-map.md`, `functions.csv`, `offset-ledger.csv`, `symbols.csv`, `overlays.md`, `replay-coverage.csv`, `open-questions.md`, per-function artifact directories, and reproducible commands/scripts. Make each conclusion reproducible from hashes, commands and evidence alone.
