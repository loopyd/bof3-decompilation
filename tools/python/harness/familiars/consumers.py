"""Conservative current source consumers of explicitly selected identifiers."""

from __future__ import annotations

from collections import defaultdict
from collections.abc import Callable, Mapping
from pathlib import Path

from harness.common.lexicon import c_identifiers, mask_c_text
from harness.domain.claims import manifest_source_paths
from harness.domain.functions import collect_lift_metadata
from harness.domain.includes import local_include_files, parse_literal_includes
from harness.domain.manifests import TargetManifest, load_target_manifests
from harness.domain.symbols import map_path


class SourceScan:
    """One input generation shared by all selector checks in a batch."""

    def __init__(
        self,
        root: Path,
        *,
        manifests: Mapping[str, TargetManifest] | None = None,
        read_source: Callable[[Path], str] | None = None,
        include_dependencies: bool = False,
    ) -> None:
        self._root = root
        self._read_source = read_source
        self._text: dict[Path, str] = {}
        self._tokens: dict[Path, set[str]] = {}
        self._owned: dict[str, set[str]] = {}
        self._mentions: dict[str, set[tuple[str, Path]]] = defaultdict(set)
        self._errors: dict[tuple[str, Path], str] = {}
        self._addresses: dict[Path, tuple[int, ...]] = {}
        if manifests is None:
            manifests = load_target_manifests(root)
        for owner, manifest in sorted(manifests.items()):
            for source in manifest_source_paths(root, manifest):
                if source.suffix != ".c":
                    continue
                try:
                    self._index(owner, source, include_dependencies)
                except (OSError, UnicodeError, ValueError) as error:
                    self._errors[owner, source] = str(error)

    def _index(self, owner: str, source: Path, include_dependencies: bool) -> None:
        names = self._identifiers(source)
        if include_dependencies:
            names = names.copy()
            for path in local_include_files(
                self._root,
                [source],
                include_angle=True,
                strict=True,
                require_literal=True,
                read_source=self._read,
            ):
                names.update(self._identifiers(path))
        location = (owner, source)
        for name in names:
            self._mentions[name].add(location)

    def _read(self, path: Path) -> str:
        if path not in self._text:
            self._text[path] = (
                self._read_source(path)
                if self._read_source
                else path.read_text(encoding="utf-8")
            )
        return self._text[path]

    def _identifiers(self, path: Path) -> set[str]:
        if path not in self._tokens:
            body = self._read(path)
            parse_literal_includes(body, source=str(path))
            self._tokens[path] = c_identifiers(body)
        return self._tokens[path]

    def _owned_names(self, owner: str) -> set[str]:
        if owner not in self._owned:
            path = map_path(self._root, owner)
            names: set[str] = set()
            if path.is_file():
                for line in self._read(path).splitlines():
                    name, _, address = line.partition("=")
                    if address.strip():
                        names.add(name.strip())
            self._owned[owner] = names
        return self._owned[owner]

    def consumers(self, target: str, names: set[str]) -> tuple[set[str], list[dict]]:
        """Return all local selectors and explicit unresolved or foreign coverage."""
        matches = defaultdict(set)
        for name in names:
            for location in self._mentions.get(name, ()):
                matches[location].add(name)
        selectors = set()
        findings = []
        for owner, source in sorted(matches.keys() | self._errors.keys()):
            relative = source.relative_to(self._root).as_posix()
            try:
                if (owner, source) in self._errors:
                    raise ValueError(self._errors[owner, source])
                if source not in self._addresses:
                    self._addresses[source] = tuple(
                        collect_lift_metadata(self._read(source))
                    )
                addresses = self._addresses[source]
                if owner != target:
                    unresolved = matches[owner, source] - self._owned_names(owner)
                    if not unresolved:
                        continue
                    findings.append(
                        {
                            "status": "unavailable",
                            "code": "foreign_consumers",
                            "origin": target,
                            "target": owner,
                            "source": relative,
                            "identifiers": sorted(unresolved),
                            "selectors": [
                                f"{owner}@0x{address:08X}"
                                for address in sorted(addresses)
                            ],
                            "message": "possible cross-target consumer requires an explicit target check",
                        }
                    )
                elif addresses:
                    selectors.update(
                        f"{owner}@0x{address:08X}" for address in addresses
                    )
                elif "{" in mask_c_text(self._read(source)):
                    findings.append(
                        {
                            "status": "unavailable",
                            "code": "unresolved_consumer",
                            "source": relative,
                            "message": "referencing translation unit has no authored function identity",
                        }
                    )
            except (OSError, UnicodeError, ValueError) as error:
                findings.append(
                    {
                        "status": "unavailable",
                        "code": "consumer_inputs",
                        "target": owner,
                        "source": relative,
                        "message": str(error),
                    }
                )
        return selectors, findings
