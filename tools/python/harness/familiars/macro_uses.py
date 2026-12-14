"""Target-qualified lexical relations between indexed macro definitions."""

from __future__ import annotations

from collections import defaultdict
from collections.abc import Iterable


def definition_containers(
    definitions: Iterable[dict], uses: Iterable[dict]
) -> dict[tuple[str, str, int], tuple[str, ...]]:
    """Return all nearest lexical containers, not active expansion bindings."""
    by_source = defaultdict(list)
    for row in definitions:
        by_source[row["owner_target"], row["source_path"]].append(row)
    result = {}
    for use in uses:
        if use["use_context"] != "definition_body":
            continue
        target, path, line = use["target_id"], use["source_path"], use["source_line"]
        key = target, path, line
        if key in result:
            continue
        containers = [
            row
            for owner in (target, "__shared__")
            for row in by_source.get((owner, path), ())
            if row["source_line"] <= line
        ]
        start = max((row["source_line"] for row in containers), default=None)
        result[key] = tuple(
            row["id"] for row in containers if row["source_line"] == start
        )
    return result
