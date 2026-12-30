"""Target-local symbol map commands."""

from __future__ import annotations

from harness.common.paths import SYMBOL_NAMING_BASELINE_RELATIVE, OUT_ROOT

import argparse
import re
from pathlib import Path

from harness.common.cli import add_root_argument, run_main
from harness.common.logging import emit_json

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


def _normalize_rewrite_events(before: str, after: str) -> list[str]:
    """Name the symbol rows a normalize rewrite changed.

    The gate's normalize stage rewrites a target's symbols.txt into canonical
    order; emitting the changed rows lets the owning lane re-validate its
    bindings against the canonical map instead of discovering a silent rewrite
    at link time.
    """

    def rows(text: str) -> dict[str, str]:
        found: dict[str, str] = {}
        for line in text.splitlines():
            stripped = line.strip()
            if not stripped or stripped.startswith(("#", "//")):
                continue
            match = re.match(r"([A-Za-z_]\w*)\s*=", stripped)
            if match:
                found[match.group(1)] = stripped
        return found

    before_rows, after_rows = rows(before), rows(after)
    events: list[str] = []
    for name in sorted(set(before_rows) | set(after_rows)):
        old, new = before_rows.get(name), after_rows.get(name)
        if old is None:
            events.append(f"+ {new}")
        elif new is None:
            events.append(f"- {name} ({old})")
        elif old != new:
            events.append(f"~ {name}: {old} -> {new}")
    if not events:
        before_seq = [line.strip() for line in before.splitlines() if line.strip()]
        after_seq = [line.strip() for line in after.splitlines() if line.strip()]
        if before_seq != after_seq:
            events.append(
                f"~ reordered {len(after_seq)} rows into canonical order (content unchanged)"
            )
    return events


def run_normalize(args: argparse.Namespace) -> int:
    root = _root(args)
    changed = False
    rows = []
    for target in _targets(root, args.target):
        path = map_path(root, target)
        symbols = load_map(path)
        text = format_map(symbols)
        before = path.read_text(encoding="utf-8") if path.is_file() else ""
        relative = path.relative_to(root).as_posix()
        rewrites = _normalize_rewrite_events(before, text)
        if path.is_file() and before == text:
            rows.append({"target": target, "path": relative, "state": "unchanged"})
            continue
        changed = True
        if args.write:
            write_map(path, symbols)
            state = "wrote"
        else:
            state = "would-write"
        rows.append(
            {
                "target": target,
                "path": relative,
                "state": state,
                "rewrites": [
                    f"normalize rewrite [{target}]: {event}" for event in rewrites
                ],
            }
        )
    emit_json({"schema": "harness.symbol-normalize/v1", "targets": rows})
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
    emit_json({"status": "ok"})
    return 0


def run_preflight(args: argparse.Namespace) -> int:
    """Report external references in candidate sources that lack a symbol binding.

    Compiles each candidate source and reads its undefined symbols with the
    toolchain nm - the same signal the link stage uses - then reports those the
    composed target bindings do not resolve, so a lane binds the missing rows
    before treating a link failure as a matching problem. Advisory by design:
    the lift gate's link stage remains the authoritative check.
    """
    import subprocess
    from harness.common.io import repo_layout
    from harness.domain.symbols import load_target_bindings, resolve_address_symbol
    from harness.domain.claims import manifest_source_paths
    from harness.match._asm_resolve import object_path_for_source
    from harness.build.compilation import compile_object

    root = _root(args)
    layout = repo_layout(root)
    manifests = load_target_manifests(root)
    nm = layout.psyqo_toolchain_root / "bin" / "mipsel-none-elf-nm"
    if args.source:
        source_path = (root / args.source).resolve()
        if not source_path.is_file():
            raise ValueError(f"--source not found: {args.source}")
        target = _targets(root, args.target, manifests=manifests)[0]
        targets = [(target, [source_path])]
    else:
        targets = []
        for target in _targets(root, args.target, manifests=manifests):
            manifest = manifests[target]
            sources = [
                p.resolve()
                for p in manifest_source_paths(root, manifest)
                if p.suffix == ".c" and p.is_file()
            ]
            targets.append((target, sources))
    findings: list[dict] = []
    compiled = 0
    for target, sources in targets:
        bindings = load_target_bindings(root, manifests[target])
        for source in sources:
            object_path = object_path_for_source(layout, source)
            try:
                compile_object(root, source, object_path)
            except (RuntimeError, ValueError) as exc:
                findings.append(
                    {
                        "target": target,
                        "source": str(source),
                        "symbol": None,
                        "compile_error": str(exc)[:200],
                    }
                )
                continue
            compiled += 1
            result = subprocess.run(
                [str(nm), "-u", str(object_path)],
                capture_output=True,
                text=True,
                check=False,
            )
            for line in result.stdout.splitlines():
                fields = line.split()
                if len(fields) == 2 and fields[0] == "U":
                    name = fields[1]
                    if name not in bindings and resolve_address_symbol(name) is None:
                        findings.append(
                            {
                                "target": target,
                                "source": str(source),
                                "symbol": name,
                                "compile_error": None,
                            }
                        )
    unbound = [item for item in findings if item["symbol"]]
    errors = [item for item in findings if not item["symbol"]]
    emit_json(
        {
            "schema": "harness.symbol-preflight/v1",
            "compiled": compiled,
            "bound": not unbound,
            "unbound": unbound,
            "compile_errors": errors,
        }
    )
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
                "'bin/harness source symbols bindings --write': " + "; ".join(drift)
            )
        emit_json({"status": "ok"})
        return 0
    for target in _targets(root, args.target, manifests=manifests):
        output = root / OUT_ROOT / "bindings" / target / "symbols.c"
        content = weak_bindings_c(
            load_target_symbols(root, target, manifests=manifests)
        )
        if args.write:
            output.parent.mkdir(parents=True, exist_ok=True)
            output.write_text(content, encoding="utf-8")
            emit_json({"output": output.relative_to(root).as_posix()})
        else:
            emit_json(dict(bindings=content.splitlines()))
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
        emit_json({"status": "up-to-date"})
        return 0
    if not args.write:
        emit_json(
            {
                "status": "pending",
                "pending": {
                    category: rows for category, rows in sorted(pending.items())
                },
            }
        )
        return 1
    added = merge_naming_baseline(root, debt)
    emit_json(
        {
            "status": "recorded",
            "recorded": {category: rows for category, rows in sorted(added.items())},
            "path": SYMBOL_NAMING_BASELINE_RELATIVE,
        }
    )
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
    preflight = sub.add_parser(
        "preflight",
        help="report unbound external references in candidate sources before authoring",
    )
    preflight.add_argument("target", nargs="?")
    preflight.add_argument(
        "--source",
        help="check this one candidate source against the target's bindings instead of the manifest sources",
    )
    preflight.set_defaults(handler=run_preflight)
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
