# Boundary conflicts blocking the index

`analysis index` error `conflicting function/global symbol: TARGET:NAME`:
reviewed Splat `asm` claims a function where a header declares a global.
Preserve the error. Never weaken validation, rename around it or edit generated output.

1. Run `bof3_harness({"action":"analysis boundary"})`. It reads manifests, headers, claims,
   Splat and original bytes without opening or repairing the index.
2. Decode and record the full original range: text, pointer/jump table, numeric
   table or code. Unlifted `.text` alone proves no dialogue. No frame allocation,
   inherited saved registers and another frame's restore indicate a switch arm.
   Find the `jr`-free head (prologue plus jump table) and segment boundary.
   Head in `bin` with tail in next segment requires parent-owned structural
   regroup, not lane edits or renaming.
3. For finite unclaimed `asm` data, compare isolated before/after Splat splits.
   Require identical extraction, offsets and linker script except selected object
   path. `supported` means candidate only. Never move to `rodata`: later symbols
   shift without a whole-image/runtime oracle.
4. Apply only justified target-local `asm` -> `textbin` under `$bof3-re` ownership
   gates. Regenerate Splat. Require `bof3_harness({"action":"analysis index"})` and `just index`
   success plus distinct review of classification, bytes and layout against originals.
5. Retain original range hashes, probe workspace and index rows. Delete only
   superseded generated files absent from the new linker script.
