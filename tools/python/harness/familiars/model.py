"""Relationship records shared by the call graph and symbol tree."""

from __future__ import annotations

from harness.common.models import HarnessRecord, dataclass
from typing import Literal

from harness.domain.ids import FunctionId

Status = Literal["confirmed", "unresolved", "ambiguous", "stale"]
Kind = Literal[
    "call", "supplier", "claim", "declaration", "alias", "sibling", "depends-on"
]


@dataclass(frozen=True, slots=True)
class Endpoint(HarnessRecord):
    target: str
    kind: Literal["function", "symbol", "source", "header"]
    name: str
    address: int | None = None
    shipped_target: str | None = None

    @classmethod
    def function(cls, identity: FunctionId) -> Endpoint:
        return cls(
            identity.target.value,
            "function",
            identity.value,
            identity.address,
            identity.target.shipped,
        )


@dataclass(frozen=True, slots=True)
class Evidence(HarnessRecord):
    authority: str
    path: str
    sha256: str
    address: int | None = None


@dataclass(frozen=True, slots=True)
class Relationship(HarnessRecord):
    kind: Kind
    source: Endpoint
    destination: Endpoint | None
    status: Status
    evidence: tuple[Evidence, ...]
    reason: str = ""
    candidates: tuple[Endpoint, ...] = ()
    destination_address: int | None = None

    @property
    def group(self) -> Literal["parent", "sibling", "friend"]:
        if self.kind in {"claim", "supplier"}:
            return "parent"
        return "sibling" if self.kind == "sibling" else "friend"
