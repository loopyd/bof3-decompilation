"""Measure deterministic compiler variants for a pinned partial without installing them."""

from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
from time import time

from harness.commands.lane_packet import (
    hypotheses,
    packet,
    pass_summary,
    save_scratch,
    suggested_variants,
)
from harness.common.action_client import run_local
from harness.common.cli import run_main
from harness.common.config import ActionInput
from harness.common.fields import json_object
from harness.common.files import read_file
from harness.common.io import unique_object
from harness.common.logging import emit_json
from harness.common.paths import repository_root
from harness.domain.ids import parse_function_id
from harness.domain.registry import resolve_function
from harness.match.compiler_variants import compiler_residuals
from harness.match.probe_selection import (
    Exploration,
    add_options,
    options,
    choose,
)
from harness.match.sweep_receipts import scratch_file


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(prog="lift first-pass", description=__doc__)
    parser.add_argument("selector")
    parser.add_argument(
        "--experiment",
        type=json_object,
        help="Create a pinned deterministic plan without measuring edits",
    )
    parser.add_argument(
        "--probe-deadline",
        type=int,
        required=True,
        help="Unix deadline for measuring variants",
    )
    add_options(parser)
    parser.add_argument(
        "--audit",
        action="store_true",
        help="authorize one additional native probe from budget-deferred candidates",
    )
    parser.set_defaults(handler=run)
    return parser


def _plans(root: Path, baseline: dict, hints: dict) -> list:
    diff = baseline["diff"]
    source = read_file(root, diff["source"], max_bytes=4 << 20)
    if (
        hashlib.sha256(source).hexdigest()
        != baseline["gate"]["input_generation"]["source"]
    ):
        raise ValueError("source drift before first pass")
    if len(source) > 32768:
        return []
    text = source.decode("utf-8")
    return suggested_variants(text, baseline, hints)


def first_pass(
    root: Path, selector: str, deadline: int, exploration: Exploration = Exploration()
) -> dict:
    ref = parse_function_id(selector)
    selector = str(ref)
    evidence = {}
    result = dict(
        selector=selector,
        target=ref.target.value,
        packet=None,
        pins={},
        evidence=evidence,
    )

    def finish(reason: str, disposition: str = "needs-model") -> dict:
        return dict(result, disposition=disposition, reason=reason)

    if time() >= deadline:
        return finish("deadline-expired")
    try:
        initial = packet(root, ref, scratch=True)
        if "diff" not in initial:
            gate = initial.get("gate", {})
            if gate.get("selector") != selector or gate.get("bytes") != "MATCH":
                return finish("unsupported-packet")
            if resolve_function(root, ref).source is None:
                return finish("no-authored-source")
            result["pins"] = gate["input_generation"]
            evidence["gate"] = gate["evidence"]
            return finish("exact-baseline", "review")
        _, _, scratch = save_scratch(root, ref, initial)
    except (OSError, ValueError, KeyError, TypeError):
        if resolve_function(root, ref).source is None:
            return finish("no-authored-source")
        return finish("packet-unavailable")
    path = result["packet"] = str(scratch)
    packet_bytes = scratch_file(Path(path))
    baseline = json.loads(packet_bytes, object_pairs_hook=unique_object)
    gate = baseline["gate"]
    pins = result["pins"] = gate["input_generation"]
    evidence["gate"] = gate["evidence"]
    diff = baseline["diff"]
    if (
        gate["selector"] != selector
        or diff["selector"] != selector
        or gate["bytes"] != "DIFFER"
        or diff["byte_match"] is not False
        or diff["compiler"]["source_sha256"] != pins["source"]
        or initial["gate"]["input_generation"] != pins
        or baseline.get("retain_improvement")
    ):
        return finish("ambiguous-baseline")
    _, passes = pass_summary(diff["compiler"]["passes"])
    hints = hypotheses(diff["window"]["rows"], passes)
    evidence["residual_analysis"] = compiler_residuals(diff, hints)
    plans = _plans(root, baseline, hints)
    if not plans:
        return finish("no-supported-variants")
    plans, selection = choose(plans, exploration)
    evidence["selection"] = selection
    if time() + len(plans) >= deadline:
        return finish("insufficient-probe-time")
    family = run_local(
        {"lift family": dict(packet=path, variants=plans, probe_deadline=deadline)}
    )
    final = run_local(
        {"lift packet": dict(selector=selector, gate_only=True, packet=path)}
    )
    if (
        final.exit_code
        or not isinstance(final.result, dict)
        or not final.result.get("measured_report")
    ):
        return finish("final-measurement-unavailable")
    report = evidence["measured_report"] = final.result["measured_report"]
    measured = scratch_file(Path(report))
    history = json.loads(measured, object_pairs_hook=unique_object)
    if (
        history["packet"] != path
        or history["baseline"] != pins
        or history["final_gate"]["gate"] != gate
        or final.result["gate"] != gate
    ):
        return finish("baseline-drift")
    if family.exit_code or not isinstance(family.result, dict):
        return finish("family-failed")
    if family.result.get("exhausted") and not history["sweep_batches"]:
        return finish("previously-measured", "exhausted")
    batch = family.result["sweep_batch"]
    evidence["response"] = batch["response_path"]
    evidence["response_sha256"] = batch["response_sha256"]
    rows = history["measurements"]
    if (
        len(history["sweep_batches"]) != 1
        or history["sweep_batches"][0]["response_sha256"] != batch["response_sha256"]
        or batch["failed"]
        or batch["unrun"]
        or not rows
        or len(rows) != batch["submitted"]
        or len(rows) != batch["scored"]
        or not all(row["source_sha256"] for row in rows)
    ):
        return finish("incomplete-measurements")
    from harness.commands.sweep_family import VariantPlans

    original = scratch_file(Path(path).with_name("baseline.c"))
    if hashlib.sha256(original).hexdigest() != pins["source"]:
        return finish("baseline-drift")
    text = original.decode()
    rendered = {
        hashlib.sha256(body.encode()).hexdigest(): (name, body)
        for name, body in VariantPlans.model_validate(plans).render(text)
    }
    for row in rows:
        if row["source_sha256"] not in rendered:
            return finish("incomplete-measurements")
    if "audit" in selection:
        shadow = next(
            (r for r in rows if r["shape"] == f"{r['batch']}-{selection['audit']}.c"),
            None,
        )
        if shadow:
            best_selected = max(
                [diff["instruction_count"]["match_percent"]]
                + [r["match_percent"] for r in rows if r is not shadow]
            )
            evidence["audit"] = dict(
                name=selection["audit"],
                score=shadow["match_percent"],
                best_selected=best_selected,
                missed_win=shadow["match_percent"] > best_selected,
            )
        else:
            evidence["audit"] = dict(name=selection["audit"], status="not-scored")
    evidence["scored"] = len(rows)
    evidence["distinct_diffs"] = history["sweep_totals"]["distinct_diffs"]
    evidence["changed_residuals"] = history["sweep_totals"]["changed_residuals"]
    evidence["probes"] = [
        {
            "name": row["shape"].removeprefix(row["batch"] + "-").removesuffix(".c"),
            "score": row["match_percent"],
            "changed": row["residual_changed"],
        }
        for row in rows
    ]
    best = max(rows, key=lambda row: (row["effect"] == "exact", row["match_percent"]))
    if (
        best["effect"] == "exact"
        or best["match_percent"] > diff["instruction_count"]["match_percent"]
    ):
        evidence["candidate"] = str(Path(path).parent / best["shape"])
        evidence["candidate_sha256"] = best["source_sha256"]
        if best["effect"] != "exact":
            return finish("improved", "review")
        response = scratch_file(Path(evidence["response"]))
        if (
            hashlib.sha256(response).hexdigest() != batch["response_sha256"]
            or hashlib.sha256(scratch_file(Path(evidence["candidate"]))).hexdigest()
            != best["source_sha256"]
            or scratch_file(Path(path)) != packet_bytes
            or hashlib.sha256(
                read_file(root, diff["source"], max_bytes=4 << 20)
            ).hexdigest()
            != pins["source"]
        ):
            return finish("exact-evidence-drift")
        matches = [
            v
            for item in json.loads(response, object_pairs_hook=unique_object)
            if item["exit_code"] == 0 and item["result"]["batch"]["id"] == best["batch"]
            for v in item["result"]["variants"]
            if v["selector"] == selector
            and v["variant"] == evidence["candidate"]
            and v["source_sha256"] == best["source_sha256"]
            and v.get("byte_match") is True
        ]
        if len(matches) != 1:
            return finish("missing-native-exact")
        native = matches[0]
        count = native["instruction_count"]
        if not (
            native["original_size"]
            == native["current_size"]
            == diff["original_size"]
            == count["original"] * 4
            > 0
            and count["matching"] == count["original"] == count["current"]
        ):
            return finish("inconsistent-native-exact")
        evidence.update(
            packet_sha256=hashlib.sha256(packet_bytes).hexdigest(),
            measured_sha256=hashlib.sha256(measured).hexdigest(),
            source=diff["source"],
            exact=dict(
                byte_match=True,
                original_size=native["original_size"],
                current_size=native["current_size"],
                matching=count["matching"],
                original=count["original"],
                current=count["current"],
            ),
        )
        return finish("exact", "review")
    if len(rows) != len(plans):
        return finish("rejected-variants")
    if selection["deferred"]:
        return finish("budget-deferred", "pending")
    if history["sweep_totals"]["changed_residuals"]:
        return finish("novel-residual")
    return finish("measured-no-new-residual", "exhausted")


def run(action_input: ActionInput) -> int:
    if action_input.experiment is not None:
        output = run_local(
            {
                "lift packet": dict(
                    selector=action_input.selector,
                    experiment=action_input.experiment,
                    probe_deadline=action_input.probe_deadline,
                )
            }
        )
        if output.exit_code:
            raise ValueError(str(output.error))
        emit_json(output.result)
        return 0
    emit_json(
        first_pass(
            repository_root(),
            action_input.selector,
            action_input.probe_deadline,
            options(action_input),
        )
    )
    return 0


def main(argv: list[str] | None = None) -> int:
    return run_main(build_parser, argv)
