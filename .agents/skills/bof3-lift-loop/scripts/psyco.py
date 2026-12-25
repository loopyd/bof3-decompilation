#!/usr/bin/env python3
"""PsyCO - fast, map-independent PsyQ symbol identification from stub fingerprints.

THE STUB FINGERPRINT
--------------------
PsyQ libc/SDK functions inside BOF3 binaries are compiled as small dispatch
stubs with a regular 4-instruction shape (MIPS, little-endian):

    li  t2, <trampoline>   # dispatch trampoline constant
    jr  t2
    li  t1, <funcnum>      # per-function index in that trampoline's table
    nop                    # delay-slot padding / stub boundary

The trampoline immediate selects the dispatch library (on slus_004_22:
160 = libc, 176 = events/PAD/file/CARD, 192 = kernel-interrupt), and the
funcnum indexes the function within that library's table. The PAIR
(trampoline, funcnum) is a unique PsyQ fingerprint - 55 stubs on slus_004_22
resolve to 55 distinct pairs with zero collisions.

IDENTIFICATION IS MAP-INDEPENDENT
---------------------------------
The bundled PSYCO_SEED table (derived from the slus_004_22 SDK map plus PsyQ
SDK knowledge) resolves (trampoline, funcnum) -> symbol WITHOUT reading
config/sdk/psyq.txt, because the dispatch tables are SDK-level facts that are
stable across targets. The map is used only as an optional cross-check
(map_confirmed / map_mismatch). Grow the seed by appending to
config/psyco-seed.json ({"<trampoline>": {"<funcnum>": "<symbol>"}}); it is
merged over the bundled table at load time as lanes resolve more stubs.

USAGE
-----
    psyco.py identify --binary P --load-addr 0x80096800 0x8017E3D4 [...]
    psyco.py scan     --binary P --load-addr 0x80096800 [--target T] \
                      [--start 0xE7B64] [--stop 0xE7BF4]

It is also importable: identify(), scan(), load_seed(), match_fingerprint().
"""

from __future__ import annotations

import argparse
import json
import struct
import sys
from pathlib import Path

# --- Bundled seed: {trampoline_imm: {funcnum: symbol}} -----------------------
# SDK-level dispatch-table facts. Stable across targets; no map required.
PSYCO_SEED: dict[int, dict[int, str]] = {
    160: {
        19: "setjmp", 21: "strcat", 23: "strcmp", 24: "strncmp", 25: "strcpy",
        26: "strncpy", 27: "strlen", 42: "memcpy", 46: "memchr", 47: "rand",
        57: "InitHeap", 63: "printf", 67: "Exec", 68: "FlushCache", 73: "GPU_cw",
        112: "_bu_init", 114: "_96_remove", 171: "_card_info", 172: "_card_load",
    },
    176: {
        7: "DeliverEvent", 8: "OpenEvent", 9: "CloseEvent", 10: "WaitEvent",
        11: "TestEvent", 12: "EnableEvent", 13: "DisableEvent", 14: "OpenTh",
        15: "CloseTh", 16: "ChangeTh", 18: "InitPAD2", 19: "StartPAD2",
        20: "StopPAD2", 21: "PAD_init2", 22: "PAD_dr", 23: "ReturnFromException",
        24: "ResetEntryInt", 25: "HookEntryInt", 50: "open", 51: "lseek",
        52: "read", 53: "write", 54: "close", 63: "puts", 65: "format",
        66: "firstfile2", 67: "nextfile", 74: "InitCARD2", 75: "StartCARD2",
        76: "StopCARD2", 78: "_card_write", 80: "_new_card", 91: "ChangeClearPAD",
    },
    192: {
        2: "SysEnqIntRP", 3: "SysDeqIntRP", 10: "ChangeClearRCnt",
    },
}

_EXTRA_SEED = Path("config") / "psyco-seed.json"

_REG = {
    0: "zero", 1: "at", 2: "v0", 3: "v1", 4: "a0", 5: "a1", 6: "a2", 7: "a3",
    8: "t0", 9: "t1", 10: "t2", 11: "t3", 12: "t4", 13: "t5", 14: "t6", 15: "t7",
    16: "s0", 17: "s1", 18: "s2", 19: "s3", 20: "s4", 21: "s5", 22: "s6", 23: "s7",
    24: "t8", 25: "t9", 26: "k0", 27: "k1", 28: "gp", 29: "sp", 30: "fp", 31: "ra",
}


def _reg(n: int) -> str:
    return _REG.get(n, f"r{n}")


def load_seed(extra: Path | None = None) -> dict[int, dict[int, str]]:
    """Bundled seed merged with the optional growth file (wins on conflict)."""
    seed = {k: dict(v) for k, v in PSYCO_SEED.items()}
    path = extra if extra is not None else _EXTRA_SEED
    if path.is_file():
        try:
            data = json.loads(path.read_text())
            for tramp, table in data.items():
                seed.setdefault(int(tramp), {}).update(
                    {int(k): v for k, v in table.items()}
                )
        except (ValueError, OSError):
            pass
    return seed


def read_words(binary: Path, payload_offset: int) -> list[int] | None:
    with binary.open("rb") as fh:
        fh.seek(payload_offset)
        chunk = fh.read(16)
    if len(chunk) < 16:
        return None
    return list(struct.unpack("<IIII", chunk))


def match_fingerprint(words: list[int]) -> tuple[int, int, int, int] | None:
    """Match the PsyQ stub shape.

    Returns (tramp_reg, tramp_imm, id_reg, funcnum) or None. The shape is
    ``li rt, imm ; jr rt ; li rt2, N ; ...`` - a register loaded with a
    dispatch constant, jumped to, with the function index loaded in the delay
    slot. The trailing nop is padding and is not required for a match.
    """
    w0, w1, w2 = words[0], words[1], words[2]
    op = (w0 >> 26) & 0x3F
    rs = (w0 >> 21) & 0x1F
    rt = (w0 >> 16) & 0x1F
    imm = w0 & 0xFFFF
    if imm >= 0x8000:
        imm -= 0x10000
    if op != 9 or rs != 0:                # li rt, imm  (addi rt, zero, imm)
        return None
    if w1 != ((rt << 21) | 8):            # jr rt  (opcode 0, rs=rt, funct 8)
        return None
    op2 = (w2 >> 26) & 0x3F
    rs2 = (w2 >> 21) & 0x1F
    rt2 = (w2 >> 16) & 0x1F
    funcnum = w2 & 0xFFFF
    if funcnum >= 0x8000:
        funcnum -= 0x10000
    if op2 != 9 or rs2 != 0 or rt2 == 0:  # li rt2, funcnum  (nonzero target)
        return None
    return (rt, imm, rt2, funcnum)


def load_map_addr2sym(map_path: Path, target: str) -> dict[int, str]:
    """Build {runtime_addr: symbol} for one target from the PsyQ SDK map.

    ``target`` is the selector target (e.g. "exe/slus_004_22") and is compared
    verbatim against each map entry's pre-@ target, so the cross-check keys off
    the same string the selector carries."""
    out: dict[int, str] = {}
    if not map_path.is_file():
        return out
    for line in map_path.read_text().splitlines():
        if "=" not in line:
            continue
        symbol, addrs = line.split("=", 1)
        for entry in addrs.split(","):
            entry = entry.strip()
            if "@" not in entry:
                continue
            map_target, map_addr = entry.rsplit("@", 1)
            if map_target.strip() == target:
                try:
                    out[int(map_addr.strip(), 16)] = symbol.strip()
                except ValueError:
                    pass
    return out


def identify(
    runtime_addr: int,
    binary: Path,
    load_address: int,
    seed: dict[int, dict[int, str]],
    map_addr2sym: dict[int, str] | None = None,
) -> dict:
    """Identify the stub at ``runtime_addr``. Map-independent; map is a check."""
    payload_offset = runtime_addr - load_address
    out: dict = {"addr": hex(runtime_addr), "payload_offset": hex(payload_offset)}
    words = read_words(binary, payload_offset)
    if words is None:
        out["error"] = "short read"
        return out
    out["words"] = [hex(w) for w in words]
    fp = match_fingerprint(words)
    if fp is None:
        out["psyq_stub"] = False
        return out
    tramp_reg, tramp_imm, id_reg, funcnum = fp
    out["psyq_stub"] = True
    out["trampoline"] = tramp_imm
    out["funcnum"] = funcnum
    out["evidence"] = (
        f"li {_reg(tramp_reg)},{tramp_imm}; jr {_reg(tramp_reg)}; "
        f"li {_reg(id_reg)},{funcnum}; nop"
    )
    symbol = seed.get(tramp_imm, {}).get(funcnum)
    if symbol:
        out["symbol"] = symbol
        out["sdk_external"] = True
        out["confidence"] = "high"
        out["source"] = "psyco-seed"
    else:
        out["confidence"] = "low"
        out["note"] = (
            f"stub shape matched but ({tramp_imm},{funcnum}) is not in the seed; "
            f"append it to config/psyco-seed.json once resolved"
        )
    if map_addr2sym is not None:
        mapped = map_addr2sym.get(runtime_addr)
        if mapped:
            out["map_symbol"] = mapped
            out["map_confirmed"] = mapped == symbol
    return out


def scan(
    binary: Path,
    load_address: int,
    seed: dict[int, dict[int, str]],
    start: int | None = None,
    stop: int | None = None,
) -> list[dict]:
    """Return every identified PsyQ stub in the payload range [start, stop)."""
    data = binary.read_bytes()
    n = len(data)
    lo = start if start is not None else 0
    hi = stop if stop is not None else n - 16
    results = []
    i = lo
    while i <= hi and i <= n - 16:
        words = list(struct.unpack("<IIII", data[i : i + 16]))
        fp = match_fingerprint(words)
        if fp is not None:
            tramp_reg, tramp_imm, id_reg, funcnum = fp
            symbol = seed.get(tramp_imm, {}).get(funcnum)
            results.append(
                {
                    "addr": hex(load_address + i),
                    "payload_offset": hex(i),
                    "trampoline": tramp_imm,
                    "funcnum": funcnum,
                    "symbol": symbol,
                    "evidence": (
                        f"li {_reg(tramp_reg)},{tramp_imm}; jr {_reg(tramp_reg)}; "
                        f"li {_reg(id_reg)},{funcnum}; nop"
                    ),
                }
            )
        i += 4
    return results


def _main(argv: list[str]) -> int:
    parser = argparse.ArgumentParser(description="PsyCO stub identification")
    sub = parser.add_subparsers(dest="cmd", required=True)
    for name in ("identify", "scan"):
        p = sub.add_parser(name)
        p.add_argument("--binary", required=True, type=Path)
        p.add_argument("--load-addr", required=True, type=lambda s: int(s, 0))
        p.add_argument("--map", type=Path, default=Path("config/sdk/psyq.txt"))
        p.add_argument("--target")
        if name == "scan":
            p.add_argument("--start", type=lambda s: int(s, 0))
            p.add_argument("--stop", type=lambda s: int(s, 0))
        else:
            p.add_argument("addrs", nargs="+", type=lambda s: int(s, 0))
    args = parser.parse_args(argv)
    seed = load_seed()
    map_addr2sym = (
        load_map_addr2sym(args.map, args.target)
        if args.target and args.map.is_file()
        else None
    )
    if args.cmd == "identify":
        result = [
            identify(a, args.binary, args.load_addr, seed, map_addr2sym)
            for a in args.addrs
        ]
        print(json.dumps(result[0] if len(result) == 1 else result, indent=1))
    else:
        print(json.dumps(scan(args.binary, args.load_addr, seed, args.start, args.stop), indent=1))
    return 0


if __name__ == "__main__":
    raise SystemExit(_main(sys.argv[1:]))