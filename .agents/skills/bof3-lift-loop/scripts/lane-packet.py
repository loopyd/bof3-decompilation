"""Stream a live, selector-pinned gate and partial compiler diagnostics to a lift lane."""

from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[4] / "tools/python"))
from harness.common.action_client import run_actions
from harness.common.files import read_file
from harness.domain.ids import parse_function_id


def measure(root, action, fields, selector):
    (output,) = run_actions(
        root,
        [
            {
                action: {
                    **fields,
                    "selectors": [selector],
                    "json": True,
                    "decode_json": True,
                }
            }
        ],
    )
    payload = output.get("json")
    if output["exit_code"] not in (0, 1) or not isinstance(payload, dict):
        raise ValueError(output.get("stderr") or f"{action} failed")
    (member,) = payload["members"]
    if member["selector"] != selector:
        raise ValueError("unexpected selector")
    return output["exit_code"], payload, member


def packet(root, ref):
    selector = str(ref)
    code, gate, member = measure(
        root, "lift gate", {"target_id": str(ref.target), "generation": True}, selector
    )
    pins = member["input_generation"]
    if (
        gate["diff_check"] != 0
        or gate["passed"] is not (code == 0)
        or member["exit_code"] != code
        or member["bytes"] != ("DIFFER" if code else "MATCH")
    ):
        raise ValueError("inconsistent native gate")
    for field in ("compiler", "target_inputs", "source"):
        if not re.fullmatch(
            ("v1:" if field == "compiler" else "") + "[a-f0-9]{64}", pins[field]
        ):
            raise ValueError("missing generation pin")
    if not code:
        return {"gate": member}
    status, _, diff = measure(
        root, "lift asm-diff", {"passes": True, "context": 8, "limit": 64}, selector
    )
    source = diff["source"]
    if (
        status != 1
        or diff["byte_match"] is not False
        or diff["compiler"]["source_sha256"] != pins["source"]
        or not source.startswith("src/bof3/")
        or not source.endswith(".c")
        or hashlib.sha256(read_file(root, source, max_bytes=4 << 20)).hexdigest()
        != pins["source"]
    ):
        raise ValueError("missing partial evidence or source drift")
    return {"gate": member, "diff": diff}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("selector")
    args = parser.parse_args()
    try:
        print(
            json.dumps(
                packet(Path.cwd(), parse_function_id(args.selector)),
                separators=(",", ":"),
            )
        )
    except (OSError, ValueError, KeyError, TypeError) as error:
        parser.error(str(error))


if __name__ == "__main__":
    main()
