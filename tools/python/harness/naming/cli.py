"""List current naming facts, check their consistency or rename one spelling."""

from __future__ import annotations

from harness.common.paths import OUT_ROOT

import argparse
import hashlib
import json
import time
from uuid import uuid4
from pathlib import Path

from harness.common.cli import add_root_argument, run_main
from harness.common.config import ActionInput
from harness.common.lease import BUSY_MESSAGE
from harness.common.resources import cpu_capacity
from harness.common.stages import measure_stages, stage, stage_timings
from harness.common.logging import emit_json, emit_text, get_log
from .inspection import KINDS, check_batch, check_report, list_report


def read_plan(argument: str) -> list[dict]:
    """Read a batch plan: JSON rows, or one `TARGET\tOLD\tNEW` line per row."""
    path = Path(argument)
    try:
        text = path.read_text(encoding="utf-8")
    except OSError as error:
        raise SystemExit(f"{path}: {error.strerror}")
    if path.suffix == ".json":
        payload = json.loads(text)
        rows = payload["rows"] if isinstance(payload, dict) else payload
        if not isinstance(rows, list):
            raise SystemExit(f"{path}: expected a list of rows")
        return rows
    rows = []
    for number, line in enumerate(text.splitlines(), 1):
        line = line.strip()
        if not line or line.startswith("#"):
            continue
        parts = line.split("\t")
        if len(parts) != 3:
            raise SystemExit(f"{path}:{number}: expected TARGET<TAB>OLD<TAB>NEW")
        rows.append({"target": parts[0], "old": parts[1], "new": parts[2]})
    return rows


def require_preview(args: argparse.Namespace, current: dict) -> tuple[dict, dict]:
    """Bind an apply to the saved dry run's identities and planned write paths."""
    path = getattr(args, "preview", None)
    if path is None:
        raise SystemExit(
            "--apply requires --preview FILE from the reviewed JSON dry run"
        )
    try:
        raw = Path(path).read_bytes()
        saved = json.loads(raw)
    except (OSError, ValueError) as error:
        raise SystemExit(f"cannot read naming preview {path}: {error}") from error
    if not isinstance(saved, dict) or not saved.get("passed") or saved.get("applied"):
        raise SystemExit("naming preview must be a successful, unapplied dry run")
    if not current.get("passed") or saved.get("refusals") or current.get("refusals"):
        raise SystemExit("naming preview or current plan is refused; nothing applied")
    from .evidence import preview_identity, verify_pre

    if preview_identity(saved) != preview_identity(current):
        raise SystemExit(
            "naming preview does not match the current rename plan; nothing applied"
        )
    if "pre_capture" in saved:
        try:
            verify_pre(args.root, saved["pre_capture"], saved)
        except (OSError, ValueError, KeyError, TypeError) as error:
            raise SystemExit(
                f"naming PRE capture is no longer valid: {error}"
            ) from error
    return {"path": str(path), "sha256": hashlib.sha256(raw).hexdigest()}, saved


def attach_pre_capture(args: argparse.Namespace, result: dict) -> None:
    """Keep evidence failures readable and fail before any naming mutation."""
    directory = getattr(args, "capture_pre", None)
    if directory is None:
        return
    try:
        from .evidence import capture_pre

        result["pre_capture"] = capture_pre(args.root, directory, result)
    except (OSError, ValueError, KeyError, TypeError) as error:
        raise SystemExit(
            f"naming PRE capture refused: {error}; nothing applied"
        ) from error


def check_in_parallel(root, targets: list[str], jobs: int) -> list[dict]:
    """Check independent targets in worker processes, each with one catalog."""
    from concurrent.futures import ProcessPoolExecutor

    if jobs <= 1 or len(targets) < 2:
        return check_batch(root, targets)
    jobs = min(jobs, default_jobs(), len(targets))
    chunks = [targets[index::jobs] for index in range(jobs)]
    chunks = [chunk for chunk in chunks if chunk]
    with ProcessPoolExecutor(max_workers=len(chunks)) as pool:
        results = list(pool.map(_check_chunk, [(str(root), chunk) for chunk in chunks]))
    by_target = {}
    for chunk_reports in results:
        for report in chunk_reports:
            by_target[report["scope"]["target"]] = report
    if set(by_target) != set(targets) or sum(map(len, results)) != len(targets):
        raise ValueError(
            "naming workers returned incomplete or unexpected target coverage"
        )
    ordered = [by_target[target] for target in targets]
    # Concurrent builds can report a link failure that a quiet tree does not have, so
    # every target that reported one is confirmed serially before it is believed.
    suspect = [
        report["scope"]["target"]
        for report in ordered
        if any(finding["code"] == "native" for finding in report["findings"])
    ]
    if suspect:
        for report in check_batch(root, suspect):
            by_target[report["scope"]["target"]] = report
        ordered = [by_target[target] for target in targets]
    return ordered


def _check_chunk(job) -> list[dict]:
    from pathlib import Path

    root, chunk = job
    return check_batch(Path(root), chunk, wait_for_lease=True)


def read_targets(path) -> list[str]:
    from pathlib import Path

    return [
        line.strip()
        for line in Path(path).read_text(encoding="utf-8").splitlines()
        if line.strip()
    ]


def default_jobs() -> int:
    """A repository sweep is compile-bound; split it over a bounded worker set."""
    return min(16, cpu_capacity())


def all_targets(root) -> list[str]:
    from harness.domain.manifests import load_target_manifests

    return sorted(load_target_manifests(root))


def emit_receipt(args: argparse.Namespace, result: dict) -> None:
    """Write the exact result to an exclusively reserved receipt and stdout."""
    get_log().bind_receipt(getattr(args, "receipt_stream", None)).receipt(result)


def run(args: ActionInput) -> int:
    with measure_stages():
        return _run_with_output(args)


def _run_with_output(args: argparse.Namespace) -> int:
    output = getattr(args, "output", None)
    if output is None:
        return run_operation(args)
    if args.action == "check" and (
        getattr(args, "all", False) or getattr(args, "targets_file", None)
    ):
        raise SystemExit("--output requires a single-target naming operation")
    args.json = True  # a receipt implies its JSON form
    root = args.root.resolve()
    path = output if output.is_absolute() else root / output
    if not path.resolve().is_relative_to(root / OUT_ROOT):
        raise SystemExit("naming receipt output must be under repository out/")
    try:
        stream = path.open("x", encoding="utf-8")
    except OSError as error:
        raise SystemExit(
            f"cannot reserve naming receipt {path}: {error}; no operation started"
        ) from error
    with stream:
        args.receipt_stream = stream
        try:
            return run_operation(args)
        except (Exception, SystemExit) as error:
            if stream.tell() == 0:
                stream.write(json.dumps({"passed": False, "error": str(error)}) + "\n")
            raise
        finally:
            del args.receipt_stream


def run_operation(args: ActionInput) -> int:
    if args.action in {"rename", "batch"}:
        from harness.domain.coordination import target_slots

        rows = read_plan(args.plan) if args.action == "batch" else None
        group = None
        if rows is None:
            targets = [
                args.target,
                *(pair.partition("=")[0] for pair in args.with_target),
            ]
            if args.with_target:
                group = args.new
        else:
            targets = [
                member["target"]
                for row in rows
                if isinstance(row, dict)
                for member in (
                    row.get("members")
                    if isinstance(row.get("members"), list)
                    else [row]
                )
                if isinstance(member, dict) and isinstance(member.get("target"), str)
            ]
        with target_slots(args.root.resolve(), targets, group=group):
            return _execute_operation(args, rows)
    return _execute_operation(args, None)


def _execute_operation(args: ActionInput, rows: list[dict] | None) -> int:
    if args.action == "list" and getattr(args, "selectors", None):
        from harness.domain.ids import normalize_target_id
        from harness.familiars.symbols import symbol_batch

        if args.kind not in {"debt", "symbols"}:
            raise ValueError("selector evidence requires symbol listing")
        result = symbol_batch(
            args.root,
            args.selectors,
            target=normalize_target_id(args.target).value,
            limit=20 if args.limit is None else args.limit,
            offset=args.offset,
        )
        emit_receipt(args, result)
        return 2 if any("error" in row for row in result["members"]) else 0
    if args.action == "list" and getattr(args, "offset", 0):
        raise ValueError("offset requires selectors")
    if args.action == "profiles":
        from harness.repository.paths import rename_receipts_path
        from harness.repository.rename_store import open_rename_repository

        if not 1 <= args.limit <= 100:
            raise ValueError("profile limit must be between 1 and 100")
        rows = []
        if rename_receipts_path(args.root).is_file():
            with open_rename_repository(args.root, read_only=True) as repository:
                rows = repository.batch_profiles(args.limit)
        emit_json([row.model_dump(mode="json") for row in rows])
        return 0
    if args.action == "batch":
        from .rename import apply_rows, plan_batch

        if getattr(args, "capture_pre", None) and args.apply:
            raise SystemExit("--capture-pre is only valid for a dry run")
        if getattr(args, "preview", None) and not args.apply:
            raise SystemExit("--preview is only valid with --apply")
        started = time.monotonic()
        result = plan_batch(args.root, rows)
        stage("batch_plan", started)
        if args.apply:
            preview, reviewed = require_preview(args, result)
            result = apply_rows(
                args.root, rows, jobs=args.jobs, reviewed=reviewed, timings=args.timings
            )
            result["preview"] = preview
        if result["passed"]:
            attach_pre_capture(args, result)
        if args.timings and not args.apply:
            result["timings"] = stage_timings()
        if args.json or args.timings:
            emit_receipt(args, result)
            return 0 if result["passed"] else 1
        records = result["records"]
        applied = sum(1 for record in records if record["applied"])
        emit_text(
            f"naming batch: rows={len(records)} applied={applied} "
            f"passed={result['passed']} refusals={len(result['refusals'])}"
        )
        tally: dict[str, int] = {}
        for record in records:
            if record["applied"]:
                continue
            codes = (
                ",".join(sorted({row["code"] for row in record["refusals"]})) or "clean"
            )
            tally[codes] = tally.get(codes, 0) + 1
            scope = record["scope"]
            emit_json(
                {
                    "target": scope["target"],
                    "old": scope["old"],
                    "new": scope["new"],
                    "codes": codes.split(",") if codes != "clean" else [],
                }
            )
        if tally:
            emit_text("refusals by code: " + json.dumps(tally, sort_keys=True))
        return 0 if result["passed"] else 1
    if args.action == "rename":
        from .evidence import capture_pre
        from .rename import apply_group, apply_report, plan_group, plan_report

        selections = [(args.target, args.old)]
        for pair in args.with_target:
            target, _, old = pair.partition("=")
            if not target or not old:
                raise SystemExit(f"--with expects TARGET=OLD, got {pair!r}")
            selections.append((target, old))
        bound = {
            "max_files": getattr(args, "max_files", None),
            "max_targets": getattr(args, "max_targets", None),
        }
        if any(value is not None and value <= 0 for value in bound.values()):
            raise SystemExit("--max-files and --max-targets must be positive")
        # Stage timings ride in the receipt so the combined naming and rename
        # operation can be profiled before and after an optimization pass.
        timings: dict[str, float] = {}
        if args.with_target:
            stage_start = time.monotonic()
            result = plan_group(args.root, args.new, selections, **bound)
            timings["plan"] = round(time.monotonic() - stage_start, 3)

            def combined(reviewed):
                return apply_group(
                    args.root, args.new, selections, reviewed=reviewed, **bound
                )

            bundle = args.root / OUT_ROOT / "naming" / "group" / args.new
        else:
            stage_start = time.monotonic()
            result = plan_report(args.root, args.target, args.old, args.new, **bound)
            timings["plan"] = round(time.monotonic() - stage_start, 3)

            def combined(reviewed):
                return apply_report(
                    args.root,
                    args.target,
                    args.old,
                    args.new,
                    reviewed=reviewed,
                    **bound,
                )

            scope = result.get("scope", {})
            bundle = (
                args.root
                / "out"
                / "naming"
                / scope.get("target", "unknown")
                / f"{scope.get('old', '?')}-to-{scope.get('new', '?')}"
            )
        if not args.dry_run and result.get("passed") and not result.get("refusals"):
            # The folded PRE capture is part of the operation: the evidence
            # bundle lands under out/naming before any write, the apply runs
            # under the reviewed binding, and the bundle keeps the applied
            # result for later preservation checks.
            try:
                stage_start = time.monotonic()
                if bundle.is_symlink():
                    raise ValueError("refusing a symlinked naming capture")
                if bundle.is_dir():
                    bundle = bundle.with_name(f"{bundle.name}.retry-{uuid4().hex}")
                capture = capture_pre(args.root, bundle, result)
                timings["pre_capture"] = round(time.monotonic() - stage_start, 3)
            except (OSError, ValueError, KeyError, TypeError) as error:
                raise SystemExit(
                    f"naming PRE capture refused: {error}; nothing applied"
                ) from error
            reviewed = {**result, "pre_capture": capture}
            stage_start = time.monotonic()
            try:
                result = combined(reviewed)
            except RuntimeError as error:
                if str(error) == BUSY_MESSAGE:
                    failed = bundle.with_name(f"{bundle.name}.lease-busy")
                    suffix = 1
                    while failed.exists():
                        suffix += 1
                        failed = bundle.with_name(f"{bundle.name}.lease-busy-{suffix}")
                    bundle.rename(failed)
                raise
            timings["apply"] = round(time.monotonic() - stage_start, 3)
            timings["stages"] = stage_timings()
            result["pre_capture"] = capture
            result["timings"] = timings
            with (bundle / "result.json").open("x", encoding="utf-8") as receipt:
                json.dump(result, receipt, indent=2, sort_keys=True)
                receipt.write("\n")
        else:
            result["timings"] = timings
        if getattr(args, "json", False):
            emit_receipt(args, result)
            return 0 if result["passed"] else 1
        if "members" in result:
            emit_text(
                f"naming rename-group: new={result['new']} applied={result['applied']} passed={result['passed']}"
            )
        else:
            emit_text(
                f"naming rename: {json.dumps(result['scope'], sort_keys=True)} "
                f"applied={result['applied']} passed={result['passed']}"
            )
        emit_receipt(args, result)
        return 0 if result["passed"] else 1
    elif args.action == "check" and (args.all or args.targets_file):
        if (
            args.target is not None
            or args.selectors
            or (args.all and args.targets_file)
        ):
            raise ValueError(
                "naming check requires one scope: TARGET [SELECTOR...], --all or --targets-file"
            )
        if args.preserve_from is not None:
            raise SystemExit("--preserve-from requires one explicit target")
        targets = (
            all_targets(args.root) if args.all else read_targets(args.targets_file)
        )
        jobs = default_jobs() if args.jobs is None else args.jobs
        reports = check_in_parallel(args.root, targets, jobs)
        if args.json and not args.summary:
            emit_json(reports, indent=2)
            return 0 if all(report["passed"] for report in reports) else 1
        summaries = []
        failed = 0
        for report in reports:
            codes: dict[str, int] = {}
            for finding in report["findings"]:
                codes[finding["code"]] = codes.get(finding["code"], 0) + 1
            if not report["passed"]:
                failed += 1
            if codes or not report["passed"] or not args.summary:
                summaries.append(
                    {
                        "target": report["scope"]["target"],
                        "records": len(report["records"]),
                        "passed": report["passed"],
                        "findings": codes,
                    }
                )
        if args.json:
            emit_json({"targets": len(reports), "failed": failed, "reports": summaries})
        else:
            for summary in summaries:
                emit_json(summary)
            emit_text(f"targets={len(reports)} failed={failed}")
        return 0 if failed == 0 else 1
    elif args.action == "check":
        if args.preserve_from is not None:
            from .preservation import check_preservation

            result = check_preservation(
                args.root, args.target, tuple(args.selectors), args.preserve_from
            )
        else:
            result = check_report(args.root, args.target, tuple(args.selectors))
    else:
        result = list_report(args.root, args.target, kind=args.kind, limit=args.limit)
    attach_pre_capture(args, result)
    if args.json:
        emit_receipt(args, result)
        return 0 if result["passed"] else 1
    emit_text(
        f"naming {result['action']}: {json.dumps(result['scope'], sort_keys=True)}"
    )
    for row in result["records"]:
        emit_json(row)
    for declaration in result.get("declarations", ()):
        emit_json(declaration)
    if "preservation" in result:
        emit_text(
            f"preservation.passed={result['preservation']['passed']} "
            f"delivery.passed={result['delivery']['passed']}"
        )
        for view in result["preservation"]["views"]:
            emit_text("preservation view=" + json.dumps(view, sort_keys=True))
        for blocker in result["delivery"]["blockers"]:
            emit_text("delivery blocker=" + json.dumps(blocker, sort_keys=True))
    if "consumers" in result:
        emit_text("consumers=" + json.dumps(result["consumers"]))
    for finding in result["findings"]:
        emit_json(finding)
    emit_text(
        f"records={result['total']} truncated={result['truncated']} "
        f"incomplete={result['incomplete']} passed={result['passed']}"
    )
    return 0 if result["passed"] else 1


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(prog="bin/harness naming")
    actions = parser.add_subparsers(dest="action", required=True)
    profiles = actions.add_parser(
        "profiles", help="read recent timed batch apply receipts"
    )
    add_root_argument(profiles)
    profiles.add_argument("--limit", type=int, default=10)
    profiles.set_defaults(handler=run)
    batch = actions.add_parser("batch")
    add_root_argument(batch)
    batch.add_argument("--plan", required=True, metavar="FILE")
    batch.add_argument("--jobs", type=int, default=4)
    batch.add_argument("--json", action="store_true")
    batch.add_argument(
        "--output",
        type=Path,
        metavar="NEW_FILE",
        help="save JSON receipt exclusively; existing files are refused before work starts",
    )
    batch.add_argument(
        "--timings",
        action="store_true",
        help="include action-local phase seconds in the JSON receipt",
    )
    batch.add_argument("--apply", action="store_true")
    batch.add_argument(
        "--capture-pre",
        type=Path,
        metavar="NEW_DIR",
        help="save full planned PRE bytes in a new out/ directory",
    )
    batch.add_argument(
        "--preview",
        type=Path,
        metavar="FILE",
        help="reviewed JSON dry run required by --apply",
    )
    batch.set_defaults(handler=run)
    for name in ("list", "check", "rename"):
        action = actions.add_parser(name)
        add_root_argument(action)
        action.add_argument(
            "target", metavar="TARGET", nargs="?" if name == "check" else None
        )
        action.add_argument("--json", action="store_true")
        action.add_argument(
            "--output",
            type=Path,
            metavar="NEW_FILE",
            help="save JSON receipt exclusively; implies --json",
        )
        if name == "list":
            action.add_argument("--selectors", action="append")
            action.add_argument("--offset", type=int, default=0)
            action.add_argument("--kind", choices=KINDS, default="debt")
            action.add_argument("--limit", type=int)
        elif name == "check":
            action.add_argument("selectors", metavar="SELECTOR", nargs="*")
            action.add_argument(
                "--preserve-from",
                type=Path,
                metavar="PLAN",
                help="compare captured PRE/POST code across explicit target-qualified shared-header consumers; delivery findings still fail",
            )
            action.add_argument(
                "--all",
                action="store_true",
                help="check every target against one manifest generation",
            )
            action.add_argument(
                "--targets-file",
                metavar="FILE",
                help="check the targets listed one per line",
            )
            action.add_argument(
                "--summary",
                action="store_true",
                help="print only the targets that have findings",
            )
            action.add_argument(
                "--jobs",
                type=int,
                default=None,
                help=(
                    "check targets in this many worker processes; they queue for "
                    f"the repository writer lease (default {default_jobs()})"
                ),
            )
        else:
            action.add_argument("old", metavar="OLD")
            action.add_argument("new", metavar="NEW")
            action.add_argument(
                "--with",
                dest="with_target",
                action="append",
                default=[],
                metavar="TARGET=OLD",
                help="another target that must carry the same spelling, with its own old name",
            )
            action.add_argument(
                "--dry-run",
                action="store_true",
                help="plan the rename and write nothing",
            )
            action.add_argument(
                "--max-files",
                type=int,
                metavar="N",
                help="widen the fan-out bound for a shared-address spelling",
            )
            action.add_argument(
                "--max-targets",
                type=int,
                metavar="N",
                help="widen the fan-out bound for a shared-address spelling",
            )
        action.set_defaults(handler=run)
    return parser


def main(argv: list[str] | None = None) -> int:
    return run_main(build_parser, argv)


if __name__ == "__main__":
    raise SystemExit(main())
