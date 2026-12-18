"""Pydantic v2 value objects and output paths for PsyQ analysis."""

from __future__ import annotations

from pathlib import Path

from harness.common.models import HarnessModel, model_config
from harness.common.paths import OUT_ROOT

HEADER_SCHEMA = "bof3.psyq-headers/v2"
CALLS_SCHEMA = "bof3.psyq-calls/v1"
INDEX_SCHEMA = "bof3.psyq-signatures/v1"


class PsyqPaths(HarnessModel):
    """Root-relative output locations owned by PsyQ analysis."""

    model_config = model_config(frozen=True, arbitrary_types_allowed=True)

    root: Path

    @property
    def signature_index(self) -> Path:
        return self.root / OUT_ROOT / "psyq" / "index.json"

    @property
    def calls(self) -> Path:
        return self.root / OUT_ROOT / "psyq" / "calls.json"

    @property
    def proposal(self) -> Path:
        return self.root / OUT_ROOT / "psyq" / "proposal.json"

    def headers(self, version: str) -> Path:
        return self.root / OUT_ROOT / "psyq" / version / "headers.json"


class PsyqHeaderDeclaration(HarnessModel):
    """One exact-name declaration from the Psy-Q header baseline."""

    model_config = model_config(frozen=True)

    name: str
    kind: str
    header: str
    line: int
    declaration: str

    def as_dict(self) -> dict[str, str | int]:
        return self.model_dump()


class PsyqHeaderCatalog(HarnessModel):
    """Validated exact-name header catalog for one PsyQ include tree."""

    model_config = model_config(frozen=True)

    declarations: tuple[PsyqHeaderDeclaration, ...] = ()

    def declarations_by_name(
        self,
    ) -> dict[str, tuple[PsyqHeaderDeclaration, ...]]:
        indexed: dict[str, list[PsyqHeaderDeclaration]] = {}
        for record in self.declarations:
            indexed.setdefault(record.name, []).append(record)
        return {name: tuple(rows) for name, rows in indexed.items()}

    def declaration_for(self, name: str) -> dict[str, str | int] | None:
        return self.declaration_from_index(self.declarations_by_name(), name)

    @staticmethod
    def declaration_from_index(
        indexed: dict[str, tuple[PsyqHeaderDeclaration, ...]], name: str
    ) -> dict[str, str | int] | None:
        records = indexed.get(name, ())
        kinds = {record.kind for record in records}
        return records[0].as_dict() if len(kinds) == 1 and records else None

    def as_payload(self) -> dict[str, object]:
        return {
            "schema": HEADER_SCHEMA,
            "declarations": [record.as_dict() for record in self.declarations],
        }


class PsyqFindMatch(HarnessModel):
    """Validated exact external match from a psyq-find proposal."""

    model_config = model_config(extra="allow")

    target: str
    address: str
    name: str
    confidence: str = ""
    external: bool = False

    @property
    def selector(self) -> str:
        return f"{self.target}@0x{int(self.address, 16):08X}"

    def as_row(self) -> dict[str, object]:
        return self.model_dump(exclude_unset=True)


class PsyqSignatureEntry(HarnessModel):
    """One merged complete-object signature entry."""

    model_config = model_config(frozen=True, arbitrary_types_allowed=True)

    library: str
    object: str
    data: bytes
    mask: bytes
    symbols: tuple[tuple[str, int], ...]
    versions: tuple[str, ...]
    anchor: tuple[int, bytes]
