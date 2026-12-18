"""Narrow compatibility surface for Psy-Q signature evidence."""

from __future__ import annotations

import argparse

from harness.common.cli import add_example_argument, add_root_argument, run_main
from harness.common.logging import emit_text

from ..analysis.psyq.signature_calls import PsyqSignatureCalls
from ..analysis.psyq.signatures import PsyqSignatures


def _require_all(args: argparse.Namespace) -> None:
    if not args.all:
        raise ValueError("this command scans every manifest; pass --all")


def run_scan(args: argparse.Namespace) -> int:
    _require_all(args)
    payload = PsyqSignatures(args.root.resolve()).write_index()
    profiled = [row for row in payload["version_evidence"] if row["best_versions"]]
    historical = [row for row in profiled if row["historical_best_versions"]]
    disagreements = sum(row["disagreement_count"] for row in profiled)
    emit_text(
        f"targets={len(payload['targets'])} matches={len(payload['matches'])} "
        f"profiled={len(profiled)} historical={len(historical)} "
        f"disagreements={disagreements}"
    )
    return 0


def run_calls(args: argparse.Namespace) -> int:
    _require_all(args)
    payload = PsyqSignatureCalls(args.root.resolve()).write_calls()
    emit_text(f"calls={len(payload['calls'])}")
    return 0


def run_proposal(args: argparse.Namespace) -> int:
    _require_all(args)
    payload = PsyqSignatureCalls(args.root.resolve()).write_promotion_proposal()
    emit_text(f"candidates={len(payload['matches'])}")
    return 0


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(prog="bin/harness psyq")
    add_root_argument(parser)
    add_example_argument(
        parser, "bin/harness psyq scan --all\nbin/harness psyq calls --all"
    )
    sub = parser.add_subparsers(dest="command", required=True)
    for name, handler, help_text in (
        (
            "scan",
            run_scan,
            "scan all manifests against complete Psy-Q object signatures",
        ),
        ("calls", run_calls, "join Rizin call xrefs with generated Psy-Q signatures"),
        ("proposal", run_proposal, "write exact external-symbol map candidates"),
    ):
        command = sub.add_parser(name, help=help_text)
        command.add_argument(
            "--all", action="store_true", help="operate on every target manifest"
        )
        command.set_defaults(handler=handler)
    return parser


def main(argv: list[str] | None = None) -> int:
    return run_main(build_parser, argv)


if __name__ == "__main__":
    raise SystemExit(main())
