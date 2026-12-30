"""Project explicitly claimed multi-target C sources into build units."""

from __future__ import annotations

from pathlib import Path
import re
import tomllib

from harness.common.files import atomic_write, read_file
from harness.common.paths import BOF3_SOURCE_PREFIX, OUT_ROOT

from . import cache
from .functions import _mask_lexemes, parse_function_records
from .ids import normalize_target_id
from .manifests import TargetManifest, _parse_path_claims

_UNIT_ROOT = f"{OUT_ROOT}/target-units"
_MARKER = re.compile(r"/\* @target (\S+) \*/")


def _check_target(target: str) -> None:
    if (
        not re.fullmatch(r"(?:emi/[a-z0-9_-]+/[a-z0-9_-]+/\d+|exe/[a-z0-9_-]+)", target)
        or normalize_target_id(target).value != target
    ):
        raise ValueError(f"invalid target unit id: {target!r}")


def unit_path(target: str, source: str) -> str:
    _check_target(target)
    _parse_path_claims({"target_sources": [source]}, "target_sources")
    if not source.startswith(BOF3_SOURCE_PREFIX) or Path(source).suffix != ".c":
        raise ValueError(f"invalid target source: {source!r}")
    return f"{_UNIT_ROOT}/{target}/{Path(source).name}"


def authored_path(manifest: TargetManifest, source: str) -> str:
    for path in manifest.target_sources:
        if unit_path(manifest.id.value, path) == source:
            return path
    return source


def split_units(text: str) -> dict[str, str]:
    prefix = []
    section = prefix
    sections: dict[str, list[str]] = {}
    for line in text.splitlines(keepends=True):
        if "@target" not in line:
            section.append(line)
            continue
        marker = _MARKER.fullmatch(line.strip())
        if not marker:
            raise ValueError(f"malformed target marker: {line.strip()}")
        target = marker[1]
        _check_target(target)
        if target in sections:
            raise ValueError(f"duplicate target section: {target}")
        section = sections[target] = []
    if not sections:
        raise ValueError("missing target sections")
    shared = "".join(prefix)
    units = {}
    for target, lines in sections.items():
        unit = shared + "".join(lines)
        records = parse_function_records(unit)
        if not records or any(
            record.kind != "template" or record.metadata_start < len(shared)
            for record in records
        ):
            raise ValueError(f"{target}: expected standalone template records")
        trailing, _ = _mask_lexemes(unit[records[-1].implementation_end :])
        if trailing.strip():
            raise ValueError(f"{target}: unexpected content after final template")
        units[target] = unit
    return units


def _claims(root: Path, manifests: dict[str, TargetManifest] | None):
    if manifests is not None:
        for target, manifest in manifests.items():
            sources = manifest.target_sources
            ordinary = list(manifest.sources)
            for source in sources:
                output = unit_path(target, source)
                if output in ordinary:
                    ordinary.remove(output)
            yield target, sources, tuple(ordinary) + manifest.support_sources
        return
    _, inputs = cache.read_manifest_inputs(root)
    for content in inputs.values():
        raw = tomllib.loads(content.decode())
        yield (
            normalize_target_id(raw["id"]).value,
            _parse_path_claims(raw, "target_sources"),
            _parse_path_claims(raw, "sources")
            + _parse_path_claims(raw, "support_sources"),
        )


def _projections(
    root: Path, manifests: dict[str, TargetManifest] | None
) -> dict[str, tuple[str, bytes]]:
    owners: dict[str, set[str]] = {}
    ordinary = set()
    outputs = set()
    targets = set()
    for target, sources, other in _claims(root, manifests):
        if target in targets:
            raise ValueError(f"duplicate target manifest: {target}")
        targets.add(target)
        ordinary.update(other)
        for source in sources:
            output = unit_path(target, source)
            if output in outputs:
                raise ValueError(f"target unit collision: {output}")
            outputs.add(output)
            owners.setdefault(source, set()).add(target)
    conflicts = ordinary.intersection(outputs | owners.keys())
    if conflicts:
        raise ValueError(f"target sources overlap ordinary claims: {sorted(conflicts)}")
    projections = {}
    for source, expected in owners.items():
        content = read_file(root, source)
        assert content is not None
        units = split_units(content.decode())
        if units.keys() != expected:
            raise ValueError(
                f"{source}: missing targets {sorted(expected - units.keys())}, "
                f"unexpected targets {sorted(units.keys() - expected)}"
            )
        for target, text in units.items():
            projections[unit_path(target, source)] = (source, text.encode())
    return projections


def materialize(
    root: Path, *, manifests: dict[str, TargetManifest] | None = None
) -> dict[str, str]:
    projections = _projections(root, manifests)
    for output, (_, content) in projections.items():
        current = read_file(root, output, missing_ok=True)
        if current != content:
            atomic_write(root, output, content, expected=current)
    return {output: source for output, (source, _) in projections.items()}


def is_unit(root: Path, path: Path) -> bool:
    if path.is_absolute():
        if not path.is_relative_to(root):
            return False
        path = path.relative_to(root)
    if not path.is_relative_to(_UNIT_ROOT):
        return False
    name = path.as_posix()
    projection = _projections(root, None).get(name)
    return (
        projection is not None
        and read_file(root, name, missing_ok=True) == projection[1]
    )
