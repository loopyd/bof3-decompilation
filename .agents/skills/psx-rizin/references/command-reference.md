# Rizin command reference

Verify commands with installed `rizin -h`/`<cmd>?`. Read the [PS1 playbook](rizin-playbook.md) for decisions/safety.

## Core

| Cmd | Meaning |
|---|---|
| `?` / `<cmd>?` | help |
| `s <addr>`; `s+<delta>` / `s-<delta>` | seek absolute/relative |
| `pd <instructions>` / `pD <bytes>` | disassemble by instruction/byte count; e.g. `pd 20 @ <addr>`, `pD 80 @ <addr>` |
| `pdf`; `pdf @ <func>` | current/selected function disassembly |
| `px <bytes>` | hex; e.g. `px 64 @ <addr>` |
| `iz` / `izz` / `izj` / `izzj` | strings; raw/all and JSON variants; use `izzj` for raw-image JSON |
| `ij` / `aflj` / `axlj` | core information/functions/xrefs JSON |

## Analysis

`aa` roots · `aab` basic blocks · `aar` refs · `aaf` calls · `aac` calls from focus · `aad` pointers · `aaa` broad auto-analysis.

## Xrefs

| Cmd | Meaning |
|---|---|
| `axt / axtj`; `axt / axtj @ <addr>` | xrefs to current/selected address |
| `axf / axfj`; `axf / axfj @ <addr>` | xrefs from current/selected address |
| `axg`; `axg @ <addr>` | paths reaching current/selected target |
| `axl / axlj` | all xrefs |
| `axC <target>`; `axC <target> @ <from>` | add call xref from current/selected address |
| `axc <target>`; `axc <target> @ <from>` | add code xref from current/selected address |
| `axd <target>`; `axd <target> @ <from>` | add data xref from current/selected address |
| `axs <target>`; `axs <target> @ <from>` | add string xref from current/selected address |

## Functions

`af @ <addr>` analyze · `afu <end> @ <start>` resize/reanalyze through end · `af+ <name> ...` handcraft · `afb @ <addr>` basic blocks · `afi / afij` info · `afn <name> @ <addr>` rename · `afs` signature (`afs?`).

## Variables / types

`afvl` list vars/args · `afva` analyze · `afv=` accesses · `td <declaration>` define type · `to <header>` load header · `ts` structs · `tp <type> @ <addr>` typed data. Help: `afv?`, `afc?`, `afs?`, `t?`.

## GP and signatures

`e analysis.gp=<value>` set GP · `e analysis.gpfixed=true|false` control fixed GP. FLIRT/`rz-sign`: create patterns from symbolized libraries → load → apply; use `F` + `rz-sign`; check `F?` and `rz-sign -h` as paths/subcommands evolve.

## Hints, flags, and comments

`ahc <target> @ <addr>` override call/jump target · `ahd <opcode> @ <addr>` override displayed opcode · `ahs <size> @ <addr>` override opcode size · `ahl` list · `f name @ <addr>` flag · `fr old new` rename · `fs <space>` flagspace · `fC name comment` comment.

## Headless shell pattern

`bof3_harness({"action":"analysis rizin"})`: one independent invocation per JSON command or `rzpipe`. Store stderr separately.

## PS1 decompiler plugin

Build/load `rz-psxdec.so` through the [workspace guide](../../../../tools/retdec-psx/README.md).
Inspect loaded `pdz?`/`pdza?`; use `Lcj` for plugin names/build versions.

| Command | Meaning |
| --- | --- |
| `pdz` | Decompile the current Rizin function |
| `pdzo` | Show code with offsets |
| `pdzj` | Print decompilation JSON |
| `pdz*` | Print commands that add decompilation comments |
| `pdza [start [end]]` / `pdzaa` | Analyze a range / all functions |
| `pdzar /absolute/workspace` | Generate from the validated fixed original-only inputs |
| `pdzaom /absolute/metadata.json image-id...` | Mount verified original images in order |
| `pdzaou image-id...` | Dismount images and reveal earlier static mappings |
| `pdzao` | Inspect the active native memory context |
| `pdze` | Show the output-directory environment setting (`DEC_SAVE_DIR`) |

Ordinary function commands use current Rizin analysis/supplied context. Exclude authored references from original-only inputs. Verify generated C against bytes, contracts, data and placement.

The [overlay command guide](../../../../third_party/rz-psxdec/README.md#overlay-state)
owns metadata, address evidence, mount ordering and context limits.

## Runtime starting commands

Run `bof3_harness({"action":"runtime"})` with `$psx-emulator` embedded missions/arguments,
licensed inputs and fresh output. The harness records settings/input identities
and validates captures. Keep GDB disabled for maintained missions.
Follow [runtime analysis](runtime-and-replays.md) for authorized manual sessions.
