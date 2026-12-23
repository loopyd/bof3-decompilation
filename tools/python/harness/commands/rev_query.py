"""Query the generated cross-target reverse index."""

from __future__ import annotations

import argparse
from dataclasses import asdict
from typing import Any

from harness.analysis.index import connect, connect_status
from harness.analysis.refresh import connect_fresh
from harness.analysis.mission import mission_brief, mission_briefs
from harness.analysis.priority import RANK_FIELDS, priority_rows
from harness.analysis.rev_queries import (
    analyzer_candidates_payload,
    calls_payload,
    describe_payload,
    duplicates_payload,
    known_target,
    owners_payload,
    status_payload,
    symbols_payload,
    variables_payload,
    xrefs_payload,
)
from harness.common.cli import (
    add_root_argument,
    resolved_root,
    run_main,
)
from harness.domain.ids import (
    FUNCTION_ID_FORMAT,
    FUNCTION_ID_HELP,
    normalize_target_id,
    parse_function_id,
)
from harness.domain.manifests import load_target_manifests
from harness.familiars.calls import call_graph
from harness.familiars.symbols import symbol_batch, symbol_tree
from harness.common.logging import emit_json, emit_text
from harness.macros.cli import add_query_commands as add_macro_queries
from harness.common.output import add_detail_argument, resolve_detail
from harness.types.cli import add_query_commands as add_type_queries


def _project_rows(
    payload: list[dict[str, Any]], *, command: str, detail: str
) -> list[dict[str, Any]]:
    if detail == "full":
        return payload
    fields = RANK_FIELDS[detail].get(command, RANK_FIELDS[detail]["default"])
    return [{key: row[key] for key in fields if key in row} for row in payload]


def _print(
    payload: list[dict[str, object]], as_json: bool, *, labeled: bool = False
) -> None:
    if as_json:
        emit_json(payload, indent=2)
        return
    for row in payload:
        if labeled:
            emit_text(" ".join(f"{key}={value}" for key, value in row.items()))
        else:
            emit_text("\t".join(str(value) for value in row.values()))


def run_query(args: argparse.Namespace) -> int:
    if args.command == "byte-windows":
        from harness.analysis.windows import byte_windows

        if args.allow_stale:
            raise ValueError("byte-windows requires live evidence")
        emit_json(
            byte_windows(
                resolved_root(args),
                args.selectors,
                width=args.width,
                signed=args.signed,
                byte_order=args.byte_order,
                stride=args.stride,
                count=args.count,
                limit=args.limit,
                cursor=args.cursor,
            )
        )
        return 0
    if args.command == "symbol-batch":
        if args.allow_stale:
            raise ValueError("symbol-batch requires live evidence")
        result = symbol_batch(
            resolved_root(args), args.selectors, limit=args.limit, offset=args.offset
        )
        emit_json(result)
        return 2 if any("error" in row for row in result["members"]) else 0
    if args.command == "status":
        connection = connect_fresh(resolved_root(args), opener=connect_status)
        try:
            payload = status_payload(connection)
            _print(payload, args.json)
        finally:
            connection.close()
        return 0
    if args.command in {"call-graph", "symbol-tree"}:
        root = resolved_root(args)
        edges = (
            call_graph(root, args.function, context=args.context)
            if args.command == "call-graph"
            else symbol_tree(root, args.function)
        )
        selected = edges[: args.limit] if args.limit else edges
        result = {
            "scope": args.command,
            "selector": str(parse_function_id(args.function)),
            "load_context": getattr(args, "context", None),
            "total": len(edges),
            "omitted": len(edges) - len(selected),
            "relationships": [
                {**asdict(edge), "group": edge.group} for edge in selected
            ],
        }
        if args.json:
            emit_json(result, indent=2)
        else:
            emit_text(
                f"{result['selector']}: {len(edges)} relationships, {result['omitted']} omitted"
            )
            for edge in selected:
                destination = edge.destination.name if edge.destination else edge.reason
                emit_text(
                    f"{edge.group} {edge.kind} {edge.status}: {edge.source.name} -> {destination}"
                )
        return 0
    if not getattr(args, "query_requires_index", True):
        payload = args.query_handler(args, None)
        _print(payload, args.json, labeled=getattr(args, "query_labeled", False))
        return 0
    root = resolved_root(args)
    if getattr(args, "allow_stale", False):
        connection = connect(root, allow_stale=True)
    else:
        connection = connect_fresh(root, opener=connect)
    try:
        if getattr(args, "target", None):
            args.target = normalize_target_id(args.target).value
            if not known_target(connection, args.target):
                raise ValueError(f"unknown target: {args.target}")
        limit = args.limit
        if getattr(args, "query_handler", None) is not None:
            payload = args.query_handler(args, connection)
        elif args.command == "describe":
            function = parse_function_id(args.function)
            root = resolved_root(args)
            manifests = load_target_manifests(root)
            payload = describe_payload(
                connection,
                function,
                root=root,
                manifests=manifests,
                limit=limit,
            )
        elif args.command == "symbols":
            payload = symbols_payload(
                connection, getattr(args, "pattern", None), limit=limit
            )
        elif args.command == "xrefs":
            function = parse_function_id(args.function)
            payload = xrefs_payload(connection, function, limit=limit)
        elif args.command == "owners":
            function = parse_function_id(args.function)
            payload = owners_payload(connection, function, limit=limit)
        elif args.command == "duplicates":
            payload = duplicates_payload(
                connection,
                target=args.target,
                function=getattr(args, "function", None),
                unlifted=getattr(args, "unlifted", False),
                include_trivial=getattr(args, "include_trivial", False),
            )
            payload = payload[:limit] if limit else payload
        elif args.command == "analyzer-candidates":
            payload = analyzer_candidates_payload(
                connection,
                target=args.target,
                function=getattr(args, "function", None),
                unlifted=getattr(args, "unlifted", False),
            )
            payload = payload[:limit] if limit else payload
        elif args.command in {"metrics", "hotspots", "leafs", "quick-wins", "pareto"}:
            payload = priority_rows(
                connection,
                target=getattr(args, "target", None),
                command=args.command,
                limit=args.limit,
                exclusions=getattr(args, "exclusions", False),
                include_trivial=getattr(args, "include_trivial", False),
                unlifted=getattr(args, "unlifted", False),
                function=getattr(args, "function", None),
                root=resolved_root(args),
            )
        elif args.command == "calls":
            function_id = str(parse_function_id(args.function))
            payload = calls_payload(connection, function_id, limit=limit)
        elif args.command == "variables":
            payload = variables_payload(
                connection, getattr(args, "pattern", None), limit=limit
            )
        else:  # status
            payload = status_payload(connection)
        detail = "full"
        ranked = args.command in {
            "metrics",
            "hotspots",
            "leafs",
            "quick-wins",
            "pareto",
            "duplicates",
            "analyzer-candidates",
        }
        if ranked:
            detail = (
                "full"
                if getattr(args, "exclusions", False)
                else resolve_detail(requested=args.detail, json_output=args.json)
            )
            payload = _project_rows(payload, command=args.command, detail=detail)
        _print(
            payload,
            args.json,
            labeled=getattr(args, "query_labeled", False)
            or ranked
            and detail != "full",
        )
    finally:
        connection.close()
    return 0


def _print_mission(brief: dict[str, Any]) -> None:
    metrics = brief["metrics"]
    risk = brief["risk"]
    emit_text(f"mission {brief['function']} (space={brief['psyq_space']})")
    emit_text(
        f"  source: {brief['source']} "
        f"(exists={brief['source_exists']}, lifted={brief['lifted']})"
    )
    emit_text(f"  splat asm: {brief['splat_asm']} (exists={brief['splat_asm_exists']})")
    emit_text(
        f"  insn={metrics['instruction_count']} cc={metrics['cyclomatic_complexity']} "
        f"loops={metrics['loops']} bb={metrics['basic_blocks']} "
        f"callers={metrics['unique_callers']} callees={metrics['unique_callees']} "
        f"leaf={metrics['leaf_status']} dup_leverage={metrics['duplicate_leverage']}"
    )
    emit_text(
        f"  risk: unresolved_calls={risk['unresolved_calls']} "
        f"metric_missing={risk['metric_missing']} confidence={risk['confidence_band']}"
    )
    if brief["sdk_callees"]:
        names = ", ".join(f"{c['name']}@{c['address']}" for c in brief["sdk_callees"])
        emit_text(f"  SDK callees: {names}")
    if brief["sdk_unresolved"]:
        names = ", ".join(
            f"{c['name']}@{c['address']}" for c in brief["sdk_unresolved"]
        )
        emit_text(f"  SDK unresolved: {names}")
    if brief["callers"]:
        emit_text(
            f"  callers ({len(brief['callers'])}): "
            + ", ".join(str(c["caller"]) for c in brief["callers"][:12])
        )
    if brief["callees"]:
        emit_text(
            f"  callees ({len(brief['callees'])}): "
            + ", ".join(str(c["callee"]) for c in brief["callees"][:12])
        )
    if brief["duplicate_group"]:
        emit_text(
            f"  duplicate group ({len(brief['duplicate_group'])}): "
            + ", ".join(brief["duplicate_group"])
        )


def run_mission(args: argparse.Namespace) -> int:
    """Compose and print one function's mission brief."""
    if args.command == "mission-batch":
        members = mission_briefs(resolved_root(args), args.selectors)
        emit_json({"schema": "bof3.mission-batch/v1", "members": members})
        return 2 if any("error" in row for row in members) else 0
    brief = mission_brief(resolved_root(args), args.function)
    if args.json:
        emit_json(brief, indent=2)
    else:
        _print_mission(brief)
    return 0


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(prog="bin/harness analysis query")
    add_root_argument(parser)
    parser.add_argument("--json", action="store_true")
    parser.add_argument(
        "--allow-stale",
        action="store_true",
        help="use the cached index without revalidating target snapshots (ranking only)",
    )

    def nonnegative(value: str) -> int:
        parsed = int(value)
        if parsed < 0:
            raise argparse.ArgumentTypeError("must be nonnegative")
        return parsed

    parser.add_argument(
        "--limit", type=nonnegative, default=20, help="maximum rows; 0 means all"
    )
    sub = parser.add_subparsers(dest="command", required=True)
    describe = sub.add_parser(
        "describe",
        help="describe target-qualified payload, Splat, symbol, and references",
    )
    describe.add_argument("function", metavar=FUNCTION_ID_FORMAT, help=FUNCTION_ID_HELP)
    windows = sub.add_parser("byte-windows", help="read typed original target bytes")
    windows.add_argument("selectors", nargs="+")
    windows.add_argument("--width", type=int, choices=(1, 2, 4), default=1)
    windows.add_argument("--signed", action="store_true")
    windows.add_argument("--byte-order", choices=("little", "big"), default="little")
    windows.add_argument("--stride", type=int)
    windows.add_argument("--count", type=int, default=1)
    windows.add_argument("--cursor")
    batch = sub.add_parser(
        "symbol-batch", help="group live map, ownership and consumer evidence"
    )
    batch.add_argument("selectors", nargs="+")
    batch.add_argument("--offset", type=nonnegative, default=0)
    symbols = sub.add_parser("symbols", help="find canonical target-local symbols")
    symbols.add_argument("pattern", nargs="?")
    xrefs = sub.add_parser(
        "xrefs", help="find target-local indexed references to an address"
    )
    xrefs.add_argument("function", metavar=FUNCTION_ID_FORMAT, help=FUNCTION_ID_HELP)
    owners = sub.add_parser(
        "owners",
        help="find other indexed images with function bytes covering an address",
    )
    owners.add_argument("function", metavar=FUNCTION_ID_FORMAT, help=FUNCTION_ID_HELP)
    calls = sub.add_parser("calls", help="show calls to or from a function selector")
    calls.add_argument("function", metavar=FUNCTION_ID_FORMAT, help=FUNCTION_ID_HELP)
    for name, description in (
        ("call-graph", "show reviewed outgoing calls and unresolved destinations"),
        ("symbol-tree", "show reviewed symbol, source and header relationships"),
    ):
        relation = sub.add_parser(name, help=description)
        relation.add_argument(
            "function", metavar=FUNCTION_ID_FORMAT, help=FUNCTION_ID_HELP
        )
        if name == "call-graph":
            relation.add_argument("--context", help="exact reviewed game-load context")
    variables = sub.add_parser("variables", help="list mapped data symbols")
    variables.add_argument("pattern", nargs="?")
    add_type_queries(sub)
    add_macro_queries(sub)
    ranked = (
        ("metrics", "show raw and derived function metrics"),
        ("quick-wins", "rank low-effort, high-leverage candidates"),
        ("hotspots", "rank high-impact functions"),
        ("leafs", "show SCC-aware leaf candidates"),
        ("pareto", "show nondominated effort/value candidates"),
        ("duplicates", "show exact duplicate groups"),
        (
            "analyzer-candidates",
            "show unconfirmed analyzer-equality candidate groups",
        ),
    )
    for name, help_text in ranked:
        command = sub.add_parser(name, help=help_text)
        command.add_argument("--json", action="store_true", default=argparse.SUPPRESS)
        command.add_argument("--limit", type=nonnegative, default=argparse.SUPPRESS)
        add_detail_argument(command)
        command.add_argument("--target")
        if name not in {"duplicates", "analyzer-candidates"}:
            command.add_argument(
                "--exclusions",
                action="store_true",
                help="show candidate rows rejected by canonical-code checks",
            )
        command.add_argument("--unlifted", action="store_true")
        command.add_argument(
            "--include-trivial",
            action="store_true",
            help="include classified return-only stubs",
        )
        if name in {"metrics", "duplicates", "analyzer-candidates"}:
            command.add_argument("function", nargs="?")
    sub.add_parser("status", help="show index coverage")
    for command in sub.choices.values():
        command.set_defaults(handler=run_query)
    missions = sub.add_parser(
        "mission-batch", help="compose up to 64 same-target mission briefs"
    )
    missions.add_argument("selectors", nargs="+")
    missions.set_defaults(handler=run_mission)
    mission = sub.add_parser("mission", help="compose a single-function lifting brief")
    mission.add_argument("function", metavar=FUNCTION_ID_FORMAT, help=FUNCTION_ID_HELP)
    mission.add_argument("--json", action="store_true", default=argparse.SUPPRESS)
    mission.set_defaults(handler=run_mission)
    return parser


def main(argv: list[str] | None = None) -> int:
    return run_main(build_parser, argv)


if __name__ == "__main__":
    raise SystemExit(main())
