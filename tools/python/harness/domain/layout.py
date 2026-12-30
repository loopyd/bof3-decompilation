"""Structural parser for reviewed Splat layouts."""

from __future__ import annotations

from harness.repository.memory import InMemoryCache
import hashlib
import re
from harness.common.models import HarnessRecord, dataclass
from pathlib import Path, PurePosixPath

import yaml

from .psx import PsxPayload, reviewed_range_digest


_RAW_FUNCTION = re.compile(r"func_[0-9A-F]{8}\Z")
_MIXED_CASE_RAW_FUNCTION = re.compile(r"func_[0-9A-Fa-f]{8}\Z")


@dataclass(frozen=True)
class SplatBoundary(HarnessRecord):
    file_start: int
    file_end: int | None
    virtual_start: int
    virtual_end: int | None
    kind: str
    name: str | None
    source: str | None = None
    behavior: str | None = None

    @property
    def is_function(self) -> bool:
        return self.kind in {"c", "asm"}

    @property
    def function_name(self) -> str | None:
        return self.name

    @property
    def function_address(self) -> int | None:
        if self.name and self.name.startswith("func_"):
            try:
                return int(self.name[5:], 16)
            except ValueError:
                return None
        return None

    @property
    def file_size(self) -> int | None:
        return None if self.file_end is None else self.file_end - self.file_start

    @property
    def virtual_size(self) -> int | None:
        return (
            None if self.virtual_end is None else self.virtual_end - self.virtual_start
        )


@dataclass(frozen=True)
class ReviewedSplatLayout(HarnessRecord):
    boundaries: tuple[SplatBoundary, ...]
    load_address: int
    sha256: str
    symbol_map_paths: tuple[str, ...]

    @property
    def has_reviewed_functions(self) -> bool:
        return any(boundary.is_function for boundary in self.boundaries)

    @property
    def reviewed_function_addresses(self) -> tuple[int, ...]:
        return tuple(
            boundary.virtual_start
            for boundary in self.boundaries
            if boundary.is_function
        )

    def find_containing_boundary(self, address: int) -> SplatBoundary | None:
        return next(
            (
                boundary
                for boundary in self.boundaries
                if boundary.virtual_start <= address
                and (boundary.virtual_end is None or address < boundary.virtual_end)
            ),
            None,
        )

    def find_boundary_at(self, address: int) -> SplatBoundary | None:
        return next(
            (
                boundary
                for boundary in self.boundaries
                if boundary.virtual_start == address
            ),
            None,
        )

    def reviewed_range_identity(
        self, payload: PsxPayload, *, binary: bytes
    ) -> dict[int, tuple[str, int]]:
        """Map each reviewed, finite function start to ``(reviewed_sha256, reviewed_size)``.

        The digest/size are over the reviewed Splat half-open range, not the
        analyzer size, so a group's reviewed identity is independent of how
        the analyzer sliced the same bytes.  Boundaries whose end is not
        contained in the payload are skipped (they cannot be hashed from the
        image).  Only named function boundaries participate.
        """
        identity: dict[int, tuple[str, int]] = {}
        for boundary in self.boundaries:
            if not boundary.is_function or boundary.name is None:
                continue
            digest = reviewed_range_digest(
                payload, boundary.virtual_start, boundary.virtual_end, binary=binary
            )
            if digest is not None:
                identity[boundary.virtual_start] = digest
        return identity


def _integer(value: object, *, field: str) -> int:
    if isinstance(value, int):
        return value
    if isinstance(value, str):
        try:
            return int(value, 0)
        except ValueError as exc:
            raise ValueError(f"invalid Splat {field}: {value!r}") from exc
    raise ValueError(f"invalid Splat {field}: {value!r}")


def _row(
    value: object,
) -> tuple[int, str, str | None, str | None, str | None] | None:
    if not isinstance(value, list) or len(value) < 2 or not isinstance(value[1], str):
        return None
    name: str | None = None
    source: str | None = None
    behavior: str | None = None
    metadata = value[2] if len(value) >= 3 else None
    if isinstance(metadata, str):
        name = metadata
        owners = []
        for extra in value[3:]:
            if isinstance(extra, str) and extra.startswith("@source:"):
                source = extra.split(":", 1)[1].strip()
            elif isinstance(extra, str) and extra.startswith("@behavior:"):
                behavior = extra.split(":", 1)[1].strip()
            elif isinstance(extra, str) and extra.startswith("@target:"):
                owners.append(extra.split(":", 1)[1].strip())
        if owners:
            from .target_units import unit_path

            if not source or len(owners) != 1 or value[1] != "c":
                raise ValueError("target-qualified C row requires one owner and source")
            source = unit_path(owners[0], source)
    elif isinstance(metadata, dict):
        name = metadata.get("name")
        source = metadata.get("source")
        behavior = metadata.get("behavior")
        if name is not None:
            name = str(name)
        if source is not None:
            source = str(source)
        if behavior is not None:
            behavior = str(behavior)
    if (
        name
        and _MIXED_CASE_RAW_FUNCTION.fullmatch(name)
        and not _RAW_FUNCTION.fullmatch(name)
    ):
        raise ValueError(f"non-canonical Splat function name: {name}")
    return (
        _integer(value[0], field="offset"),
        value[1],
        name,
        source,
        behavior,
    )


_LAYOUT_CACHE = InMemoryCache("harness.domain.layout", maxsize=512)


def parse_splat_layout(splat_path: Path, load_address: int) -> ReviewedSplatLayout:
    """Read a layout file with the existing UTF-8 text and newline conventions."""
    return parse_splat_text(
        splat_path.read_text(encoding="utf-8"), load_address, origin=splat_path
    )


def parse_splat_text(
    text: str, load_address: int, *, origin: str | Path = "<text>"
) -> ReviewedSplatLayout:
    """Parse supplied text without I/O; hash its exact UTF-8 representation."""
    if not isinstance(text, str):
        raise TypeError("Splat layout text must be a string")
    fingerprint = hashlib.sha256(text.encode()).hexdigest()
    return _LAYOUT_CACHE.get_or_load(
        (str(origin), load_address),
        lambda: _parse_layout(text, load_address, origin, fingerprint),
        fingerprint=fingerprint,
    )


def _parse_layout(
    text: str, load_address: int, origin: str | Path, fingerprint: str
) -> ReviewedSplatLayout:
    document = yaml.load(text, Loader=getattr(yaml, "CSafeLoader", yaml.SafeLoader))
    if not isinstance(document, dict) or not isinstance(document.get("segments"), list):
        raise ValueError(f"invalid Splat segments in {origin}")

    starts: list[tuple[int, int, str, str | None, str | None, str | None]] = []
    eof: int | None = None
    for segment in document["segments"]:
        if isinstance(segment, list):
            if len(segment) == 1:
                eof = _integer(segment[0], field="EOF")
                continue
            parsed = _row(segment)
            if parsed is not None:
                offset, kind, name, source, behavior = parsed
                starts.append(
                    (offset, load_address + offset, kind, name, source, behavior)
                )
            continue
        if not isinstance(segment, dict):
            raise ValueError(f"unsupported Splat segment in {origin}: {segment!r}")
        segment_start = _integer(segment.get("start", 0), field="segment start")
        segment_vram = _integer(
            segment.get("vram", load_address + segment_start), field="segment vram"
        )
        subsegments = segment.get("subsegments", [])
        if not isinstance(subsegments, list):
            raise ValueError(f"invalid Splat subsegments in {origin}")
        for subsegment in subsegments:
            parsed = _row(subsegment)
            if parsed is None:
                raise ValueError(
                    f"unsupported Splat subsegment in {origin}: {subsegment!r}"
                )
            offset, kind, name, source, behavior = parsed
            starts.append(
                (
                    offset,
                    segment_vram + offset - segment_start,
                    kind,
                    name,
                    source,
                    behavior,
                )
            )

    starts.sort(key=lambda item: item[0])
    boundaries: list[SplatBoundary] = []
    for index, (
        file_start,
        virtual_start,
        kind,
        name,
        source,
        behavior,
    ) in enumerate(starts):
        file_end = starts[index + 1][0] if index + 1 < len(starts) else eof
        virtual_end = (
            virtual_start + file_end - file_start if file_end is not None else None
        )
        boundaries.append(
            SplatBoundary(
                file_start,
                file_end,
                virtual_start,
                virtual_end,
                kind,
                name,
                source,
                behavior,
            )
        )
    options = document.get("options", {})
    if not isinstance(options, dict):
        raise ValueError(f"invalid Splat options in {origin}")
    symbol_maps = options.get("symbol_addrs_path", [])
    if isinstance(symbol_maps, str):
        symbol_maps = [symbol_maps]
    if not isinstance(symbol_maps, list) or not all(
        isinstance(path, str)
        and bool(path)
        and not PurePosixPath(path).is_absolute()
        and ".." not in PurePosixPath(path).parts
        for path in symbol_maps
    ):
        raise ValueError(f"invalid Splat symbol_addrs_path in {origin}")
    return ReviewedSplatLayout(
        tuple(boundaries),
        load_address,
        fingerprint,
        tuple(symbol_maps),
    )


__all__ = ["SplatBoundary", "ReviewedSplatLayout", "parse_splat_layout"]


def parse_asm_directory(root: Path, splat: Path) -> Path:
    """Resolve the configured Splat asm output directory."""
    match = re.search(
        r"^\s*asm_path:\s*(\S+)\s*$",
        splat.read_text(encoding="utf-8"),
        re.MULTILINE,
    )
    if match is None:
        raise ValueError(f"splat config missing asm_path: {splat}")
    return root / match.group(1)
