"""Target-local symbol map commands."""

from __future__ import annotations

from harness.common.paths import SYMBOL_NAMING_BASELINE_RELATIVE, OUT_ROOT

import argparse
from pathlib import Path

from harness.common.cli import add_root_argument, run_main
from harness.common.logging import emit_text

from ..domain.ids import FUNCTION_ID_FORMAT, FUNCTION_ID_HELP
from ..domain.manifests import load_target_manifests
from ..domain.symbols import (
    format_map,
    load_map,
    load_target_symbols,
    map_path,
    weak_bindings_c,
    write_map,
)
from ..analysis.psyq.cli import (
    _root,
    _targets,
    run_import_psyq,
    run_psyq_report,
)


def run_normalize(args: argparse.Namespace) -> int:
    root = _root(args)
    changed = False
    for target in _targets(root, args.target):
        path = map_path(root, target)
        symbols = load_map(path)
        text = format_map(symbols)
        if path.is_file() and path.read_text(encoding="utf-8") == text:
            emit_text(f"unchanged {path.relative_to(root)}")
            continue
        changed = True
        if args.write:
            write_map(path, symbols)
            emit_text(f"wrote {path.relative_to(root)}")
        else:
            emit_text(f"would write {path.relative_to(root)}")
    return 1 if changed and not args.write else 0


def run_check(args: argparse.Namespace) -> int:
    from harness.naming.map_checks import symbol_findings

    root = _root(args)
    manifests = load_target_manifests(root)
    target = (
        None
        if args.target is None
        else _targets(root, args.target, manifests=manifests)[0]
    )
    errors = symbol_findings(root, target, manifests=manifests)
    if errors:
        raise ValueError("; ".join(errors))
    emit_text("symbol maps: OK")
    return 0


def check_generated_bindings(root: Path, manifests) -> list[str]:
    """Return generated binding paths differing from a fresh regeneration."""
    drift = []
    for target in _targets(root, None, manifests=manifests):
        output = root / OUT_ROOT / "bindings" / target / "symbols.c"
        content = weak_bindings_c(
            load_target_symbols(root, target, manifests=manifests)
        )
        current = output.read_text(encoding="utf-8") if output.is_file() else None
        if current != content:
            drift.append(output.relative_to(root).as_posix())
    return drift


def run_bindings(args: argparse.Namespace) -> int:
    root = _root(args)
    manifests = load_target_manifests(root)
    if args.check:
        drift = check_generated_bindings(root, manifests)
        if drift:
            raise ValueError(
                "generated bindings drifted; regenerate with "
                "'bin/harness source symbols bindings --write': "
                + "; ".join(drift)
            )
        emit_text("symbol bindings: OK")
        return 0
    for target in _targets(root, args.target, manifests=manifests):
        output = root / OUT_ROOT / "bindings" / target / "symbols.c"
        content = weak_bindings_c(
            load_target_symbols(root, target, manifests=manifests)
        )
        if args.write:
            output.parent.mkdir(parents=True, exist_ok=True)
            output.write_text(content, encoding="utf-8")
            emit_text(output.relative_to(root))
        else:
            emit_text(content, end="")
    return 0


def run_baseline(args: argparse.Namespace) -> int:
    from harness.naming.debt import (
        collect_naming_debt,
        load_naming_baseline,
        merge_naming_baseline,
    )

    root = _root(args)
    manifests = load_target_manifests(root)
    debt = collect_naming_debt(root, manifests)
    baseline = load_naming_baseline(root)
    pending = {
        category: sorted(set(rows) - baseline.get(category, set()))
        for category, rows in debt.to_rows().items()
    }
    pending = {category: rows for category, rows in pending.items() if rows}
    if not pending:
        emit_text("naming baseline: up to date")
        return 0
    if not args.write:
        for category, rows in sorted(pending.items()):
            for row in rows:
                emit_text(f"would record ({category}): {row}")
        return 1
    added = merge_naming_baseline(root, debt)
    for category, rows in sorted(added.items()):
        for row in rows:
            emit_text(f"recorded ({category}): {row}")
    emit_text(f"wrote {SYMBOL_NAMING_BASELINE_RELATIVE}")
    return 0


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(prog="bin/harness source symbols")
    add_root_argument(parser)
    sub = parser.add_subparsers(dest="command", required=True)
    normalize = sub.add_parser("normalize", help="format target map files")
    normalize.add_argument("target", nargs="?")
    normalize.add_argument("--write", action="store_true")
    normalize.set_defaults(handler=run_normalize)
    check = sub.add_parser("check", help="validate target map(s)")
    check.add_argument("target", nargs="?")
    check.set_defaults(handler=run_check)
    baseline = sub.add_parser(
        "baseline",
        help="record current raw-spelling naming debt in the baseline",
    )
    baseline.add_argument("--write", action="store_true")
    baseline.set_defaults(handler=run_baseline)
    bindings = sub.add_parser("bindings", help="generate target weak bindings")
    bindings.add_argument("target", nargs="?")
    bindings.add_argument("--write", action="store_true")
    bindings.add_argument(
        "--check",
        action="store_true",
        help="fail when on-disk bindings drift from a fresh regeneration",
    )
    bindings.set_defaults(handler=run_bindings)
    psyq_report = sub.add_parser(
        "psyq-report",
        help="report which SDK symbols each target's game code references",
    )
    psyq_report.add_argument("target", nargs="?")
    psyq_report.set_defaults(handler=run_psyq_report)
    import_psyq = sub.add_parser(
        "import-psyq", help="apply reviewed exact PsyQ provenance to target maps"
    )
    import_psyq.add_argument("proposal", type=Path)
    import_psyq.add_argument(
        "selectors", nargs="*", metavar=FUNCTION_ID_FORMAT, help=FUNCTION_ID_HELP
    )
    import_psyq.add_argument("--all-qualified", action="store_true")
    import_psyq.add_argument("--write", action="store_true")
    import_psyq.set_defaults(handler=run_import_psyq)
    return parser


def main(argv: list[str] | None = None) -> int:
    return run_main(build_parser, argv)


if __name__ == "__main__":
    raise SystemExit(main())
