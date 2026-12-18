"""Conservative current source consumers of explicitly selected identifiers."""

from __future__ import annotations

from harness.common.paths import TARGETS_ROOT, TARGET_SYMBOLS_NAME

from collections.abc import Callable
from pathlib import Path

from harness.common.lexicon import c_identifiers, mask_c_text
from harness.domain.claims import manifest_source_paths
from harness.domain.functions import collect_lift_metadata
from harness.domain.includes import local_include_files, parse_literal_includes
from harness.domain.manifests import TargetManifest, load_target_manifests


class SourceScan:
    """One repository pass over claimed sources, shared by separate checks.

    A whole-repository sweep reads and tokenizes every lifted source once per
    target, so a batch hands one scan to all of its targets.
    """

    def __init__(
        self, root: Path, *, read_source: Callable[[Path], str] | None = None
    ) -> None:
        self._root = root
        self._read_source = read_source
        self._tokens: dict[Path, set[str]] = {}
        self._owned: dict[str, set[str]] = {}

    def text(self, path: Path) -> str:
        return (
            self._read_source(path)
            if self._read_source is not None
            else path.read_text(encoding="utf-8")
        )

    def tokens(self, path: Path) -> set[str]:
        """Tokenize one source once; a malformed literal include still fails here."""
        if path not in self._tokens:
            body = self.text(path)
            parse_literal_includes(body, source=str(path))
            self._tokens[path] = c_identifiers(body)
        return self._tokens[path]

    def owned_names(self, owner: str) -> set[str]:
        """Names the target defines itself; its own definitions are not consumers."""
        if owner not in self._owned:
            path = self._root / TARGETS_ROOT / owner / TARGET_SYMBOLS_NAME
            names_here: set[str] = set()
            if path.is_file():
                for line in self.text(path).splitlines():
                    name, _, address = line.partition("=")
                    if address.strip():
                        names_here.add(name.strip())
            self._owned[owner] = names_here
        return self._owned[owner]


def identifier_consumers(
    root: Path,
    target: str,
    names: set[str],
    *,
    include_dependencies: bool = False,
    manifests: dict[str, TargetManifest] | None = None,
    scan: SourceScan | None = None,
) -> tuple[set[str], list[dict]]:
    """Return local selectors and explicit foreign/unresolved coverage findings.

    When requested, header mentions include every translation unit that includes
    that header. References are leads; no cross-target ownership is inferred.
    """
    selectors: set[str] = set()
    findings: list[dict] = []
    current = SourceScan(root) if scan is None else scan

    for owner, manifest in sorted(
        (load_target_manifests(root) if manifests is None else manifests).items()
    ):
        for source in manifest_source_paths(root, manifest):
            if source.suffix != ".c":
                continue
            try:
                source_names = current.tokens(source)
                dependencies = (
                    local_include_files(
                        root,
                        [source],
                        include_angle=True,
                        strict=True,
                        require_literal=True,
                        read_source=current.text,
                    )
                    if include_dependencies
                    else []
                )
                matched = names & source_names
                for path in dependencies:
                    matched.update(names & current.tokens(path))
                if not matched:
                    continue
                body = current.text(source)
                addresses = collect_lift_metadata(body)
                if owner != target:
                    # A duplicated function carries the same name in several
                    # targets; where the other target defines that name itself,
                    # the mention is its own definition rather than our consumer.
                    if matched and matched <= current.owned_names(owner):
                        continue
                    findings.append(
                        {
                            "status": "unavailable",
                            "code": "foreign_consumers",
                            "target": owner,
                            "source": source.relative_to(root).as_posix(),
                            "message": "possible cross-target consumer requires an explicit target check",
                        }
                    )
                elif not addresses and "{" not in mask_c_text(body):
                    continue
                elif not addresses:
                    findings.append(
                        {
                            "status": "unavailable",
                            "code": "unresolved_consumer",
                            "source": source.relative_to(root).as_posix(),
                            "message": "referencing translation unit has no authored function identity",
                        }
                    )
                else:
                    selectors.update(
                        f"{owner}@0x{address:08X}" for address in addresses
                    )
            except (OSError, UnicodeError, ValueError) as error:
                findings.append(
                    {
                        "status": "unavailable",
                        "code": "consumer_inputs",
                        "target": owner,
                        "source": source.relative_to(root).as_posix(),
                        "message": str(error),
                    }
                )
    return selectors, findings
