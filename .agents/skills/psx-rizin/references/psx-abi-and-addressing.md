# PS1 MIPS ABI and address handling

## CPU model / endianness

Retail PSX: little-endian MIPS R3000A-family, MIPS I conventions + GTE coprocessor environment. Rizin raw code: MIPS, 32-bit, little-endian.

## General-purpose register roles

| register | conventional role | RE notes |
|---|---|---|
| `zero` | constant zero | writes discarded |
| `at` | assembler temporary | macros may use it unexpectedly |
| `v0`, `v1` | return values | also temporary inside leaf functions |
| `a0` to `a3` | first four args | call delay slot may define one |
| `t0` to `t9` | caller-saved temporaries | not preserved across calls |
| `s0` to `s7` | callee-saved | often hold object/context pointers |
| `k0`, `k1` | kernel-reserved | BIOS/exception paths |
| `gp` | global/small-data pointer | may differ across modules/functions |
| `sp` | stack pointer | downward-growing stack |
| `fp`/`s8` | frame pointer or saved register | compiler-dependent |
| `ra` | return address | `jal` writes return PC; account for delay slot |

Extra args use the caller's stack argument area. Infer compiler/version/optimization-specific layout from pre-call stores and callee loads.

## Delay slots

**Branch**: include the next instruction in branch/jump/call semantics. It executes before control transfers, subject to architectural exceptions.

**Load**: the next instruction may read the old register value. Look for compiler scheduling: `nop` or independent instructions.

Call documentation minimum:

```text
four instructions before jal/jalr
jal/jalr
its delay-slot instruction
first instructions at target
```

## PS-X EXE header mapping

Conventional header is `0x800` bytes; little-endian fields:

| offset | field |
|---:|---|
| `0x10` | initial PC |
| `0x14` | initial GP |
| `0x18` | text load address |
| `0x1c` | text size |
| `0x20` | data load address |
| `0x24` | data size |
| `0x28` | BSS address |
| `0x2c` | BSS size |
| `0x30` | initial stack address/base |
| `0x34` | stack size/offset field |

Validate header sizes against file and startup code; games may repurpose fields.

Normal text payload:

```text
payload_offset = file_offset - 0x800
runtime        = text_address + payload_offset
file_offset    = 0x800 + (runtime - text_address)
```

## RAM aliases

```text
physical_candidate = virtual_address & 0x1fffffff
cached_alias        = physical_candidate | 0x80000000
uncached_alias      = physical_candidate | 0xa0000000
```

Don't normalize arbitrary MMIO/BIOS addresses without checking the memory map. Preserve original virtual addresses in traces: cache behavior matters.

## Jump / call encodings

`j`/`jal` encode a 26-bit target combined with high bits of `PC + 4`:

```text
target = ((PC + 4) & 0xf0000000) | (imm26 << 2)
```

Scan only for candidates in the caller-supplied runtime range. Encoding alone cannot prove code.

## GP-relative analysis

PsyQ/GCC code may access globals through `gp`. Determine GP from: PS-X EXE initial GP · startup/prologue init · module relocation/setup · runtime register captures · resolved-address consistency. Rizin `analysis.gp`/`analysis.gpfixed` are experimental per the handbook and GP may differ per function; prefer scoped/manual evidence over a forced global value.

## Signed offsets

MIPS load/store + `addiu` immediates are signed 16-bit. Record offsets in signed decimal and hex: `0xffe0` is `-32`, not a large positive offset.
