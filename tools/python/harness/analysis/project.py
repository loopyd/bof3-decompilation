"""In-memory, target-qualified Rizin replay composition."""

from __future__ import annotations

from harness.common.paths import REVIEWED_OVERLAY_NAME, TARGETS_ROOT

import hashlib
import io
import json
from harness.common.models import HarnessRecord, dataclass
from collections.abc import Mapping
from pathlib import Path

from .engine import EngineIdentity, build_snapshot, find_engine
from ..domain.registry import lookup_target_manifest
from ..domain.manifests import TargetManifest
from ..domain.layout import parse_splat_layout
from ..domain.psx import (
    binary_offset_for,
    is_psx_exe,
    validate_psx_header,
)
from ..domain.symbols import MapSymbol, load_target_symbols
from .snapshot import SNAPSHOT_SCHEMA, snapshot_path, write_snapshot
from .typeimports import type_replay


@dataclass(frozen=True)
class RizinProjectSpec(HarnessRecord):
    target: str
    binary: Path
    load_address: int
    binary_offset: int
    source_dir: Path
    snapshot: Path
    reviewed_addresses: frozenset[int]
    replay: str
    replay_sha256: str
    expected_lifts: dict[str, int | tuple[int, ...]]
    source_paths: tuple[Path, ...] = ()


def _baseline(symbols: list[MapSymbol], roots: frozenset[int]) -> str:
    lines = [
        "e asm.arch=mips",
        "e asm.bits=32",
        "e scr.color=0",
        "fs bof3",
    ]
    for address in sorted(roots):
        lines.append(f"af @ 0x{address:08X}")
    for symbol in symbols:
        name = symbol.canonical_name
        if name.startswith("func_"):
            lines.extend(
                (f"af @ 0x{symbol.address:08X}", f"afn {name} 0x{symbol.address:08X}")
            )
        else:
            lines.append(f"f {name} 4 @ 0x{symbol.address:08X}")
    return "\n".join(lines) + "\n"


def _reviewed_overlay(path: Path) -> str:
    if not path.is_file():
        return ""
    return path.read_text(encoding="utf-8")


def replay_commands(replay: str) -> list[str]:
    return [
        line.strip()
        for line in replay.splitlines()
        if line.strip() and not line.lstrip().startswith("#")
    ]


def prepare_target(
    root: Path,
    target_id: str,
    *,
    manifest: TargetManifest | None = None,
    manifests: Mapping[str, TargetManifest] | None = None,
    layout=None,
    files=None,
) -> RizinProjectSpec:
    """Compose a target recipe without writing generated project files."""

    if files is not None and manifest is None:
        raise ValueError("captured recipe requires its manifest")
    manifest = lookup_target_manifest(root, target_id) if manifest is None else manifest
    if manifest is None:
        raise ValueError(f"unknown target: {target_id}")
    binary = root / manifest.binary
    if files is None and not binary.is_file():
        raise FileNotFoundError(f"target binary not found: {manifest.binary}")
    splat = root / manifest.splat
    if layout is None:
        if files is None:
            layout = parse_splat_layout(splat, manifest.load_address)
        else:
            from ..domain.layout import parse_splat_text

            layout = parse_splat_text(
                files.text(splat), manifest.load_address, origin=splat
            )
    roots = frozenset(layout.reviewed_function_addresses)
    binary_bytes = binary.read_bytes() if files is None else files.read(binary)
    binary_offset = binary_offset_for(binary_bytes)
    if is_psx_exe(binary_bytes):
        validate_psx_header(
            binary_bytes, manifest.load_address, binary_name=manifest.binary
        )
    payload_size = len(binary_bytes) - binary_offset
    if payload_size <= 0:
        raise ValueError(f"target payload is empty: {manifest.binary}")
    binary_end = manifest.load_address + payload_size
    invalid_roots = sorted(
        address
        for address in roots
        if address % 4 or not manifest.load_address <= address < binary_end
    )
    if invalid_roots:
        rendered = ", ".join(f"0x{address:08X}" for address in invalid_roots)
        raise ValueError(f"reviewed function roots outside target image: {rendered}")
    overlay = root / TARGETS_ROOT / manifest.id.value / REVIEWED_OVERLAY_NAME
    if files is None:
        overlay_text = _reviewed_overlay(overlay)
    else:
        overlay_bytes = files.read_optional(overlay)
        overlay_text = (
            ""
            if overlay_bytes is None
            else io.StringIO(overlay_bytes.decode("utf-8"), newline=None).read()
        )
    # `aa` seeds the current seek; unmapped zero avoids an entry for rootless data.
    replay = (
        _baseline(
            load_target_symbols(
                root,
                manifest.id.value,
                psyq_space=manifest.psyq_space,
                read_file=None if files is None else files.read_optional,
                manifests=manifests,
            ),
            roots,
        )
        + type_replay(root, overlay_text, files=files)
        + (
            f"s 0x{min(roots, default=0):08X}\n"
            if manifest.kind == "emi" and manifest.load_address not in roots
            else ""
        )
        + overlay_text
    )
    # Explicit claim identity participates in the Rizin fingerprint: comment
    # lines are filtered out by replay_commands but change replay_sha256, so
    # adding/removing/renaming a claimed source, support unit, or header
    # marks the snapshot stale and forces re-analysis.
    claim_lines = "\n".join(
        f"# claim {claimed}"
        for claimed in (manifest.sources + manifest.support_sources + manifest.headers)
    )
    if claim_lines:
        replay += claim_lines + "\n"
    replay += f"# binary_offset 0x{binary_offset:X}\n"
    from ..domain.claims import manifest_source_paths
    from ..domain.sources import expected_lift_sources

    expected_lifts = expected_lift_sources(layout, root / manifest.source_dir)
    try:
        source_paths = tuple(manifest_source_paths(root, manifest))
    except ValueError:
        source_paths = ()
    return RizinProjectSpec(
        target=manifest.id.value,
        binary=binary,
        load_address=manifest.load_address,
        binary_offset=binary_offset,
        source_dir=root / manifest.source_dir,
        snapshot=snapshot_path(root, manifest.id.value),
        reviewed_addresses=roots,
        replay=replay,
        replay_sha256=hashlib.sha256(replay.encode()).hexdigest(),
        expected_lifts=expected_lifts,
        source_paths=source_paths,
    )


def analyze_project(root: Path, target_id: str) -> RizinProjectSpec:
    target = prepare_target(root, target_id)
    engine = find_engine("rizin", root=root)
    snapshot = build_snapshot(
        engine,
        target.binary,
        target.load_address,
        target.target,
        binary_offset=target.binary_offset,
        reviewed_addresses=set(target.reviewed_addresses),
        replay_commands=replay_commands(target.replay),
        replay_sha256=target.replay_sha256,
        source_dir=target.source_dir,
        source_paths=target.source_paths or None,
        expected_lifts=target.expected_lifts,
    )
    write_snapshot(snapshot, target.snapshot)
    return target


def status(
    root: Path,
    target_id: str,
    *,
    manifest: TargetManifest | None = None,
    manifests: Mapping[str, TargetManifest] | None = None,
) -> dict[str, object]:
    from .coordination import analysis_reader

    with analysis_reader(root):
        target = prepare_target(root, target_id, manifest=manifest, manifests=manifests)
        return _snapshot_status(root, target)


def _snapshot_status(root: Path, target: RizinProjectSpec) -> dict[str, object]:
    binary_sha256 = hashlib.sha256(target.binary.read_bytes()).hexdigest()
    snapshot_exists = target.snapshot.is_file()
    fresh = False
    if snapshot_exists:
        try:
            payload = json.loads(target.snapshot.read_text(encoding="utf-8"))
            fresh = (
                payload.get("schema") == SNAPSHOT_SCHEMA
                and payload.get("target") == target.target
                and payload.get("engine", {}).get("name") == "rizin"
                and payload.get("inputs", {}).get("binary_sha256") == binary_sha256
                and payload.get("inputs", {}).get("replay_sha256")
                == target.replay_sha256
            )
        except (OSError, ValueError, json.JSONDecodeError):
            fresh = False
    return {
        "target": target.target,
        "snapshot": str(target.snapshot.relative_to(root)),
        "snapshot_exists": snapshot_exists,
        "fresh": fresh,
        "binary_sha256": binary_sha256,
        "replay_sha256": target.replay_sha256,
    }


def rizin_argv(
    target: RizinProjectSpec,
    engine: EngineIdentity,
    *,
    commands: tuple[str, ...] = (),
    quiet: bool = False,
) -> list[str]:
    argv = [
        str(engine.executable),
        "-N",
        "-n",
        "-a",
        "mips",
        "-b",
        "32",
        "-E",
        "little",
        "-m",
        f"0x{target.load_address - target.binary_offset:08X}",
    ]
    if quiet:
        argv.append("-q")
    for command in (*replay_commands(target.replay), *commands):
        argv.extend(("-c", command))
    argv.append(str(target.binary))
    return argv


__all__ = [
    "RizinProjectSpec",
    "analyze_project",
    "prepare_target",
    "replay_commands",
    "rizin_argv",
    "status",
]
