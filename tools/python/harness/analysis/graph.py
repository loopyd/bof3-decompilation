"""Call-graph metrics, SCCs, enrichment, and Pareto dominance for rev-query."""

from __future__ import annotations

from collections import defaultdict
from typing import Any


def function_metrics(connection, target: str | None) -> list[dict[str, Any]]:
    payload = connection.function_metrics_rows(target)
    for row in payload:
        row["reviewed"] = bool(row["reviewed"])
        row["lifted"] = bool(row["lifted"])
    return payload


def sccs(nodes: list[str], edges: dict[str, set[str]]) -> list[list[str]]:
    """Return deterministic SCCs without depending on Python recursion depth."""
    reverse: dict[str, set[str]] = defaultdict(set)
    for caller, callees in edges.items():
        for callee in callees:
            reverse[callee].add(caller)
    visited: set[str] = set()
    order: list[str] = []
    for root in sorted(nodes):
        if root in visited:
            continue
        stack = [(root, False)]
        while stack:
            node, finished = stack.pop()
            if finished:
                order.append(node)
                continue
            if node in visited:
                continue
            visited.add(node)
            stack.append((node, True))
            for callee in sorted(edges.get(node, ()), reverse=True):
                if callee not in visited:
                    stack.append((callee, False))
    assigned: set[str] = set()
    result: list[list[str]] = []
    for root in reversed(order):
        if root in assigned:
            continue
        assigned.add(root)
        component: list[str] = []
        stack = [root]
        while stack:
            node = stack.pop()
            component.append(node)
            for caller in sorted(reverse.get(node, ()), reverse=True):
                if caller not in assigned:
                    assigned.add(caller)
                    stack.append(caller)
        result.append(sorted(component))
    return sorted(result, key=lambda component: component[0])


def enrich_graph(connection, metrics: list[dict[str, Any]]) -> None:
    ids = {row["id"] for row in metrics}
    edges: dict[str, set[str]] = defaultdict(set)
    for caller, callee in connection.call_graph_edges():
        if caller in ids and callee in ids:
            edges[caller].add(callee)
    components = sccs(sorted(ids), edges)
    component_for = {
        member: component_index
        for component_index, component in enumerate(components)
        for member in component
    }
    rows_by_id = {row["id"]: row for row in metrics}
    for component_index, component in enumerate(components):
        outgoing = {
            component_for[callee]
            for member in component
            for callee in edges.get(member, ())
            if component_for[callee] != component_index
        }
        unresolved = sum(rows_by_id[member]["unresolved_calls"] for member in component)
        status = (
            "non_leaf"
            if outgoing
            else ("unresolved_edge" if unresolved else "analyzer_no_edge")
        )
        for member in component:
            row = rows_by_id[member]
            metric_missing = sum(
                row[name] is None
                for name in (
                    "basic_blocks",
                    "cfg_edges",
                    "cyclomatic_complexity",
                    "loops",
                    "stack_frame",
                    "local_count",
                    "argument_count",
                )
            )
            row.update(
                scc_id=component[0],
                scc_members=len(component),
                scc_outgoing=len(outgoing),
                leaf_status=status,
                duplicate_leverage=max(
                    0, row["unlifted_duplicate_members"] - (0 if row["lifted"] else 1)
                ),
                metric_missing=metric_missing,
                confidence_band=("partial" if metric_missing else "analyzer_only"),
                score_version="reverse-priority/v1",
            )


def dominates(left: dict[str, Any], right: dict[str, Any]) -> bool:
    # Every Pareto dimension is emitted in the result; there is no hidden score.
    if left["metric_missing"] or right["metric_missing"]:
        return False
    better = (
        left["unique_callers"] >= right["unique_callers"]
        and left["duplicate_leverage"] >= right["duplicate_leverage"]
        and left["instruction_count"] <= right["instruction_count"]
        and left["cyclomatic_complexity"] <= right["cyclomatic_complexity"]
        and left["unresolved_calls"] <= right["unresolved_calls"]
    )
    strict = any(
        (left[key] > right[key] if maximize else left[key] < right[key])
        for key, maximize in (
            ("unique_callers", True),
            ("duplicate_leverage", True),
            ("instruction_count", False),
            ("cyclomatic_complexity", False),
            ("unresolved_calls", False),
        )
    )
    return better and strict
