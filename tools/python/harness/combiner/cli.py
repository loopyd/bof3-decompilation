"""List current combiner facts or check their mechanical consistency."""

from __future__ import annotations

import argparse

from harness.common.cli import add_root_argument, run_main
from harness.common.logging import emit_json
from .inspection import check_report, list_report, packet_report


def run(args: argparse.Namespace) -> int:
    if args.action == "merge":
        from .merge import prepare_merge

        result = prepare_merge(args.root, args.target, args.selector, args.definition)
        if args.apply:
            from .application import apply_merge

            request = result["application_request"]["args"]
            applied = apply_merge(args.root, request["packet"], request["digest"])
            result = dict(
                applied, packet=request["packet"], changed_count=len(applied["changed"])
            )
            del result["changed"]
    elif args.action == "apply-merge":
        from .application import apply_merge

        result = apply_merge(args.root, args.packet, args.digest)
    elif args.action == "verify-merge":
        from .merge import verify_merge

        result = verify_merge(args.root, args.packet, args.digest)
    elif args.action == "bind":
        from .extraction import bind

        result = bind(args.root, args.packet, args.digest)
    elif args.action == "extract":
        from .extraction import prepare

        result = prepare(
            args.root,
            args.target,
            args.selector,
            args.shape,
            args.generation,
            args.original,
            post_lift=args.post_lift,
        )
    elif args.action == "resume-promotion":
        from .extraction import resume_promotion

        result = resume_promotion(
            args.root, args.packet, args.digest, args.selectors, args.hashes
        )
    elif args.action == "verify-private":
        from .extraction import verify_private

        result = verify_private(args.root, args.packet, args.digest, args.selectors)
    elif args.action == "verify-extraction":
        from .extraction import verify

        result = verify(args.root, args.packet, args.digest, args.definition)
    elif args.action == "packet":
        result = packet_report(
            args.root,
            args.target,
            tuple(args.selectors),
            definition=args.definition,
            verify=args.verify,
        )
    elif args.action == "check":
        result = check_report(args.root, args.target, tuple(args.selectors))
    else:
        result = list_report(args.root, args.target, limit=args.limit)
    emit_json(result, indent=2 if args.action in ("list", "check") else None)
    return 0 if result["passed"] else 1


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(prog="bin/harness combiner")
    actions = parser.add_subparsers(dest="action", required=True)
    merge = actions.add_parser(
        "merge", help="prepare all installed template users by owner and profile"
    )
    add_root_argument(merge)
    for field in ("target", "selector", "definition"):
        merge.add_argument(field)
    merge.add_argument(
        "--apply",
        action="store_true",
        help="apply the freshly verified packet in this invocation",
    )
    merge.set_defaults(handler=run)
    for name in ("apply-merge", "verify-merge", "bind"):
        action = actions.add_parser(name)
        add_root_argument(action)
        action.add_argument("packet")
        action.add_argument("digest")
        action.set_defaults(handler=run)
    extract = actions.add_parser(
        "extract", help="prepare a pinned macro extraction and gate every donor"
    )
    add_root_argument(extract)
    for field in ("target", "selector", "shape", "generation", "original"):
        extract.add_argument(field)
    extract.add_argument("--post-lift", action="store_true")
    extract.set_defaults(handler=run)
    resume = actions.add_parser(
        "resume-promotion",
        help="verify private baseline or fully installed promotion without edits",
    )
    add_root_argument(resume)
    resume.add_argument("packet")
    resume.add_argument("digest")
    resume.add_argument("selectors", nargs="+")
    resume.add_argument("--hashes", action="append", required=True)
    resume.set_defaults(handler=run)
    private = actions.add_parser(
        "verify-private", help="check two private proofs before shared promotion"
    )
    add_root_argument(private)
    private.add_argument("packet")
    private.add_argument("digest")
    private.add_argument("selectors", nargs="+")
    private.set_defaults(handler=run)
    verify = actions.add_parser(
        "verify-extraction", help="check the installed template and every packet member"
    )
    add_root_argument(verify)
    for field in ("packet", "digest", "definition"):
        verify.add_argument(field)
    verify.set_defaults(handler=run)
    for name in ("list", "check", "packet"):
        action = actions.add_parser(name)
        add_root_argument(action)
        action.add_argument("target", metavar="TARGET")
        if name == "list":
            action.add_argument("--limit", type=int)
        elif name == "packet":
            action.add_argument("selectors", metavar="SELECTOR", nargs="+")
            action.add_argument("--definition", metavar="DEFINITION_ID")
            action.add_argument(
                "--verify",
                action="store_true",
                help="include native checks of every source member and discovered consumer",
            )
        else:
            action.add_argument("selectors", metavar="SELECTOR", nargs="*")
        action.set_defaults(handler=run)
    return parser


def main(argv: list[str] | None = None) -> int:
    return run_main(build_parser, argv)


if __name__ == "__main__":
    raise SystemExit(main())
