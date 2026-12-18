"""EMI catalog entry verification: companion calls and entry resolution."""

from __future__ import annotations

from harness.common.paths import OUT_ROOT

from collections.abc import Callable
import hashlib
import json
import re
import struct
from pathlib import Path
from typing import Any

from ..common.io import file_sha256
from ..domain.manifests import load_target_manifests
from ..domain.ids import normalize_target_id
from ..domain.psx import is_psx_exe, payload_for, validate_psx_header
from ..common.io import read_json


def verify_declared_companions(
    root: Path, caller_manifest: Any
) -> list[dict[str, Any]]:
    """Verify one caller's declared companion facts without a global EMI scan."""

    if caller_manifest.kind == "emi":
        caller = resolve_shipped_entry(root, caller_manifest.disc_id)
        if caller_manifest.load_address != int(caller["load_address"]):
            raise ValueError(
                f"caller catalog load address mismatch: {caller_manifest.id.value}"
            )
        caller_payload = Path(caller["payload_path"]).read_bytes()
    else:
        binary_path = root / caller_manifest.binary
        binary = binary_path.read_bytes()
        if is_psx_exe(binary):
            validate_psx_header(
                binary, caller_manifest.load_address, binary_name=str(binary_path)
            )
        payload = payload_for(
            binary, caller_manifest.load_address, binary_name=str(binary_path)
        )
        caller_payload = binary[payload.binary_offset :]
        caller = {
            "load_address": payload.load_address,
            "size": payload.payload_size,
        }
    relations: list[dict[str, Any]] = []
    for companion in caller_manifest.companions:
        target = resolve_shipped_entry(root, companion.disc_id)
        if (
            target["sha256"] != companion.payload_sha256
            or int(target["load_address"]) != companion.load_address
            or int(target["size"]) != companion.size
        ):
            raise ValueError(
                f"companion catalog identity mismatch: {caller_manifest.id.value} -> "
                f"{companion.target.value}"
            )
        if target["payload_kind"] != "ram":
            raise ValueError(
                f"companion is not a RAM payload: {companion.target.value}"
            )
        calls: list[dict[str, int]] = []
        for call in companion.static_calls:
            offset = call.caller_address - int(caller["load_address"])
            if offset < 0 or offset + 4 > int(caller["size"]):
                raise ValueError(
                    f"companion call outside caller payload: {caller_manifest.id.value}"
                )
            word = struct.unpack_from("<I", caller_payload, offset)[0]
            if _jal_target(word, call.caller_address) != call.target_address:
                raise ValueError(
                    f"companion call bytes differ: {caller_manifest.id.value} at "
                    f"0x{call.caller_address:08X}"
                )
            calls.append(
                {
                    "caller_address": call.caller_address,
                    "target_address": call.target_address,
                }
            )
        relations.append(
            {
                "caller": caller_manifest.id.value,
                "companion": companion.target.value,
                "disc_id": companion.disc_id,
                "payload_sha256": companion.payload_sha256,
                "load_address": companion.load_address,
                "size": companion.size,
                "static_calls": calls,
                "evidence": companion.evidence,
            }
        )
    return sorted(relations, key=lambda item: (item["caller"], item["companion"]))


def verify_companion_relations(
    root: Path, catalog: dict[str, Any]
) -> list[dict[str, Any]]:
    """Return declared companion calls whose immutable catalog evidence agrees.

    This deliberately verifies only a static call and payload identity. It does
    not establish ABI, load order, concurrent residency, or source ownership.
    """

    relations: list[dict[str, Any]] = []
    for manifest in load_target_manifests(root).values():
        for companion in manifest.companions:
            caller = resolve_entry(catalog, manifest.disc_id)
            target = resolve_entry(catalog, companion.disc_id)
            if (
                target["sha256"] != companion.payload_sha256
                or int(target["load_address"]) != companion.load_address
                or int(target["size"]) != companion.size
            ):
                raise ValueError(
                    f"companion catalog identity mismatch: {manifest.id.value} -> "
                    f"{companion.target.value}"
                )
            caller_start = int(caller["load_address"])
            caller_size = int(caller["size"])
            if manifest.load_address != caller_start:
                raise ValueError(
                    f"caller catalog load address mismatch: {manifest.id.value}"
                )
            if target["payload_kind"] != "ram":
                raise ValueError(
                    f"companion is not a RAM payload: {companion.target.value}"
                )
            payload = Path(caller["payload_path"]).read_bytes()
            calls: list[dict[str, int]] = []
            for call in companion.static_calls:
                offset = call.caller_address - caller_start
                if offset < 0 or offset + 4 > caller_size:
                    raise ValueError(
                        f"companion call outside caller payload: {manifest.id.value}"
                    )
                word = struct.unpack_from("<I", payload, offset)[0]
                if _jal_target(word, call.caller_address) != call.target_address:
                    raise ValueError(
                        f"companion call bytes differ: {manifest.id.value} at "
                        f"0x{call.caller_address:08X}"
                    )
                calls.append(
                    {
                        "caller_address": call.caller_address,
                        "target_address": call.target_address,
                    }
                )
            relations.append(
                {
                    "caller": manifest.id.value,
                    "companion": companion.target.value,
                    "disc_id": companion.disc_id,
                    "payload_sha256": companion.payload_sha256,
                    "load_address": companion.load_address,
                    "size": companion.size,
                    "static_calls": calls,
                    "evidence": companion.evidence,
                }
            )
    return sorted(relations, key=lambda item: (item["caller"], item["companion"]))


def _jal_target(word: int, caller_address: int) -> int | None:
    if word >> 26 != 3:
        return None
    return ((caller_address + 4) & 0xF0000000) | ((word & 0x03FFFFFF) << 2)


def resolve_shipped_entry(
    root: Path, identifier: str, *, read_input: Callable[[str], bytes] | None = None
) -> dict[str, Any]:
    """Read one declared extracted EMI entry without inventorying every archive."""

    match = TARGET_RE.fullmatch(identifier.replace("\\", "/"))
    if match is None:
        raise ValueError(f"invalid EMI entry id: {identifier}")
    archive_id = match.group("archive").removesuffix(".EMI")
    archive_id = archive_id[4:] if archive_id.upper().startswith("BIN/") else archive_id
    _archive_parts(archive_id)
    slot = int(match.group("slot"))
    if not 0 <= slot <= 255:
        raise ValueError(f"invalid EMI slot: {slot}")
    archive_dir = root / OUT_ROOT / "extracted" / "BIN" / archive_id
    manifest_path = archive_dir / "emi.json"
    if not manifest_path.is_file():
        raise FileNotFoundError(f"missing extracted EMI manifest: {manifest_path}")
    document = (
        read_json(manifest_path)
        if read_input is None
        else json.loads(read_input(manifest_path.relative_to(root).as_posix()))
    )
    entries = document.get("entries", []) if isinstance(document, dict) else None
    if not isinstance(entries, list):
        raise ValueError(f"invalid EMI manifest: {manifest_path}")
    matches = [
        entry
        for entry in entries
        if isinstance(entry, dict)
        and type(entry.get("index")) is int
        and entry["index"] == slot
    ]
    if len(matches) != 1:
        raise ValueError(
            f"expected one extracted EMI entry for {identifier}; found {len(matches)}"
        )
    raw = matches[0]
    name = raw.get("name")
    if not isinstance(name, str) or not name or Path(name).name != name or "\\" in name:
        raise ValueError(f"invalid extracted EMI payload name: {name!r}")
    payload = archive_dir / name
    if not payload.is_file():
        raise FileNotFoundError(f"missing extracted EMI payload: {payload}")
    entry_type = int(raw.get("type") or 0)
    load_address = int(raw.get("ram_ptr") or 0)
    if read_input is None:
        size, digest = payload.stat().st_size, file_sha256(payload)
    else:
        content = read_input(payload.relative_to(root).as_posix())
        size, digest = len(content), hashlib.sha256(content).hexdigest()
    return {
        "id": f"{archive_id}#{slot}",
        "archive_path": str(archive_dir.parent / f"{archive_dir.name}.EMI"),
        "manifest_path": str(manifest_path),
        "index": slot,
        "entry": raw,
        "payload_path": str(payload),
        "sha256": digest,
        "load_address": load_address,
        "size": size,
        "payload_kind": _payload_kind(entry_type),
    }


TARGET_RE = re.compile(r"^(?P<archive>.+?)(?:\.EMI)?#(?P<slot>\d+)$", re.I)


AUDIO_TYPES = {6, 7, 8, 10}


ARCHIVE_PART_RE = re.compile(r"^[A-Za-z0-9][A-Za-z0-9_.-]*$")


def _archive_parts(archive_id: str) -> tuple[str, str]:
    parts = archive_id.replace("\\", "/").split("/")
    if len(parts) != 2 or any(
        part in {".", ".."} or ARCHIVE_PART_RE.fullmatch(part) is None for part in parts
    ):
        raise ValueError(f"invalid EMI archive id: {archive_id!r}")
    return parts[0], parts[1]


def _payload_kind(entry_type: int) -> str:
    if entry_type == 3:
        return "image"
    if entry_type in AUDIO_TYPES:
        return "audio"
    return "ram" if entry_type == 0 else "unresolved"


def target_slug(entry: dict[str, Any]) -> str:
    family, archive = _archive_parts(str(entry["archive_id"]))
    slot = int(entry["slot"])
    if not 0 <= slot <= 255:
        raise ValueError(f"invalid EMI slot: {slot}")
    return f"{family.lower()}/{archive.lower()}/{slot:02d}"


def resolve_entry(catalog: dict[str, Any], identifier: str) -> dict[str, Any]:
    try:
        normalized = normalize_target_id(identifier)
    except ValueError:
        normalized = None
    if normalized is not None and normalized.value.startswith("emi/"):
        _, family, archive, slot_text = normalized.value.split("/", 3)
        archive_id, slot = f"{family}/{archive}".upper(), int(slot_text)
    else:
        match = TARGET_RE.fullmatch(identifier.replace("\\", "/"))
        if match is None:
            raise ValueError("entry must look like BIN/BATTLE/BATTLE.EMI#3")
        archive_id = match.group("archive").removesuffix(".EMI")
        archive_id = (
            archive_id[4:] if archive_id.upper().startswith("BIN/") else archive_id
        )
        archive_id, slot = archive_id.upper(), int(match.group("slot"))
    matches = [
        entry
        for entry in catalog.get("entries", [])
        if str(entry["archive_id"]).upper() == archive_id and int(entry["slot"]) == slot
    ]
    if len(matches) != 1:
        raise ValueError(
            f"expected one extracted EMI entry for {identifier}; found {len(matches)}"
        )
    return matches[0]
