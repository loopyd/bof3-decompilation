"""Resolve command selectors in input order with one source scan per target."""

from __future__ import annotations

from collections import defaultdict
from collections.abc import Sequence
from pathlib import Path

from harness.common.io import repo_layout
from harness.domain.ids import FunctionId, parse_function_id
from harness.domain.manifests import TargetManifest, load_target_manifests
from harness.domain.registry import resolve_target_functions

Selection = tuple[FunctionId, TargetManifest, Path | None]


def resolve_function_selector(value: str) -> Selection:
    return resolve_function_selectors([value])[0]


def resolve_function_selectors(values: Sequence[str]) -> list[Selection]:
    if not values:
        return []
    functions = [parse_function_id(value) for value in values]
    grouped = defaultdict(dict)
    for function in functions:
        grouped[function.target.value][function] = None
    root = repo_layout().root
    manifests = load_target_manifests(root) if len(values) > 1 else None
    resolved = {}
    for members in grouped.values():
        for row in resolve_target_functions(root, tuple(members), manifests=manifests):
            resolved[row.id] = (row.id, row.manifest, row.source)
    return [resolved[function] for function in functions]
