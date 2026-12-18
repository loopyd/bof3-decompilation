"""Match complete Psy-Q object signatures against target-qualified binaries.

The signature database identifies compiled objects only. It intentionally does
not import SDK headers or mutate reviewed maps: headers own declarations, while
Rizin snapshots supply call-site evidence through ``PsyqSignatureCalls``.
"""

from __future__ import annotations

from collections import defaultdict
import json
from pathlib import Path
from typing import Any, Iterable

from harness.common.io import repo_layout

from .headers import PsyqHeaders
from .models import (
    INDEX_SCHEMA,
    PsyqHeaderCatalog,
    PsyqPaths,
    PsyqSignatureEntry,
)
from .signature_calls import PsyqSignatureCalls

SIGNATURE_VERSIONS = (
    "260",
    "300",
    "330",
    "340",
    "350",
    "3610",
    "3611",
    "370",
    "400",
    "410",
    "420",
    "430",
    "440",
    "450",
    "460",
    "470",
)
HISTORICAL_PRIMARY_VERSIONS = ("3610", "3611", "370", "400")
REGIONAL_REBUILD_VERSIONS = ("410",)


class PsyqSignatures:
    """Scanner and durable index owner for target-qualified PsyQ signatures."""

    versions = SIGNATURE_VERSIONS
    historical_primary_versions = HISTORICAL_PRIMARY_VERSIONS
    regional_rebuild_versions = REGIONAL_REBUILD_VERSIONS

    def __init__(self, root: Path) -> None:
        self.root = root
        self.paths = PsyqPaths(root=root)

    @property
    def signature_root(self) -> Path:
        return self.root / "toolchains" / "psx_psyq_signatures"

    @staticmethod
    def _parse_signature(value: object, *, source: Path) -> tuple[bytes, bytes]:
        if not isinstance(value, str):
            raise ValueError(f"invalid signature in {source}")
        tokens = value.split()
        if not tokens or len(tokens) % 4:
            raise ValueError(f"signature must contain aligned bytes in {source}")
        data = bytearray()
        mask = bytearray()
        for token in tokens:
            if token == "??":
                data.append(0)
                mask.append(0)
                continue
            try:
                data.append(int(token, 16))
            except ValueError as exc:
                raise ValueError(
                    f"invalid signature byte {token!r} in {source}"
                ) from exc
            mask.append(0xFF)
        return bytes(data), bytes(mask)

    @staticmethod
    def _symbols(labels: object, *, source: Path) -> tuple[tuple[str, int], ...]:
        if not isinstance(labels, list):
            raise ValueError(f"invalid labels in {source}")
        rows: list[tuple[str, int]] = []
        for label in labels:
            if not isinstance(label, dict):
                raise ValueError(f"invalid label in {source}")
            name, offset = label.get("name"), label.get("offset")
            if not isinstance(name, str) or not isinstance(offset, int) or offset < 0:
                raise ValueError(f"invalid label in {source}")
            if name.startswith(("loc_", "text_")):
                continue
            rows.append((name, offset))
        return tuple(sorted(set(rows), key=lambda row: (row[1], row[0])))

    def _signature_entries(self) -> list[PsyqSignatureEntry]:
        directory = self.signature_root
        if not directory.is_dir() or not (directory / ".git").exists():
            raise FileNotFoundError(
                "Psy-Q signature submodule is unavailable; run "
                "git submodule update --init toolchains/psx_psyq_signatures"
            )
        grouped: dict[tuple[str, str, bytes, bytes], dict[str, set[Any]]] = {}
        seen_versions: set[str] = set()
        for version in self.versions:
            version_directory = directory / version
            if not version_directory.is_dir():
                continue
            seen_versions.add(version)
            paths = sorted(
                [
                    *version_directory.glob("*.LIB.json"),
                    *version_directory.glob("*.OBJ.json"),
                ]
            )
            for path in paths:
                raw = json.loads(path.read_text(encoding="utf-8"))
                if not isinstance(raw, list):
                    raise ValueError(f"signature document is not a list: {path}")
                for row in raw:
                    if not isinstance(row, dict) or not isinstance(
                        row.get("name"), str
                    ):
                        raise ValueError(f"invalid signature object in {path}")
                    if not isinstance(row.get("sig"), str) or not row["sig"].split():
                        continue
                    data, mask = self._parse_signature(row.get("sig"), source=path)
                    symbols = self._symbols(row.get("labels"), source=path)
                    key = (path.name.removesuffix(".json"), row["name"], data, mask)
                    merged = grouped.setdefault(
                        key, {"versions": set(), "symbols": set()}
                    )
                    merged["versions"].add(version)
                    merged["symbols"].update(symbols)
        if not seen_versions:
            raise ValueError(f"no requested Psy-Q signature versions under {directory}")
        entries: list[PsyqSignatureEntry] = []
        for (library, object_name, data, mask), merged in grouped.items():
            entries.append(
                PsyqSignatureEntry(
                    library=library,
                    object=object_name,
                    data=data,
                    mask=mask,
                    symbols=tuple(
                        sorted(merged["symbols"], key=lambda row: (row[1], row[0]))
                    ),
                    versions=tuple(sorted(merged["versions"])),
                    anchor=self._longest_fixed_run(data, mask),
                )
            )
        return sorted(
            entries, key=lambda entry: (entry.library, entry.object, entry.versions)
        )

    @staticmethod
    def _longest_fixed_run(data: bytes, mask: bytes) -> tuple[int, bytes]:
        best_start = best_end = 0
        start: int | None = None
        for index, value in enumerate(mask + b"\0"):
            if value and start is None:
                start = index
            elif not value and start is not None:
                if index - start > best_end - best_start:
                    best_start, best_end = start, index
                start = None
        return best_start, data[best_start:best_end]

    @staticmethod
    def _matches(
        payload: bytes, data: bytes, mask: bytes, anchor: tuple[int, bytes]
    ) -> Iterable[int]:
        anchor_offset, needle = anchor
        if len(data) > len(payload):
            return
        if not needle:
            return
        start = 0
        while True:
            found = payload.find(needle, start)
            if found < 0:
                return
            offset = found - anchor_offset
            start = found + 1
            if offset < 0 or offset % 4 or offset + len(data) > len(payload):
                continue
            candidate = payload[offset : offset + len(data)]
            if all(
                not required or candidate[index] == data[index]
                for index, required in enumerate(mask)
            ):
                yield offset

    def scan(self) -> dict[str, Any]:
        """Scan every manifest binary and return complete-object signature evidence."""

        from harness.domain.manifests import load_target_manifests

        manifests = load_target_manifests(self.root)
        entries = self._signature_entries()
        include_root = repo_layout(self.root).psyq_include_dir
        catalog = (
            PsyqHeaders(include_root).catalog()
            if include_root.is_dir()
            else PsyqHeaderCatalog()
        )
        header_index = catalog.declarations_by_name()
        results: list[dict[str, Any]] = []
        for target, manifest in sorted(manifests.items()):
            binary = self.root / manifest.binary
            if not binary.is_file():
                raise FileNotFoundError(f"missing target binary: {manifest.binary}")
            payload = binary.read_bytes()
            for entry in entries:
                for offset in self._matches(
                    payload, entry.data, entry.mask, entry.anchor
                ):
                    labels = []
                    for name, label_offset in entry.symbols:
                        label: dict[str, Any] = {
                            "name": name,
                            "address": f"0x{manifest.load_address + offset + label_offset:08X}",
                        }
                        declaration = catalog.declaration_from_index(header_index, name)
                        if declaration is not None:
                            label["declaration"] = declaration
                        labels.append(label)
                    results.append(
                        {
                            "target": target,
                            "address": f"0x{manifest.load_address + offset:08X}",
                            "library": entry.library,
                            "object": entry.object,
                            "versions": list(entry.versions),
                            "symbols": [name for name, _ in entry.symbols],
                            "labels": labels,
                        }
                    )
        results.sort(
            key=lambda row: (
                row["target"],
                int(row["address"], 16),
                row["library"],
                row["object"],
                row["versions"],
            )
        )
        version_evidence = self._version_evidence(sorted(manifests), results)
        return {
            "schema": INDEX_SCHEMA,
            "signature_versions": list(self.versions),
            "targets": sorted(manifests),
            "matches": results,
            "version_evidence": version_evidence,
        }

    def _version_evidence(
        self, targets: list[str], matches: list[dict[str, Any]]
    ) -> list[dict[str, Any]]:
        by_target: dict[str, list[dict[str, Any]]] = defaultdict(list)
        for match in matches:
            by_target[str(match["target"])].append(match)
        evidence: list[dict[str, Any]] = []
        for target in targets:
            target_matches = by_target[target]
            counts = {
                version: sum(version in match["versions"] for match in target_matches)
                for version in self.versions
            }
            alignment_scores = {
                version: round(
                    sum(
                        1.0 / len(match["versions"])
                        for match in target_matches
                        if version in match["versions"]
                    ),
                    6,
                )
                for version in self.versions
            }
            maximum = max(counts.values(), default=0)
            best = [
                version
                for version in self.versions
                if maximum and counts[version] == maximum
            ]
            alignment_maximum = max(alignment_scores.values(), default=0.0)
            alignment_best = [
                version
                for version in self.versions
                if alignment_maximum and alignment_scores[version] == alignment_maximum
            ]
            historical_maximum = max(
                (counts[version] for version in self.historical_primary_versions),
                default=0,
            )
            historical_best = [
                version
                for version in self.historical_primary_versions
                if historical_maximum and counts[version] == historical_maximum
            ]
            disagreements = [
                {
                    key: match[key]
                    for key in ("address", "library", "object", "versions")
                }
                for match in target_matches
                if best and not any(version in match["versions"] for version in best)
            ]
            evidence.append(
                {
                    "target": target,
                    "match_count": len(target_matches),
                    "best_versions": best,
                    "alignment_best_versions": alignment_best,
                    "version_alignment_scores": [
                        {"version": version, "score": alignment_scores[version]}
                        for version in self.versions
                    ],
                    "historical_primary_versions": list(
                        self.historical_primary_versions
                    ),
                    "historical_best_versions": historical_best,
                    "regional_rebuild_versions": list(self.regional_rebuild_versions),
                    "version_match_counts": [
                        {"version": version, "matches": counts[version]}
                        for version in self.versions
                    ],
                    "disagreement_count": len(disagreements),
                    "disagreements": disagreements,
                }
            )
        return evidence

    def write_index(self) -> dict[str, Any]:
        payload = self.scan()
        PsyqHeaders.write_index(self.root, "4.7")
        PsyqSignatureCalls.write_json(self.paths.signature_index, payload)
        return payload


__all__ = ["PsyqSignatures", "SIGNATURE_VERSIONS"]
