"""Bounded typed reads from target-qualified original payloads."""

from __future__ import annotations

from dataclasses import asdict
from pathlib import Path

from harness.common.digests import json_sha256
from harness.domain.ids import parse_function_id
from harness.familiars.resolution import read_facts


def byte_windows(
    root: Path,
    selectors: list[str],
    *,
    width: int,
    signed: bool,
    byte_order: str,
    stride: int | None,
    count: int,
    limit: int,
    cursor: str | None,
) -> dict:
    if width not in (1, 2, 4) or byte_order not in ("little", "big"):
        raise ValueError("width must be 1, 2 or 4 bytes and byte order little or big")
    step = width if stride is None else stride
    if not width <= step <= 0xFFFFFFFF or not 1 <= count <= 0xFFFFFFFF:
        raise ValueError(
            "stride must cover a value; count and stride must be positive 32-bit values"
        )
    if not 1 <= len(selectors) <= 32 or not 1 <= limit <= 256:
        raise ValueError("require 1-32 selectors and a page limit of 1-256")
    ids = [parse_function_id(value) for value in selectors]
    start = 0
    if cursor is not None:
        token, _, index = cursor.partition(":")
        if not index.isascii() or not index.isdecimal() or not 0 < int(index) < count:
            raise ValueError("invalid byte window cursor")
        start = int(index)
    end = min(start + limit, count)
    options = {
        "width": width,
        "signed": signed,
        "byte_order": byte_order,
        "stride": step,
        "count": count,
    }
    windows = []
    with read_facts(root) as facts:
        for identity in ids:
            image = facts.image(identity.target.value)
            payload = image.payload
            address = identity.address
            stop = address + (count - 1) * step + width
            if (
                not payload.load_address
                <= address
                < stop
                <= min(1 << 32, payload.payload_end)
            ):
                raise ValueError(
                    f"byte window outside original payload: {identity.value}"
                )
            origin = payload.binary_offset + address - payload.load_address
            values = []
            for index in range(start, end):
                offset = origin + index * step
                data = image.binary[offset : offset + width]
                values.append(
                    {
                        "address": f"0x{address + index * step:08X}",
                        "file_offset": offset,
                        "bytes": data.hex(),
                        "value": int.from_bytes(data, byte_order, signed=signed),
                    }
                )
            windows.append(
                {
                    "selector": identity.value,
                    "evidence": [asdict(item) for item in image.evidence],
                    "values": values,
                }
            )
    generation = json_sha256(
        [options, [(window["selector"], window["evidence"]) for window in windows]]
    )
    if cursor is not None and token != generation:
        raise ValueError("stale byte window cursor")
    return {
        "schema": "harness.byte-windows/v1",
        **options,
        "windows": windows,
        "offset": start,
        "truncated": end < count,
        "next_cursor": f"{generation}:{end}" if end < count else None,
    }
