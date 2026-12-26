"""MIPS32 little-endian byte-level facts for executable payloads.

The domain owns raw executable-byte parsing: instruction field extraction,
lui/%lo data-reference decoding, static JAL decoding, and the trivial
return-void classifier. Analysis and command layers consume these typed
facts; they never re-parse instruction bytes or word layout.
"""

from __future__ import annotations

import struct
from harness.common.models import HarnessRecord, dataclass
from harness.repository.memory import InMemoryCache


def pointer_load(words, register, *, scratch=True):
    """Decode LUI and LW using the same register and a signed displacement."""
    from harness.domain.psx import scratchpad_word, CACHED_SEGMENT, RAM_END

    if (
        len(words) < 2
        or words[0] >> 16 != 0x3C00 | register
        or words[1] >> 16 != 0x8C00 | register << 5 | register
    ):
        return None
    address = ((words[0] & 0xFFFF) << 16) + word_fields(words[1]).signed_immediate
    if (
        scratchpad_word(address)
        if scratch
        else CACHED_SEGMENT <= address < RAM_END and address % 4 == 0
    ):
        return address
    return None


@dataclass(frozen=True)
class NormalizedInstructionStream(HarnessRecord):
    """Instruction shape plus the only fields erased from that shape."""

    words: tuple[int, ...]
    parameters: tuple[tuple[int, str, int], ...]


@dataclass(frozen=True)
class WordFields(HarnessRecord):
    """Raw MIPS-I fields of one 32-bit instruction word.

    ``immediate`` keeps the raw low 16 bits and ``target26`` the raw low 26 bits of a
    direct jump encoding. Sign extension and PC combination are address semantics and
    stay with the decoder that knows the instruction.
    """

    word: int
    opcode: int
    rs: int
    rt: int
    rd: int
    shift: int
    funct: int
    immediate: int
    target26: int

    @property
    def signed_immediate(self) -> int:
        """The immediate as a signed 16-bit offset."""

        return self.immediate - 0x10000 if self.immediate & 0x8000 else self.immediate


def word_fields(word: int) -> WordFields:
    """Extract the raw fields of one instruction word, or refuse a non-word value.

    A boolean, a non-integer, or a value outside the unsigned 32-bit domain is refused
    rather than masked into a plausible instruction.
    """

    if isinstance(word, bool) or not isinstance(word, int):
        raise ValueError(
            f"instruction word must be an integer, not {type(word).__name__}"
        )
    if not 0 <= word <= 0xFFFFFFFF:
        raise ValueError(f"instruction word is outside the 32-bit domain: {word!r}")
    return WordFields(
        word=word,
        opcode=word >> 26,
        rs=(word >> 21) & 0x1F,
        rt=(word >> 16) & 0x1F,
        rd=(word >> 11) & 0x1F,
        shift=(word >> 6) & 0x1F,
        funct=word & 0x3F,
        immediate=word & 0xFFFF,
        target26=word & 0x03FFFFFF,
    )


# Only operand-immediate fields are erased. Branch displacements remain part of
# control-flow shape; register/opcode/funct fields always remain exact.
_IMMEDIATE_OPS = frozenset(range(0x08, 0x10)) | frozenset(range(0x20, 0x40))
_ADDRESS_OPS = frozenset({0x02, 0x03})


_STREAMS = InMemoryCache[bytes, NormalizedInstructionStream](
    "harness.macros.streams", maxsize=16384
)


def normalized_instruction_stream(data: bytes) -> NormalizedInstructionStream:
    """Normalize immediate/address operands without erasing instruction shape."""
    if len(data) > 4096 or not isinstance(data, bytes):
        return _normalize(data)
    return _STREAMS.get_or_load(data, lambda: _normalize(data))


def _normalize(data: bytes) -> NormalizedInstructionStream:
    if len(data) % 4:
        raise ValueError("MIPS instruction stream size must be a multiple of four")
    words: list[int] = []
    parameters: list[tuple[int, str, int]] = []
    for index, (word,) in enumerate(struct.iter_unpack("<I", data)):
        opcode = word >> 26
        if opcode in _ADDRESS_OPS:
            parameters.append((index, "address26", word & 0x03FFFFFF))
            words.append(word & 0xFC000000)
        elif opcode in _IMMEDIATE_OPS:
            parameters.append((index, "immediate16", word & 0xFFFF))
            words.append(word & 0xFFFF0000)
        else:
            words.append(word)
    return NormalizedInstructionStream(tuple(words), tuple(parameters))


# Internal control-shape check for the easy-to-regress boundary: arithmetic
# immediates normalize, branch displacements do not.
assert normalized_instruction_stream(b"\x01\x00\x08\x25").words == (0x25080000,)
assert normalized_instruction_stream(b"\x01\x00\x00\x11").words == (0x11000001,)

_LUI = 0x0F
# opcode -> immediate signedness for %lo uses of a lui-materialized register
_LO_OPS = {
    0x09: "s",  # addiu
    0x0D: "z",  # ori
    0x20: "s",
    0x21: "s",
    0x23: "s",
    0x24: "s",
    0x25: "s",  # lb/lh/lw/lbu/lhu
    0x28: "s",
    0x29: "s",
    0x2B: "s",  # sb/sh/sw
}
# SPECIAL functs that write rd
_SPECIAL_WRITES_RD = {
    0x00,
    0x02,
    0x03,
    0x04,
    0x08,
    0x09,
    0x0F,
    0x10,
    0x11,
    0x12,
    0x13,
    0x18,
    0x19,
    0x1A,
    0x1B,
    0x20,
    0x21,
    0x23,
    0x24,
    0x25,
    0x26,
    0x27,
    0x2A,
    0x2B,
}
_LUI_WINDOW = 12
_RETURN_VOID_BYTES = b"\x08\x00\xe0\x03\x00\x00\x00\x00"
_OPCODE_NAMES = {
    0x09: "addiu",
    0x0D: "ori",
    0x20: "lb",
    0x21: "lh",
    0x23: "lw",
    0x24: "lbu",
    0x25: "lhu",
    0x28: "sb",
    0x29: "sh",
    0x2B: "sw",
}


def trivial_kind(data: bytes) -> str | None:
    """Classify canonical return-void bodies; None for any other byte set."""

    if data == _RETURN_VOID_BYTES:
        return "return_void"
    if (
        len(data) == 8
        and data[:4] == b"\x08\x00\xe0\x03"
        and data[4:8] in {b"\x21\x10\x00\x00", b"\x25\x10\x00\x00"}
    ):
        return "constant_return"
    return None


def doubled_index_loads(data: bytes, *, width: int) -> dict[int, list[int]]:
    """Find doubled-index LBU or LHU bases in the straight-line entry block."""
    load = {1: 0x24, 2: 0x25}[width]
    offsets: dict[int, list[int]] = {}
    doubled = set()
    previous = high = None
    for offset in range(0, len(data) - 3, 4):
        op = word_fields(struct.unpack_from("<I", data, offset)[0])
        if op.opcode == 0:
            if op.funct not in {0, 0x21}:
                break
            doubled.discard(op.rd)
            if op.funct == 0 and not op.rs and op.shift == 1 and op.rt and op.rd:
                doubled.add(op.rd)
        elif op.opcode in {_LUI, 9, 11, 13, 0x20, 0x21, 0x23, 0x24, 0x25}:
            if (
                op.opcode == load
                and op.rt
                and high
                and high.opcode == _LUI
                and not high.rs
                and previous.opcode == 0
                and previous.funct == 0x21
                and not previous.shift
                and op.rs == previous.rd == previous.rs == high.rt != 0
                and previous.rt in doubled
            ):
                base = ((high.immediate << 16) + op.signed_immediate) & 0xFFFFFFFF
                offsets.setdefault(base, []).append(offset)
            doubled.discard(op.rt)
        elif op.opcode not in {0x28, 0x29, 0x2B}:
            break
        high, previous = previous, op
    return offsets


def data_references(data: bytes) -> list[tuple[int, int, str, str]]:
    """Return source offsets, addresses, access kinds, and opcodes for lui/%lo pairs.

    Only direct uses within 12 instructions are recognized; materialized-pointer
    chaining and dynamic indexed bases are not resolved. Absence is not negative
    coverage, and an address-materialization row is not a memory-access row.
    """

    references: set[tuple[int, int, str, str]] = set()
    lui: dict[int, tuple[int, int]] = {}
    for index in range(len(data) // 4):
        (word,) = struct.unpack_from("<I", data, index * 4)
        op = word >> 26
        rs = (word >> 21) & 31
        rt = (word >> 16) & 31
        rd = (word >> 11) & 31
        imm = word & 0xFFFF
        if op == _LUI:
            lui[rt] = (imm << 16, index)
            continue
        if op in _LO_OPS and rs in lui and index - lui[rs][1] <= _LUI_WINDOW:
            hi, _ = lui[rs]
            simm = (
                imm if _LO_OPS[op] == "z" else (imm - 0x10000 if imm & 0x8000 else imm)
            )
            access_kind = (
                "load"
                if 0x20 <= op <= 0x25
                else "store"
                if 0x28 <= op <= 0x2B
                else "address"
            )
            references.add(
                (index * 4, (hi + simm) & 0xFFFFFFFF, access_kind, _OPCODE_NAMES[op])
            )
        if op == 0 and (word & 0x3F) in _SPECIAL_WRITES_RD and rd in lui:
            del lui[rd]
        if op in _LO_OPS and rt in lui and op not in (0x28, 0x29, 0x2B):
            del lui[rt]
    return sorted(references)


def static_jals(data: bytes, base_address: int) -> list[tuple[int, int]]:
    """Decode static (direct) JALs: ``(absolute callsite, absolute target)`` pairs.

    Non-JAL words are skipped; a JAL target is PC-relative with the
    link-increment applied, so ``target = pc + 4 + ((imm & 0x03FFFFFF) << 2)``
    with the PC upper nibble preserved.
    """

    return [
        (site, target)
        for site, target, kind in static_direct_transfers(data, base_address)
        if kind == "jal"
    ]


def static_direct_transfers(
    data: bytes, base_address: int
) -> list[tuple[int, int, str]]:
    """Decode direct `j` and `jal`; classify tail jumps separately from calls."""
    targets = []
    for index in range(len(data) // 4):
        (word,) = struct.unpack_from("<I", data, index * 4)
        opcode = word >> 26
        if opcode not in (2, 3):
            continue
        site = base_address + index * 4
        target = ((site + 4) & 0xF0000000) | ((word & 0x03FFFFFF) << 2)
        targets.append((site, target, "jal" if opcode == 3 else "j"))
    return targets


def indirect_call_sites(data: bytes, base_address: int) -> list[int]:
    """Return JALR sites with a link destination, not computed tail jumps."""
    return [
        base_address + offset * 4
        for offset, (word,) in enumerate(struct.iter_unpack("<I", data))
        if word >> 26 == 0 and word & 0x3F == 9 and (word >> 11) & 0x1F
    ]


__all__ = [
    "NormalizedInstructionStream",
    "WordFields",
    "data_references",
    "normalized_instruction_stream",
    "static_jals",
    "trivial_kind",
    "word_fields",
]


def switch_return_jumps(data: bytes, base: int, target: int) -> dict[int, dict]:
    """Recognize case exits to a shared stack return in an intact MIPS-I image."""
    if (len(data) | base | target) & 3 or not base < target <= base + len(data) - 16:
        return {}
    words = struct.unpack(f"<{len(data) // 4}I", data)
    end = (target - base) // 4
    # lw ra,16(sp) / addiu sp,sp,24 / jr ra / nop
    if words[end : end + 4] != (0x8FBF0010, 0x27BD0018, 0x03E00008, 0):
        return {}
    branches = [
        i
        for i, w in enumerate(words)
        if w >> 26 in (1, 4, 5, 6, 7) and i + 1 + word_fields(w).signed_immediate == end
    ]
    if not branches or branches[-1] >= end:
        return {}
    guard = branches[0]
    # Prior return, byte selector in v1, matching frame and bounds check.
    # The guard saves ra in the delay slot on both paths.
    if not 6 <= guard < end - 9 or (
        words[guard - 6 : guard - 4] != (0x03E00008, 0)
        or words[guard - 4] >> 16 != 0x3C03
        or words[guard - 3] >> 16 != 0x9063
        or words[guard - 2] != 0x27BDFFE8
        or words[guard - 1] >> 16 != 0x2C62
        or words[guard] >> 16 != 0x1040
        or words[guard + 1 : guard + 3] != (0xAFBF0010, 0x00031080)
    ):
        return {}
    # sll v0,v1,2 / lui at,hi / addu at,at,v0 / lw v0,lo(at) / nop / jr v0 / nop
    high, add, load = words[guard + 3 : guard + 6]
    if (
        high >> 16 != 0x3C01
        or add != 0x00220821
        or load >> 16 != 0x8C22
        or words[guard + 6 : guard + 9] != (0, 0x00400008, 0)
    ):
        return {}
    count = word_fields(words[guard - 1]).signed_immediate
    table = ((high & 0xFFFF) << 16) + word_fields(load).signed_immediate
    if (
        count < 2
        or table & 3
        or not base <= table < table + count * 4 <= base + (guard - 6) * 4
    ):
        return {}
    entries = struct.unpack_from(f"<{count}I", data, table - base)
    first = base + (guard + 9) * 4
    if (
        min(entries) != first
        or max(entries) != target
        or any(x & 3 for x in entries)
        or words.count(target) != entries.count(target)
        or any(addr == target for _, addr, _, _ in data_references(data))
    ):
        return {}
    # Only accept direct exits immediately before another dispatch arm.
    # Reject other entries into the return, nested frames and indirect exits.
    sites = {}
    for pc, dest, kind in static_direct_transfers(data, base):
        if first <= pc < target and kind == "j" and not first <= dest <= target:
            return {}
        if dest != target:
            continue
        if kind != "j" or not first <= pc < target - 8 or pc + 8 not in entries:
            return {}
        delay = words[(pc - base) // 4 + 1]
        if delay and delay >> 26 != 0x28:  # nop or sb
            return {}
        sites[pc] = {
            "site": pc,
            "kind": kind,
            "delay_slot": delay,
            "guard": base + guard * 4,
            "table": table,
            "entries": count,
            "return": target,
            "branches": [base + i * 4 for i in branches],
        }
    for i in range(guard + 9, end):
        fields = word_fields(words[i])
        if (
            fields.opcode in (4, 5)
            and not guard + 9 <= i + 1 + fields.signed_immediate <= end
        ):
            return {}
        if fields.opcode in (2, 3):
            continue
        if (
            fields.opcode == 0
            and fields.funct not in (0, 33, 35)
            or fields.opcode not in (0, 4, 5, 9, 12, 13, 15, 35, 36, 37, 40, 41)
            or 29 in (fields.rs, fields.rt, fields.rd if not fields.opcode else None)
        ):
            return {}
    return sites


def _return_span(
    data, base, site, target, restore, *, after_header=False, load_delay=False
):
    """Bound a forward jump from a reviewed entry or preceding return to an exact epilogue."""
    stop = target + 4 * len(restore)
    if (
        (len(data) | base | site | target) & 3
        or not base < site < target - 8
        or stop > base + len(data)
    ):
        return None
    jump, end = (site - base) // 4, (target - base) // 4
    if struct.unpack_from(f"<{len(restore)}I", data, target - base) != restore:
        return None
    words = struct.unpack(f"<{len(data) // 4}I", data)
    prev = next((i for i in range(jump - 1, -1, -1) if words[i] == 0x03E00008), None)
    if words[jump + 1] and not (load_delay and words[jump + 1] >> 16 == 0x2402):
        return None
    if prev is None and after_header:
        return words, 1, jump, end, stop
    if prev is None or words[prev + 1]:
        return None
    return words, prev + 2, jump, end, stop


def gated_store_return(
    data: bytes, base: int, site: int, target: int, region_start: int, region_end: int
) -> dict | None:
    """Identify the shared return of a table-indexed store sequence."""
    # Two arms may also set v0 and converge on a final byte store.
    restore = (0x03E00008, 0)
    shared_store = False
    if base <= target <= base + len(data) - 16:
        upper, store = struct.unpack_from("<II", data, target - base)
        shared_store = upper >> 16 == 0x3C01 and store >> 16 == 0xA022
        if shared_store:
            restore = (upper, store, *restore)
            if target + 24 <= region_end:
                high, clear = struct.unpack_from("<II", data, target - base + 8)
                if (
                    high == upper
                    and clear >> 16 == 0xA020
                    and (clear & 0xFFFF) == (store & 0xFFFF) + 1
                ):
                    restore = (upper, store, high, clear, 0x03E00008, 0)
    span = _return_span(
        data,
        base,
        site,
        target,
        restore,
        after_header=region_start == base + 4,
        load_delay=shared_store,
    )
    if span is None:
        return None
    words, first, jump, end, stop = span
    # A leading table can precede the first leaf. Only skip aligned pointers
    # beyond this return. The separate entry table must still bracket the leaf.
    if first == 1 and region_start == base + 4:
        while (
            first < jump
            and stop <= words[first] < base + len(data)
            and not words[first] & 3
        ):
            first += 1
    start = base + first * 4
    if start < region_start + 8 and not start == region_start == base + 4:
        return None
    # The next table entry or the end of the retained region bounds the leaf.
    # No pointer can enter the interior, return or delay slots.
    pointers = [i for i, word in enumerate(words) if start <= word < stop]
    if len(pointers) != 1 or words[pointers[0]] != start or stop > region_end:
        return None
    if stop != region_end and words[pointers[0] : pointers[0] + 2] != (start, stop):
        return None
    # A signed byte in v0 or v1 gates two arms. All paths must
    # reach the same return without a call or another indirect exit.
    if first + 3 >= jump:
        return None
    prefix = words[first] >> 16, words[first + 1] >> 16
    allowed = {0x2402, 0x3402, 0x3C01, 0xA422, 0xA022}
    if prefix == (0x3C03, 0x8063):
        branches = {0x1060, 0x1062, 0x1462, 0x1460}
        begin = first + 2
    elif prefix == (0x3C02, 0x8042) and not words[first + 2]:
        branches = {0x1040, 0x1440}
        allowed.update((0x2403, 0xA020, 0x3C02, 0x9042, 0xA423, 0x2442))
        begin = first + 3
    else:
        return None
    guards = {}
    for i in range(begin, end):
        if i in (jump, jump + 1):
            continue
        op = words[i] >> 16
        if op in branches:
            dest = i + 1 + word_fields(words[i]).signed_immediate
            if i + 1 >= jump or i - 1 in guards or not jump + 2 <= dest < end:
                return None
            guards[i] = dest
        elif op not in allowed:
            return None
    if jump + 2 not in guards.values():
        return None
    if shared_store:
        if words[jump + 1] >> 16 != 0x2402 or words[end - 1] >> 16 != 0x2402:
            return None
    elif words[end - 1] >> 16 not in (0xA422, 0xA022):
        return None
    if not _isolated_exit(data, words, base, start, stop, guards, site, target):
        return None
    return {
        "site": site,
        "kind": "j",
        "delay_slot": words[jump + 1],
        "branches": [base + i * 4 for i in guards],
        "table_slot": base + 4 * pointers[0],
        "entry": start,
        "return": target,
    }


def _isolated_exit(data, words, base, start, stop, guards, site, target):
    """Reject other direct entries or materialized addresses in either arm."""
    if any(start <= addr < stop for _, addr, _, _ in data_references(data)):
        return False
    if [
        jump for jump in static_direct_transfers(data, base) if start <= jump[1] < stop
    ] != [(site, target, "j")]:
        return False
    for i, word in enumerate(words):
        opcode = word >> 26
        cop_branch = 16 <= opcode <= 19 and (word >> 21) & 31 == 8
        if (opcode in (1, 4, 5, 6, 7) or cop_branch) and i not in guards:
            dest = base + 4 * (i + 1 + word_fields(word).signed_immediate)
            if start <= dest < stop:
                return False
    return True


def balanced_frame_return(data: bytes) -> bool:
    """Recognize an entry stack allocation undone just before jr ra and nop."""
    if len(data) < 16 or len(data) % 4:
        return False
    entry = struct.unpack_from("<I", data)[0]
    frame = (-entry) & 0xFFFF
    return (
        entry >> 16 == 0x27BD
        and 0 < frame < 0x8000
        and frame % 8 == 0
        and struct.unpack_from("<III", data, len(data) - 12)
        == (0x27BD0000 | frame, 0x03E00008, 0)
    )


def loop_leaf_return(data: bytes, base: int, site: int, target: int) -> dict | None:
    """Recognize a guarded result load that skips loop updates to a common return."""
    span = _return_span(data, base, site, target, (0x03E00008, 0))
    if span is None:
        return None
    words, first, jump, end, stop = span
    start = base + first * 4
    if (
        jump < first + 3
        or words[jump - 1] >> 16 != 0x9502
        or words[jump - 2]
        or words[jump - 3] >> 16 != 0x1447
        or words[end - 1] != 0x3402FFFF
        or any(start <= word < stop for word in words)
    ):
        return None
    # Require a local caller at entry. Only the interior must be isolated.
    if not any(
        dest == start and kind == "jal"
        for _, dest, kind in static_direct_transfers(data, base)
    ):
        return None
    guards = {}
    for i in range(first, end):
        if i == jump:
            continue
        fields = word_fields(words[i])
        if fields.opcode in (4, 5):
            dest = i + 1 + fields.signed_immediate
            if (
                not first <= dest < end
                or dest == jump + 1
                or i == end - 1
                or i - 1 in guards
            ):
                return None
            guards[i] = dest
        elif (
            fields.opcode not in (0, 9, 11, 12, 13, 15, 36, 37)
            or fields.opcode == 0
            and fields.funct not in (0, 33, 43)
            or (fields.rd if fields.opcode == 0 else fields.rt) in (29, 31)
        ):
            return None
    if (
        guards.get(jump - 3) != jump + 2
        or not any(i > jump and dest < jump for i, dest in guards.items())
        or not _isolated_exit(data, words, base, start + 4, stop, guards, site, target)
    ):
        return None
    return {
        "site": site,
        "kind": "j",
        "entry": start,
        "branches": [base + i * 4 for i in guards],
        "delay_slot": words[jump + 1],
        "return": target,
    }


def shared_call_return(data, base, site, target, region):
    """Recognize a local jump to the final call before a shared frame restore."""
    stop = region.virtual_end
    if (
        region.virtual_start != base
        or stop != target + 28
        or stop > base + len(data)
        or (len(data) | base | site | target) & 3
        or not base < site < target - 8
    ):
        return None
    words = struct.unpack(f"<{len(data) // 4}I", data)
    jump, tail = (site - base) // 4, (target - base) // 4
    if (
        words[jump + 1]
        or words[tail] >> 26 != 3
        or words[tail + 1 : tail + 7]
        != (0, 0x8FBF0014, 0x8FB00010, 0x27BD0018, 0x03E00008, 0)
    ):
        return None
    first = next((i for i in range(jump - 4, -1, -1) if words[i] == 0x27BDFFE8), None)
    if (
        first is None
        or words[first + 1] != 0xAFBF0014
        or words[first + 3] != 0xAFB00010
    ):
        return None
    guards = {}
    for i in range(first + 2, tail + 1):
        if i in (first + 3, jump):
            continue
        w = word_fields(words[i])
        if w.opcode == 3:
            if (
                not stop
                <= ((words[i] & 0x3FFFFFF) << 2 | base & 0xF0000000)
                < base + len(data)
            ):
                return None
        elif w.opcode in (4, 5):
            guards[i] = i + 1 + w.signed_immediate
        elif (
            w.opcode not in (0, 9, 10, 12, 15, 35, 37, 40, 41, 43)
            or w.opcode == 0
            and w.funct not in (0, 33)
            or (w.rt if w.opcode else w.rd) in (29, 31)
            or w.rs == 29
        ):
            return None
    start = base + 4 * first
    if (
        guards.get(first + 2) != tail
        or jump + 2 not in guards.values()
        or any(
            not first + 4 <= dest <= jump + 2
            for i, dest in guards.items()
            if i != first + 2
        )
        or any(start <= w < stop for w in words)
        or not _isolated_exit(data, words, base, start, stop, guards, site, target)
    ):
        return None
    return {
        "site": site,
        "kind": "j",
        "frame_start": start,
        "return": target + 8,
        "branches": [base + i * 4 for i in guards],
        "shared_call": target,
    }


def framed_branch_return(data: bytes, base: int, site: int, target: int) -> dict | None:
    """Check both paths from a byte comparison to one matching ra/s0 restore."""
    span = _return_span(
        data, base, site, target, (0x8FBF0014, 0x8FB00010, 0x27BD0018, 0x03E00008, 0)
    )
    if span is None:
        return None
    words, first, jump, end, stop = span
    start = base + first * 4
    # Match the scratchpad load, frame and saves before the call,
    # then the reload and comparison with 0xff.
    guard = first + 17
    if guard + 2 >= jump:
        return None
    prefix = words[first:guard]
    if (
        (root := pointer_load(prefix, 2)) is None
        or pointer_load(prefix[8:], 3) != root
        or pointer_load(prefix[12:], 4) != root
        or prefix[2:6] != (0x27BDFFE8, 0xAFBF0014, 0xAFB00010, 0x9050000B)
        or prefix[6] >> 26 != 3
        or prefix[7:]
        != (
            0,
            *prefix[8:10],
            0,
            0xA062000B,
            *prefix[12:14],
            0,
            0x9083000B,
            0x240200FF,
        )
        or words[guard] >> 16 != 0x1062
        or guard + 1 + word_fields(words[guard]).signed_immediate != jump + 2
    ):
        return None
    for i in range(guard + 1, end):
        if i == jump:
            continue
        fields = word_fields(words[i])
        if (
            fields.opcode not in (0, 9, 15, 35, 36, 37, 40, 41)
            or fields.opcode == 0
            and fields.funct not in (0, 33, 35)
            or 29 in (fields.rs, fields.rt)
            or (fields.rd if not fields.opcode else fields.rt) in (29, 31)
        ):
            return None
    if any(start <= w < stop for w in words) or not _isolated_exit(
        data, words, base, start, stop, (guard,), site, target
    ):
        return None
    return {
        "site": site,
        "kind": "j",
        "entry": start,
        "guard": base + guard * 4,
        "delay_slot": words[jump + 1],
        "return": target,
    }
