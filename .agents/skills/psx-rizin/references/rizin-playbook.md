# Rizin playbook for PS1 binaries

`bof3_harness({"action":"analysis rz-project"})` writes and checks
`out/reverse/snapshots/<encoded-target>.json` and loads the reviewed replay.
Outside this workspace, use raw mapping below. See [command-reference.md](command-reference.md).

## Canonical raw mapping

Extract a PS-X EXE payload or prove a raw overlay base, then:

```bash
rizin -N -n -a mips -b 32 -E little \
  -m 0x80010000 \
  payload.bin
```

`-m` maps raw data at the proven runtime address. Check installed options with `rizin -h`.

Build sibling `rz-psxdec` and `retdec-psx` forks with `bof3_harness({"action":"setup"})`.
Load the printed `rz-psxdec.so` explicitly with `RZ_NOPLUGINS=1` and `-l`;
see the [workspace guide](../../../../tools/retdec-psx/README.md).
`pdz` uses Rizin context. `pdzar /absolute/workspace` requires validated fixed
original-only inputs and does not prove semantics.

## Staged analysis

`aa` (roots) → `aar` (data refs) → `aaf` (call targets) → `aac` (calls from focus) → `aad` (ptr-to-ptr). Check ranges and boundaries before `aaa`; broad analysis can misclassify data.

```text
e analysis.hasnext=false
e analysis.jmp.indir=true
e analysis.jmp.tbl=true
e analysis.datarefs=true
e analysis.refstr=true
e analysis.strings=true
```

For mixed raw files, set analysis ranges where possible; inspect `e analysis.in=??`.

## Review gates

| Area | Gate |
|---|---|
| Functions | Prefer direct/runtime edges. Prologue alone proves nothing. |
| Calls/xrefs | Record target derivation before adding manual xrefs. |
| Variables/arguments | Check `afv?`, `afc?`, `afs?` before scripted edits. Verify arguments against callers, callees and runtime. |
| Hints | Correct isolated instruction/table errors locally. |
| GP/jump tables | `analysis.gp`/`analysis.gpfixed` are experimental; GP may vary by function. Manually reconstruct overlay-relative, relocated, compressed or script dispatch tables. |
| Flags/namespaces | Keep original spelling and add normalized aliases. Use `main.*`, `ovl.<id>.*`, `psyq.*`, `bios.*`, `data.*`, `trace.*`. |
| Types | Require a coherent offset ledger. Reject propagation that hides machine-code contradictions. |
| Interpretation | Check proposed C against disassembly, callers, xrefs and runtime. |
| Signatures | Create patterns from symbolized libraries → load → apply. Record false positives and functions too short to identify safely. |
| Automation | Save JSON from independent invocations to isolate state. At scale, use `rzpipe`, command logs and raw JSON. |

## Function artifact minimum

```text
metadata.json
disassembly.txt
xrefs-to.json
xrefs-from.json
variables.txt
notes.md
```

Regenerate and diff the directory after boundary, symbol, type, or xref changes.
