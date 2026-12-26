"""Check a complete generated family, then submit one pinned native sweep."""

from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
import re
import subprocess
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[4] / "tools/python"))
from harness.build.compilation import configured_command
from harness.common.directory import validate_repo_path
from harness.common.files import read_file
from harness.common.paths import BUILD_ROOT
from harness.domain.policy import validate_matching_text


def preflight(root, source, variants, baseline):
    original = read_file(root, validate_repo_path(source), max_bytes=4 << 20)
    if hashlib.sha256(original).hexdigest() != baseline:
        raise ValueError("source differs from the measured baseline")
    seen = {baseline: [source]}
    for path in variants:
        if not path.startswith("out/") or not path.endswith(".c"):
            raise ValueError("variants must be .c files under out/")
        data = read_file(root, validate_repo_path(path), max_bytes=4 << 20)
        digest = hashlib.sha256(data).hexdigest()
        seen.setdefault(digest, []).append(path)
        validate_matching_text(data.decode("utf-8"))
    duplicates = [paths for paths in seen.values() if len(paths) > 1]
    if duplicates:
        raise ValueError(f"duplicate candidate groups: {json.dumps(duplicates)}")
    arguments, _ = configured_command(
        root, root / source, root / BUILD_ROOT / Path(source).with_suffix(".o")
    )
    flags = [
        arg
        for arg in arguments
        if arg.startswith(("-I", "-D", "-U", "-funsigned-char"))
    ]
    subprocess.run(
        [
            "clang",
            "-target",
            "mipsel-none-elf",
            "-std=gnu89",
            "-D_LANGUAGE_C=1",
            "-fsyntax-only",
            "-Wno-everything",
            "-Werror=declaration-after-statement",
            "-iquote",
            str((root / source).parent),
            *flags,
            "--",
            *variants,
        ],
        check=True,
        timeout=120,
    )


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("packet", type=Path)
    parser.add_argument("batch_id")
    parser.add_argument("variants", nargs="+")
    parser.add_argument("--probe-deadline", type=int, required=True)
    parser.add_argument("--retry-of")
    parser.add_argument("--check-only", action="store_true")
    args = parser.parse_args()
    if not re.fullmatch(r"[\w-]+", args.batch_id):
        parser.error("invalid batch id")
    packet = json.loads(args.packet.read_text())
    source = packet["diff"]["source"]
    selector = packet["gate"]["selector"]
    pin = packet["gate"]["input_generation"]["source"]
    if (
        packet["diff"]["selector"] != selector
        or packet["gate"]["bytes"] != "DIFFER"
        or not source.startswith("src/bof3/")
    ):
        parser.error("expected one measured partial")
    try:
        preflight(Path.cwd(), source, args.variants, pin)
    except (ValueError, OSError, subprocess.SubprocessError) as error:
        parser.error(str(error))
    if args.check_only:
        return 0
    request = {
        "lift sweep": dict(
            selector=selector,
            source=source,
            baseline_sha256=pin,
            batch_id=args.batch_id,
            variants=args.variants,
            probe_deadline=args.probe_deadline,
        )
    }
    response = args.packet.with_name(args.batch_id + ".response.json")
    if (
        not response.is_relative_to("out")
        or ".." in response.parts
        or response.parent.resolve() != response.parent.absolute()
    ):
        parser.error("response requires an owned out/ directory")
    with response.open("xb") as stream:
        proc = subprocess.run(
            ["bin/harness"], input=json.dumps([request]).encode(), capture_output=True
        )
        stream.write(proc.stdout)
    try:
        rows = json.loads(proc.stdout)
    except ValueError:
        parser.error(
            proc.stderr.decode(errors="replace")[-500:] or "invalid harness envelope"
        )
    row = rows[0] if isinstance(rows, list) and len(rows) == 1 else rows
    stdout = row.get("stdout", "") if isinstance(row, dict) else ""
    for line in stdout.splitlines():
        if not line.startswith("sweep_batch "):
            print(line)
    footers = [
        json.loads(line[12:])
        for line in stdout.splitlines()
        if line.startswith("sweep_batch ")
    ]
    if len(footers) != 1:
        parser.error(
            str(row.get("detail") or row.get("stderr") or "missing sweep footer")
            if isinstance(row, dict)
            else "invalid envelope"
        )
    batch = footers[0]
    counts = [batch.get(k) for k in ("scored", "failed", "unrun")]
    if (
        batch.get("id") != args.batch_id
        or batch.get("baseline_sha256") != pin
        or batch.get("submitted") != len(args.variants)
        or not all(type(n) is int and n >= 0 for n in counts)
        or sum(counts) != len(args.variants)
    ):
        parser.error("sweep identity or totals mismatch")
    print(
        "sweep_batch "
        + json.dumps(
            dict(
                **batch,
                response_path=str(response),
                response_sha256=hashlib.sha256(proc.stdout).hexdigest(),
                retry_of=args.retry_of,
                carried=0,
            )
        )
    )
    if (
        proc.returncode
        or row.get("status") != "ok"
        or row.get("exit_code") != 0
        or any(counts[1:])
    ):
        print(
            row.get("detail") or row.get("stderr") or "incomplete sweep",
            file=sys.stderr,
        )
        return proc.returncode or 2
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
