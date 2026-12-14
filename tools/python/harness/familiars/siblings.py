"""Reviewed sibling leads based on complete original instruction shape."""

from __future__ import annotations

from pathlib import Path

from harness.domain.claims import manifest_source_paths
from harness.domain.ids import parse_function_id

from .model import Endpoint, Relationship
from .resolution import read_facts
from .shape import same_shape


def source_parents(root: Path, manifest) -> frozenset[Path]:
    """A shared source parent permits comparison but does not prove kinship."""
    return frozenset(path.parent for path in manifest_source_paths(root, manifest))


def sibling_relationship(root: Path, left: str, right: str) -> Relationship:
    """Compare explicit peers, retaining the semantic review limitation."""
    a, b = parse_function_id(left), parse_function_id(right)
    if a.value == b.value:
        raise ValueError("a function is not its own sibling")
    with read_facts(root) as facts:
        first, second = facts.image(a.target.value), facts.image(b.target.value)
        src, dst = (
            Endpoint.function(first.function(a.address)),
            Endpoint.function(second.function(b.address)),
        )
        x, y = first.body(a.address), second.body(b.address)
        proof = tuple(dict.fromkeys(first.evidence + second.evidence))
        if a.target.value != b.target.value and source_parents(
            facts.root, facts.manifests[a.target.value]
        ).isdisjoint(source_parents(facts.root, facts.manifests[b.target.value])):
            return Relationship(
                "sibling",
                src,
                None,
                "unresolved",
                proof,
                "no shared source parent",
                (dst,),
            )
        if x is None or y is None or not same_shape(x, y):
            return Relationship(
                "sibling",
                src,
                None,
                "unresolved",
                proof,
                "no equal complete reviewed instruction shape",
                (dst,),
            )
        return Relationship(
            "sibling",
            src,
            dst,
            "confirmed",
            proof,
            "reviewed instruction-shape sibling only; semantic equivalence is not established",
        )
