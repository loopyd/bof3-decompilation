# Runtime analysis and replay coverage

## Tool roles

Use Rizin for the static database and `$psx-emulator` for PCSX-Redux Agentic
inspection and capture: execution/memory breakpoints, native CPU/device queries,
bounded traces and embedded Lua missions. Maintained runs use interpreter/debugger
with GDB disabled. Manual GDB requires separate authorization, explicit server
settings and a recorded port (examples: 3333).

Record core, firmware/BIOS, sync settings, disc hash, region and movie format/version.
External movies are research inputs, not interchangeable replays. Passed receipts
prove captured inputs and behavior, not deterministic replay or hardware fidelity.

## Replay corpus definition

Include built-in attract-mode demos, native replay/ghost files, memory-card saves,
scripted cutscenes/tutorials, debug menu/level-select paths, external TAS/input
movies and newly recorded minimal reproductions.

Search executables/assets for "demo", "replay", "ghost", "record", controller buffers, frame counters, save identifiers; validate discoveries dynamically.

## Replay matrix

Use `templates/replay-matrix.csv`. Dimensions: stable ID · source + hashes · emulator/core/version · BIOS hash + region · initial save/state · controller ports/devices · sync/determinism settings · frame start/end · expected event · overlays loaded · functions expected/hit · watched ranges · trace files · outcome + blockers.

## Function-entry capture

```text
frame/cycle
effective PC + overlay identity
RA + caller call-site
GP, SP, FP
a0-a3
stack words (argument area + selected locals)
relevant object/global snapshots
```

At return capture `v0`, `v1`, mutated memory, return path. Nested/recursive calls: maintain a call-depth or invocation ID.

## PCSX-Redux agentic breakpoint pattern

Exec breakpoints for entry/return; read/write watchpoints for fields or overlay load destinations. Lua callbacks → structured JSONL/CSV with frame + address context. No unbounded logging; filter by frame range, caller/RA, argument value, overlay ID, object pointer range, invocation count.

## Narrowing an unknown behavior

1. Record a movie reaching the event and save a nearby checkpoint/savestate.
2. Compare memory before/after. Find writes to changed fields.
3. Break on the writer, inspect the call chain and set exec breakpoints on candidates.
4. Replay identical input. Merge confirmed addresses/arguments into Rizin.
5. Run a negative control without the event.

## Overlay tracing

Write watchpoints on candidate destination pages/ranges. Log: first/last write · source loader/caller · bytes/count · decompression state · cache maintenance calls · first execution · callbacks registered from the range. Dump bytes after loading and before replacement.

## Coverage model

Track at least: function hit coverage · overlay load/entry coverage · branch/state coverage for the target subsystem · replay/scenario status · argument value diversity · field read/write coverage. Coverage is evidence-specific: never claim whole-program coverage from a function hit list.

## Determinism failures

Causes: BIOS/region · emulator/core version · dynarec/interpreter differences · CD timing · uninitialized memory · RTC/random seed · controller device/config · savestate incompatibility · frame pacing/input polling boundaries. On divergence: record the first divergent frame/state and preserve both runs. Never silently "fix" a movie and overwrite provenance.
