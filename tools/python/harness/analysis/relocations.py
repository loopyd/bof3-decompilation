"""Index reviewed MIPS spans without treating external targets as relocatable."""

from __future__ import annotations

import hashlib
from struct import iter_unpack


def fingerprint(data: bytes, address: int) -> tuple[str, str]:
    if not data or len(data) % 4 or address % 4:
        raise ValueError("expected aligned instructions")
    exact = hashlib.sha256()
    shape = hashlib.sha256()
    for i, (word,) in enumerate(iter_unpack("<I", data)):
        op = word >> 26
        dest = ((address + 4 * i + 4) & 0xF0000000) | ((word & 0x3FFFFFF) << 2)
        if op == 2 and address <= dest < address + len(data):
            exact.update(b"J" + (dest - address).to_bytes(4, "little"))
        else:
            exact.update(b"W" + word.to_bytes(4, "little"))
        shape.update(bytes([op, word & 63 if op == 0 else 0]))
    return exact.hexdigest(), shape.hexdigest()
