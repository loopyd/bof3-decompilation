# Symbols, signatures, and type recovery

## Source priority

1. Exact symbols from the analyzed build (`SYM`, `MAP`, ELF, CPE/debug data)
2. Exact symbolized object/library signature from the same SDK/compiler version
3. Exact byte or relocation-aware match in a sibling revision
4. Highly constrained structural match
5. Semantic inference from behavior

Every imported name: original spelling · normalized alias (if any) · source file/hash · source address space · match method · confidence · collision/ambiguity notes.

## PsyQ artifacts

Preserve `.SYM` (address/name, sometimes source/line), `.MAP` (linker map), `.CPE` (dev executable/debug format), `.OBJ`/`.LIB`, ELF/debug conversions and embedded release paths/assertions. Investigate `psx_mnd_sym` for MND/SYM. Don't assume native Rizin support; convert reviewed outputs to explicit flags/functions/types.

## Signature workflow

Per PsyQ release or third-party library:

1. Record archive hash/version. Enumerate members and preserve symbols/relocations.
2. Generate signatures from symbolized code. Test against known binaries.
3. Record false positives and functions too short for safe ID.

Use [Rizin commands](command-reference.md#gp-and-signatures) for FLIRT/`rz-sign`. External signature databases provide leads only. Favor long exact matches with distinctive constants. Require call context for tiny wrappers/thunks and structural evidence after link-time relaxation, assembler macros or compiler flag changes. Version-tag every cross-SDK candidate.

## Regional / revision matching

Normalize address-independent data before comparing builds: mask relocated absolutes · account for different link bases · compare control-flow graph + constants · call neighborhoods · strings/data references. A debug/demo-build symbol names a retail function only when correspondence is proven; record the source revision in the name ledger.

## Type recovery

**Functions**: infer prototype from: caller definitions of a0 to a3 · stack arguments · callee reads before overwrite · return-value consumers · signedness in comparisons/division/loads · pointer dereferences + field offsets · runtime values across scenarios · known library/API prototype. Represent uncertainty explicitly:

```text
int? func_80012340(Context *? a0, int32_t mode, void *buffer, uint32_t size, ...?)
```

Never force argument count from one caller.

**Structures**: start from an offset ledger; require repeated coherent accesses before defining a field. Separate: pointer field vs embedded object · scalar vs bitfield/flags · array base vs one field · signed vs unsigned narrow loads · volatile/MMIO vs normal memory · union/state-dependent interpretation.

**Enums/flags**: switch cases + bit tests are evidence for constrained values; name based on behavior only after replay scenarios exercise them.

## Reviewed replay types

In `reviewed.rz`, list canonical and dependency headers explicitly with root-relative
`#include "include/path.h"` lines. Select aliases with one `# rizin-types: Name OtherName` line.
Before replay the analysis owner imports the declaration closure, captures each
consumed header and fingerprints its full bytes. Lexical import supports ordinary
include guards, not C preprocessing. Missing, conflicting, macro-defined or
conditionally visible declarations cause refusal.

Use `f+` for aliases at existing flag addresses and `avga NAME TYPE @ ADDRESS`
for typed globals. Separate global names from whole-table flags so record size
cannot replace table extent. Inspect bindings/members with `avglj` and `tsj TYPE`.
Keep startup diagnostics: zero exit doesn't prove Rizin accepted every command.

## Rizin import format

CSV:

```text
name,address,kind,size,comment,source,confidence
```

or JSON objects with the same fields. Produces a `.rz` script with flags + optional function definitions/renames. Review the generated script before loading it.

Recommended `kind` values: `function,data,string,label,overlay_entry,callback,bios,psyq`.

Keep imported scripts in the case's `symbols/generated/`; never overwrite the source symbol file.
