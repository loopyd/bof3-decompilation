"""PsyQ SDK map operations: provenance import, bindings, and reference reports."""

from __future__ import annotations

import json
from pathlib import Path
import re
from typing import Any

from harness.domain.ids import FUNCTION_ID_FORMAT, normalize_target_id
from harness.domain.manifests import load_target_manifests
from harness.domain.sdk_map import (
    SdkSymbol,
    load_sdk_map,
    project_symbols,
    sdk_map_path,
    write_sdk_map,
)
from harness.domain.symbols import MapSymbol, weak_bindings_c

from .models import PsyqFindMatch


class PsyqBindings:
    """Owns PsyQ SDK-map import, binding generation, and reference reporting."""

    def __init__(self, root: Path, manifests: dict[str, Any] | None = None) -> None:
        self.root = root
        self.manifests = (
            manifests if manifests is not None else load_target_manifests(root)
        )

    @staticmethod
    def parse_find(path: Path) -> list[dict[str, object]]:
        """Return exact external matches from one psyq-find proposal."""

        payload = json.loads(path.read_text(encoding="utf-8"))
        if (
            not isinstance(payload, dict)
            or payload.get("schema") != "bof3.psyq-find/v1"
        ):
            raise ValueError(f"not a psyq-find proposal: {path}")
        rows = payload.get("matches")
        if not isinstance(rows, list):
            raise ValueError(f"invalid psyq-find matches: {path}")
        valid: list[dict[str, object]] = []
        for row in rows:
            if not isinstance(row, dict):
                raise ValueError(f"invalid psyq-find match: {path}")
            if not all(
                isinstance(row.get(key), str) for key in ("target", "address", "name")
            ):
                raise ValueError(f"invalid psyq-find match: {path}")
            match = PsyqFindMatch.model_validate(row)
            if match.confidence == "exact" and match.external is True:
                valid.append(match.as_row())
        return valid

    @staticmethod
    def _selector(row: dict[str, object]) -> str:
        return f"{row['target']}@0x{int(str(row['address']), 16):08X}"

    @classmethod
    def select_import_rows(
        cls,
        rows: list[dict[str, object]],
        selectors: set[str],
        all_qualified: bool,
    ) -> list[dict[str, object]]:
        """Filter proposal rows to requested selectors or --all-qualified."""

        if all_qualified and selectors:
            raise ValueError(
                f"--all-qualified cannot be combined with {FUNCTION_ID_FORMAT}"
            )
        if not all_qualified and not selectors:
            raise ValueError(
                f"select at least one {FUNCTION_ID_FORMAT} or pass --all-qualified"
            )
        selected = (
            rows
            if all_qualified
            else [row for row in rows if cls._selector(row) in selectors]
        )
        found = {cls._selector(row) for row in selected}
        missing = sorted(selectors - found)
        if missing:
            raise ValueError(f"proposal has no exact PsyQ match for: {missing[0]}")
        return selected

    def prepare_import(
        self, proposal: Path, selectors: set[str], all_qualified: bool
    ) -> list[dict[str, object]]:
        return self.select_import_rows(
            self.parse_find(proposal), selectors, all_qualified
        )

    def apply_provenance(
        self, selected: list[dict[str, object]], *, write: bool
    ) -> tuple[bool, list[str]]:
        """Apply reviewed exact PsyQ provenance to the combined SDK map."""

        path = sdk_map_path(self.root)
        existing = load_sdk_map(path) if path.is_file() else []
        by_location = {(symbol.target, symbol.address): symbol for symbol in existing}
        by_name_target = {(symbol.name, symbol.target): symbol for symbol in existing}
        added: list[SdkSymbol] = []
        changed = False
        for row in selected:
            target = normalize_target_id(str(row["target"])).value
            if target not in self.manifests:
                raise ValueError(f"proposal names an unknown target: {target}")
            address = int(str(row["address"]), 16)
            name = str(row["name"])
            current = by_location.get((target, address))
            same_name = by_name_target.get((name, target))
            if same_name is not None and same_name.address != address:
                raise ValueError(
                    f"{target}: PsyQ name already belongs to "
                    f"0x{same_name.address:08X}: {name}"
                )
            if current is not None and current.name == name:
                continue
            if current is not None and not MapSymbol(address, current.name).is_raw:
                raise ValueError(
                    f"{target}: address 0x{address:08X} already has semantic name "
                    f"{current.name}"
                )
            if current is not None:
                existing = [
                    symbol
                    for symbol in existing
                    if (symbol.target, symbol.address) != (target, address)
                ]
            added.append(SdkSymbol(name, target, address))
            by_location[(target, address)] = SdkSymbol(name, target, address)
            by_name_target[(name, target)] = SdkSymbol(name, target, address)
            changed = True
        if not changed:
            return False, [f"unchanged {path.relative_to(self.root)}"]
        if write:
            write_sdk_map(path, existing + added)
            return True, [f"wrote {path.relative_to(self.root)}"]
        return True, [f"would write {path.relative_to(self.root)}"]

    def weak_bindings(self, manifest: Any) -> str:
        """Render one target's claimed PsyQ weak-binding source from the SDK map."""

        content = weak_bindings_c(
            project_symbols(
                load_sdk_map(sdk_map_path(self.root)),
                target=manifest.id.value,
                space=manifest.psyq_space,
                manifests=self.manifests,
            )
        )
        if not manifest.psyq_source:
            raise ValueError(
                f"target {manifest.id.value} must declare psyq_source in its manifest"
            )
        return content

    def references(self, target: str) -> tuple[str, list[MapSymbol], int]:
        """Return (psyq space, sorted referenced SDK symbols, total) for one target."""

        manifest = self.manifests[target]
        space = manifest.psyq_space
        sdk = project_symbols(
            load_sdk_map(sdk_map_path(self.root)),
            target=target,
            space=space,
            manifests=self.manifests,
        )
        source_dir = self.root / manifest.source_dir
        from harness.domain.claims import (
            collect_manifest_source_addresses,
            manifest_header_paths,
        )

        haystack_paths = {
            source
            for source, _ in collect_manifest_source_addresses(self.root, manifest)
        }
        haystack_paths.update(
            path
            for path in manifest_header_paths(self.root, manifest)
            if path.name == "internal.h"
        )
        public_dir = source_dir / "public"
        if public_dir.is_dir():
            haystack_paths.update(sorted(public_dir.glob("*.h")))
        haystacks = sorted(haystack_paths)
        text = "".join(path.read_text(encoding="utf-8") for path in haystacks)
        referenced = sorted(
            (
                symbol
                for symbol in sdk
                if re.search(rf"\b{re.escape(symbol.canonical_name)}\b", text)
            ),
            key=lambda symbol: symbol.address,
        )
        return space, referenced, len(sdk)
