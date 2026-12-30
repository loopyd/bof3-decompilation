"""Replay pinned native controls or grade line edits to anonymous exercises."""

import argparse
import json
import math
import re
import subprocess
import sys
from collections import Counter
from difflib import SequenceMatcher
from hashlib import sha256
from itertools import zip_longest
from pathlib import Path
from tempfile import TemporaryDirectory
from time import perf_counter

sys.path.insert(0, str(Path(__file__).resolve().parents[4] / "tools/python"))
from harness.build.compilation import configured_command
from harness.commands.clone import _read_range
from harness.commands.sweep_family import VariantPlans
from harness.commands.lane_packet import (
    hypotheses,
    pass_summary,
    suggested_variants,
    packet as capture_packet,
)
from harness.domain.ids import parse_function_id
from harness.match.sweep_receipts import scratch_file
from harness.match.probe_selection import (
    add_options,
    options,
    select,
)
from harness.domain.policy import validate_matching_text
from harness.common.io import repo_layout
from harness.common.lexicon import c_preprocessing_tokens
from harness.domain.registry import resolve_function
from harness.domain.symbols import load_target_bindings
from harness.match._asm_diff_payload import build_result_payload
from harness.match._asm_disasm import (
    disassemble_linked,
    disassemble_original,
    extract_instructions,
)
from harness.match._asm_link import function_bytes_match
from harness.match._asm_resolve import infer_original_size

ROOT = Path(__file__).resolve().parents[4]
FIXTURE = Path(__file__).resolve().parents[1] / "references/positive-controls.json"
HELD_OUT = ("reserved", "unseen", "independent")
OBJDUMP = repo_layout().psyqo_toolchain_root / "bin/mipsel-none-elf-objdump"


def check_pin(data, digest, label):
    if sha256(data).hexdigest() != digest:
        raise ValueError(f"{label} drift")


def apply_edits(text, edits):
    plans = VariantPlans.model_validate([{"name": "exercise", "edits": edits}])
    for edit in plans.root[0].edits:
        if not re.fullmatch(
            r"[\w \t\n.,;(){}\[\]+*<>=!&|-]*", edit.replacement, re.ASCII
        ):
            raise ValueError("expected plain C statements or declarations")
    _, rendered = next(plans.render(text))
    validate_matching_text(rendered)
    return rendered


def score(folder, f, text, original, old, *, current=None):
    start = perf_counter()
    address = f.id.address
    folder.mkdir()
    sample = folder / f.source.name
    obj = sample.with_suffix(".o")
    sample.write_text(text)
    cmd, env = configured_command(ROOT, f.source, obj)
    cmd[cmd.index(str(f.source))] = str(sample)
    subprocess.run(cmd, env=env, cwd=ROOT, check=True, timeout=60, capture_output=True)
    exact, data = function_bytes_match(
        obj,
        function_name=f.compiled_symbol,
        address=address,
        size=len(original),
        original_bytes=original,
        canonical_bindings=load_target_bindings(ROOT, f.manifest),
    )
    linked = obj.with_suffix(".linked.o")
    new = extract_instructions(
        disassemble_linked(
            objdump_path=OBJDUMP,
            linked_path=linked,
            address=address,
            size=len(data),
        )
    )
    if current is not None:
        current.extend(new)
    report = build_result_payload(
        source_path=sample,
        function_name=f.compiled_symbol,
        address=address,
        original_size=len(original),
        current_size=len(data),
        byte_match=exact,
        binary_path=ROOT / f.manifest.binary,
        object_path=obj,
        output_dir=folder,
        original_lines=old,
        current_lines=new,
        linked_path=linked,
    )
    return dict(
        exact=exact,
        **report["instruction_count"],
        compiled_sha256=sha256(data).hexdigest(),
        ms=round(1000 * (perf_counter() - start), 2),
    )


def aligned_diff(original, current):
    matcher = SequenceMatcher(a=original, b=current, autojunk=False)
    return [
        [left, right]
        for tag, a, b, c, d in matcher.get_opcodes()
        if tag != "equal"
        for left, right in zip_longest(range(a + 1, b + 1), range(c + 1, d + 1))
    ]


def blind_source(text, symbol):
    signature = re.search(rf"^(\w+ ){re.escape(symbol)}\(", text, re.MULTILINE)
    if not signature:
        raise ValueError("unexpected function signature")
    end = signature.end()
    return text[:end], signature[1] + "exercise(" + text[end:]


def edit_body(prefix, visible, edits):
    edited = apply_edits(visible, edits)
    if any(e["start"] == 1 or e["end"] == len(visible.splitlines()) for e in edits):
        raise ValueError("edit only body lines")
    depth = 0
    for token in re.findall(r"[{}]", edited.rstrip()[:-1]):
        depth += 1 if token == "{" else -1
        if depth < 1:
            raise ValueError("edit only body lines")
    if depth != 1:
        raise ValueError("unbalanced body braces")
    return prefix + edited.partition("exercise(")[2]


def grade_candidate(folder, f, candidate, original, old):
    started = perf_counter()
    try:
        return score(folder, f, candidate, original, old)
    except (subprocess.SubprocessError, RuntimeError, ValueError) as error:
        return dict(
            error=type(error).__name__,
            ms=round(1000 * (perf_counter() - started), 2),
        )


def select_policy(plans, seed, budget, args):
    rate = args.explore_rate
    _, receipt = select(plans, seed, budget, rate)
    return receipt


def native_results(variants, baseline):
    chosen = [v for v in variants.values() if v["chosen"]]

    def best(rows):
        return max([baseline] + [v["match_percent"] for v in rows if "error" not in v])

    exact = any(v.get("exact") for v in chosen)
    oracle_exact = any(v.get("exact") for v in variants.values())
    selected_best = best(chosen)
    oracle_best = best(variants.values())
    return dict(
        exact=exact,
        best_match_percent=selected_best,
        improved=selected_best > baseline,
        oracle_exact=oracle_exact,
        oracle_best_match_percent=oracle_best,
        oracle_improved=oracle_best > baseline,
        missed_exact=oracle_exact and not exact,
        missed_wins=selected_best < oracle_best or (oracle_exact and not exact),
        deferred_wins=sum(v["win"] and not v["chosen"] for v in variants.values()),
        chosen=len(chosen),
        deferred=len(variants) - len(chosen),
    )


def run_case(number, control, folder, args):
    f = resolve_function(ROOT, control["selector"])
    manifest, address = f.manifest, f.id.address
    if f.source != ROOT / control["source"]:
        raise ValueError("source path drift")
    source = f.source.read_bytes()
    check_pin(source, control["source_sha256"], "source")
    size = infer_original_size(
        f.source,
        address=address,
        binary_path=ROOT / manifest.binary,
        load_address=manifest.load_address,
        root=ROOT,
        manifests={manifest.id.value: manifest},
    )
    original = _read_range(ROOT, manifest, address, size)
    check_pin(original, control["original_sha256"], "original")
    raw = folder / "original.bin"
    raw.write_bytes(original)
    old = extract_instructions(
        disassemble_original(
            objdump_path=OBJDUMP,
            original_bytes_path=raw,
            address=address,
        )
    )
    before = control["variants"][0]
    degraded = apply_edits(source.decode(), before["edits"])
    prefix, visible = blind_source(degraded, f.compiled_symbol)
    current = []
    result = dict(exercise=number, original_sha256=control["original_sha256"])
    baseline = result["before"] = score(
        folder / "before", f, degraded, original, old, current=current
    )
    if (
        baseline["exact"]
        or baseline["compiled_sha256"] != control["before_sha256"]
        or baseline["match_percent"] != control["expected_match_percent"]["before"]
    ):
        raise ValueError("baseline drift")
    if args.mode == "native" or (args.mode == "prepare" and args.assisted):
        from harness.match.control_variants import control_variants

        start = perf_counter()
        plans = control_variants(visible, old, current)
        eligible = []
        candidates = {}
        seen = {c_preprocessing_tokens(visible)}
        for plan in plans:
            candidate = edit_body(prefix, visible, plan["edits"])
            _, edited = blind_source(candidate, f.compiled_symbol)
            tokens = c_preprocessing_tokens(edited)
            if plan["name"] in candidates or tokens in seen:
                continue
            seen.add(tokens)
            eligible.append(plan)
            candidates[plan["name"]] = (candidate, edited)
    if args.mode == "prepare":
        packet = dict(
            exercise=number,
            numbered_source="\n".join(
                f"{i}: {line}" for i, line in enumerate(visible.splitlines(), 1)
            ),
            original=";".join(old),
            current=";".join(current),
            diff=" ".join(
                f"{a or '-'}:{b or '-'}" for a, b in aligned_diff(old, current)
            ),
            instructions="Match the MIPS code by editing C statements or declarations. "
            'Return JSON {"exercise":%d,"edits":[{"start":N,"end":M,"replacement":"C text"}]}. '
            "diff = original:current instruction numbers (1-based; - means gap; ; separates instructions). "
            "Use nonoverlapping 1-based inclusive source lines, excluding signature and final brace. "
            "u8/u32 are unsigned; s16/s32 are signed. No directives or assembly."
            % number,
        )
        if args.assisted:
            packet["suggestions"] = eligible
        path = args.output / f"{number}.json"
        with path.open("x") as stream:
            json.dump(packet, stream, separators=(",", ":"))
            stream.write("\n")
        return dict(exercise=number, packet=str(path))
    if args.mode == "native":
        receipt = select_policy(eligible, args.seed, args.budget, args)
        result["generation_ms"] = round(1000 * (perf_counter() - start), 2)
        result["exploration"] = receipt
        selected = set(receipt["selected"])
        variants = result["variants"] = {}
        for index, (name, (candidate, edited)) in enumerate(candidates.items()):
            grade = grade_candidate(folder / str(index), f, candidate, original, old)
            win = grade.get("exact", False) or (
                grade.get("match_percent", 0) > baseline["match_percent"]
            )
            variants[name] = dict(
                **grade,
                chosen=name in selected,
                win=win,
            )
        result.update(native_results(variants, baseline["match_percent"]))
    elif args.mode == "replay":
        restored = apply_edits(degraded, control["variants"][1]["edits"])
        if restored.encode() != source:
            raise ValueError("control did not restore source")
        grade = result["after"] = score(folder / "after", f, restored, original, old)
        if (
            not grade["exact"]
            or grade["compiled_sha256"] != control["original_sha256"]
            or grade["match_percent"] != control["expected_match_percent"]["after"]
        ):
            raise ValueError("positive control failed")
    else:
        edits = args.answer["edits"]
        candidate = edit_body(prefix, visible, edits)
        result["candidate"] = grade_candidate(
            folder / "candidate", f, candidate, original, old
        )
    check_pin(f.source.read_bytes(), control["source_sha256"], "source")
    return result


def replay_packet(path, folder):
    packet = json.loads(scratch_file(path))
    diff = packet["diff"]
    f = resolve_function(ROOT, diff["selector"])
    if f.source != ROOT / diff["source"] or str(f.id) != packet["gate"]["selector"]:
        raise ValueError("packet source mismatch")
    source = f.source.read_bytes()
    check_pin(source, packet["gate"]["input_generation"]["source"], "source")
    from harness.commands.clone import _reviewed_size
    from harness.commands.lane_packet import measure

    def verify_generation():
        code, _, member = measure(
            ROOT,
            "lift gate",
            {"target_id": str(f.id.target), "generation_only": True},
            str(f.id),
        )
        if code or member["input_generation"] != packet["gate"]["input_generation"]:
            raise ValueError("packet generation changed")

    verify_generation()
    size = _reviewed_size(ROOT, f.manifest, f.id.address)
    original = _read_range(ROOT, f.manifest, f.id.address, size)
    raw = folder / "original.bin"
    raw.write_bytes(original)
    old = extract_instructions(
        disassemble_original(
            objdump_path=OBJDUMP, original_bytes_path=raw, address=f.id.address
        )
    )
    text = source.decode()
    hints = hypotheses(
        diff["window"]["rows"], pass_summary(diff["compiler"]["passes"])[1]
    )
    start = perf_counter()
    plans = suggested_variants(text, packet, hints)
    elapsed = round(1000 * (perf_counter() - start), 2)
    if not plans:
        raise ValueError("no eligible compiler suggestions")
    results = {}
    for name, candidate in VariantPlans.model_validate(plans).render(text):
        validate_matching_text(candidate)
        results[name] = score(folder / name, f, candidate, original, old)
    verify_generation()
    return dict(
        selector=str(f.id),
        generation_ms=elapsed,
        baseline=packet["gate"]["score"],
        variants=results,
    )


def simulate(rows, args):

    totals = dict(
        trials=args.trials,
        decisions=0,
        chosen=0,
        exact=0,
        missed_exact=0,
        missed_wins=0,
    )
    for row in rows:
        variants = row["variants"]
        ordered = [dict(name=name) for name in variants]
        for seed in range(args.seed, args.seed + args.trials):
            receipt = select_policy(ordered, seed, args.budget, args)
            grades = {
                name: dict(v, chosen=name in receipt["selected"])
                for name, v in variants.items()
            }
            metrics = native_results(grades, row["before"]["match_percent"])
            totals["decisions"] += 1
            for key in ("chosen", "exact", "missed_exact", "missed_wins"):
                totals[key] += metrics[key]
    return totals


def cohort_for(number):
    if type(number) is not int or number < 1:
        raise ValueError("invalid exercise number")
    for limit, cohort in (
        (8, "positive"),
        (11, "holdout"),
        (14, "evaluation"),
        (17, "reserved"),
        (21, "proven"),
        (25, "reserved"),
        (29, "unseen"),
    ):
        if number < limit:
            return cohort
    return "independent"


def policy_metrics(rows, receipts):
    totals = Counter()
    for row, receipt in zip(rows, receipts, strict=True):
        baseline = row["before"]["match_percent"]
        variants = {}
        for name, grade in row["variants"].items():
            chosen = name in receipt["selected"]
            win = grade.get("exact", False) or (
                "error" not in grade and grade["match_percent"] > baseline
            )
            variants[name] = dict(
                grade,
                chosen=chosen,
                win=win,
            )
            if not chosen:
                totals["estimated_saved_ms"] += grade["ms"]
        metrics = native_results(variants, baseline)
        metrics.pop("best_match_percent")
        metrics.pop("oracle_best_match_percent")
        totals.update({key: int(value) for key, value in metrics.items()})
        totals["explored"] += len(receipt["explored"])
        totals["exploration_wins"] += sum(
            variants[name]["win"] for name in receipt["explored"]
        )
    return dict(
        totals,
        compilations_per_improvement=totals["chosen"] / totals["improved"]
        if totals["improved"]
        else None,
        exploration_yield=totals["exploration_wins"] / totals["explored"]
        if totals["explored"]
        else None,
        estimated_saved_compilations=totals["deferred"],
        estimated_saved_ms=round(totals["estimated_saved_ms"], 2),
    )


NATIVE_TOTALS = (
    "chosen",
    "deferred",
    "exact",
    "improved",
    "oracle_exact",
    "oracle_improved",
    "missed_exact",
    "missed_wins",
    "deferred_wins",
)


def cohort_exercises(cohort):
    fixture = FIXTURE.with_name(f"{cohort}-controls.json")
    controls = json.loads(fixture.read_text())["controls"]
    if cohort == "independent":
        numbers = range(29, 29 + len(controls))
    else:
        numbers = [n for n in range(1, 29) if cohort_for(n) == cohort]
    return dict(zip(numbers, controls, strict=True))


def unique_fields(pairs):
    result = dict(pairs)
    if len(result) != len(pairs):
        raise ValueError("duplicate native report field")
    return result


def validate_grades(row, control):
    baseline = row["before"]
    if (
        row["original_sha256"] != control["original_sha256"]
        or baseline["exact"] is not False
        or baseline["compiled_sha256"] != control["before_sha256"]
        or baseline["match_percent"] != control["expected_match_percent"]["before"]
    ):
        raise ValueError("native baseline pin mismatch")
    variants = row["variants"]
    receipt = row["exploration"]
    selected = receipt["selected"]
    explored = receipt["explored"]
    deferred = receipt["deferred"]
    if (
        not isinstance(variants, dict)
        or any(not isinstance(items, list) for items in (selected, explored, deferred))
        or receipt["eligible"] != list(variants)
        or set(selected + deferred) != set(variants)
        or len(selected) + len(deferred) != len(variants)
        or not set(explored) <= set(selected)
        or len(set(explored)) != len(explored)
    ):
        raise ValueError("inconsistent selection receipt")
    for name, grade in variants.items():
        chosen = name in selected
        if "error" in grade:
            if not grade["error"] or any(
                k in grade for k in ("exact", "compiled_sha256", "match_percent")
            ):
                raise ValueError("inconsistent native error")
            win = False
        else:
            digest = grade["compiled_sha256"]
            score = grade["match_percent"]
            if (
                not re.fullmatch("[0-9a-f]{64}", digest)
                or grade["exact"] is not (digest == row["original_sha256"])
                or type(score) not in (float, int)
                or not 0 <= score <= 100
            ):
                raise ValueError("inconsistent native grade")
            win = grade["exact"] or score > baseline["match_percent"]
        if grade["chosen"] is not chosen or grade["win"] is not win:
            raise ValueError("inconsistent native outcome")
    metrics = native_results(variants, baseline["match_percent"])
    if any(type(row[k]) is not type(v) or row[k] != v for k, v in metrics.items()):
        raise ValueError("inconsistent native case totals")


def native_summary(rows):
    counts = Counter(exercises=len(rows), variants=0, errors=0)
    for row in rows:
        counts.update({key: int(row[key]) for key in NATIVE_TOTALS})
        variants = row["variants"]
        counts["variants"] += len(variants)
        counts["errors"] += sum("error" in v for v in variants.values())
    return dict(counts)


def saved_run(path, args):
    records = [
        json.loads(line, object_pairs_hook=unique_fields)
        for line in scratch_file(path).splitlines()
        if line.strip()
    ]
    if (
        len(records) < 2
        or set(records[-1]) != {"summary"}
        or any("summary" in row for row in records[:-1])
    ):
        raise ValueError("expected a complete native JSONL run")
    summary = records.pop()["summary"]
    rows = sorted(records, key=lambda row: row["exercise"])
    cohort = cohort_for(rows[0]["exercise"])
    exercises = cohort_exercises(cohort)
    if any(cohort_for(row["exercise"]) != cohort for row in rows) or [
        row["exercise"] for row in rows
    ] != list(exercises):
        raise ValueError("mixed, duplicate or incomplete exercises")
    pins = []
    for row in rows:
        validate_grades(row, exercises[row["exercise"]])
        pins.append(
            (
                row["exercise"],
                row["original_sha256"],
                row["before"]["compiled_sha256"],
                row["before"]["match_percent"],
            )
        )
    counts = native_summary(rows)
    covered = sum(bool(row["variants"]) for row in rows)
    compilations = counts["exercises"] + counts["variants"]
    if (
        set(summary) - counts.keys() - {"ms", "simulation"}
        or any(
            type(summary[k]) is not int or summary[k] != v for k, v in counts.items()
        )
        or type(summary["ms"]) not in (float, int)
        or not math.isfinite(summary["ms"])
        or summary["ms"] < 0
        or (cohort in HELD_OUT and "simulation" in summary)
    ):
        raise ValueError("inconsistent native summary")
    generation = sha256(json.dumps(pins).encode()).hexdigest()
    run = dict(
        path=str(path),
        cohort=cohort,
        generation=generation,
        coverage=dict(
            exercises=len(rows),
            with_proposals=covered,
            without_proposals=len(rows) - covered,
            proposals=counts["variants"],
            baseline_compilations=counts["exercises"],
            variant_compilations=counts["variants"],
            total_compilations=compilations,
            with_proposals_per_compilation=covered / compilations,
            exact=counts["oracle_exact"],
            improved=counts["oracle_improved"],
            errors=counts["errors"],
        ),
    )
    if cohort in HELD_OUT:
        return run
    observed, replayed = [], []
    for row in rows:
        receipt = row["exploration"]
        names = receipt["eligible"]
        observed.append(receipt)
        replayed.append(
            select_policy(
                [dict(name=name) for name in names],
                args.seed if args.seed is not None else receipt.get("seed", 0),
                args.budget or receipt.get("budget"),
                args,
            )
        )
    compiled = counts["variants"]
    recorded = policy_metrics(rows, observed)
    counterfactual = policy_metrics(rows, replayed)
    return dict(
        **run,
        exercises=len(rows),
        actual_variant_compilations=compiled,
        actual_compilations_per_improvement=compiled / recorded["improved"]
        if recorded["improved"]
        else None,
        actual_saved_compilations=0,
        actual_saved_ms=0,
        elapsed_ms=summary["ms"],
        recorded=recorded,
        counterfactual=counterfactual,
        counterfactual_minus_recorded=metric_delta(counterfactual, recorded),
        counterfactual_policy=[
            dict(
                exercise=row["exercise"],
                seed=r["seed"],
                budget=r["budget"],
                rate=r["rate"],
            )
            for row, r in zip(rows, replayed, strict=True)
        ],
    )


def metric_delta(current, previous):
    return {
        name: value - previous[name]
        for name, value in current.items()
        if value is not None and previous[name] is not None
    }


def trend(args):
    previous = {}
    runs = []
    generalization = []
    held_out = {}
    for path in args.paths:
        try:
            run = saved_run(path, args)
        except (
            KeyError,
            TypeError,
            AttributeError,
            ValueError,
            OverflowError,
        ) as error:
            reason = (
                str(error) if type(error) is ValueError else "invalid native report"
            )
            raise ValueError(f"{path}: {reason}") from None
        key = (run["cohort"], run["generation"])
        independent = run["cohort"] in HELD_OUT
        groups = held_out if independent else previous
        if key in groups:
            prior = groups[key]
            run["previous_comparable"] = prior["path"]
            run["coverage_delta"] = metric_delta(run["coverage"], prior["coverage"])
            if not independent:
                for policy in ("recorded", "counterfactual"):
                    run[f"{policy}_delta"] = metric_delta(run[policy], prior[policy])
        groups[key] = run
        (generalization if independent else runs).append(run)
    print(
        json.dumps(
            dict(
                runs=runs,
                generalization=generalization,
                comparable_groups=len(previous),
                generalization_groups=len(held_out),
                base_rate=args.explore_rate,
                generation_basis="exercise, original bytes, compiled baseline and baseline score",
                savings_basis="All variants were compiled. Estimates omit deferred variant grading only; baseline and generation excluded.",
            )
        )
    )


def parse_args():
    parser = argparse.ArgumentParser(description=__doc__)
    cohorts = parser.add_mutually_exclusive_group()
    for cohort in ("holdout", "evaluation", "proven", *HELD_OUT):
        cohorts.add_argument(
            f"--{cohort}",
            dest="cohort",
            action="store_const",
            const=cohort,
            help=f"use {cohort} controls"
            + (" (native or replay only)" if cohort in HELD_OUT else ""),
        )
    modes = parser.add_subparsers(dest="mode", required=True)
    modes.add_parser("replay")
    capture = modes.add_parser("capture")
    capture.add_argument("output", type=Path)
    capture.add_argument("selectors", nargs="+")
    modes.add_parser("packet").add_argument("packets", nargs="+", type=Path)
    trends = modes.add_parser(
        "trend",
        help="compare native JSONL runs in supplied order; aggregate each held-out cohort separately",
    )
    trends.add_argument(
        "paths",
        nargs="+",
        type=Path,
        help="saved native JSONL under out/; default to recorded seed and budget",
    )
    add_options(trends)
    native = modes.add_parser("native")
    add_options(native)
    native.add_argument(
        "--trials",
        type=int,
        default=1,
        help="replay selection on the same compiled candidates across consecutive seeds",
    )
    prepare = modes.add_parser("prepare")
    prepare.add_argument("--assisted", action="store_true")
    prepare.add_argument("output", type=Path, help="new packet directory under out/")
    modes.add_parser("grade").add_argument("answer", type=Path)
    args = parser.parse_args()
    if args.mode == "trend":
        if args.cohort:
            parser.error("trend infers cohorts")
        options(args)
    if args.cohort in HELD_OUT and args.mode not in ("replay", "native"):
        parser.error(f"--{args.cohort} requires replay or native")
    if args.cohort and args.mode in ("capture", "packet"):
        parser.error(f"--{args.cohort} cannot capture or run packets")
    if (ROOT / "out").is_symlink():
        parser.error("expected repository out directory")
    if args.mode == "native":
        options(args)
        if args.cohort in HELD_OUT and args.trials > 1:
            parser.error(f"{args.cohort} grades cannot train a simulation")
        if not 1 <= args.trials <= 1000 or (
            args.trials > 1 and (args.seed is None or args.seed + args.trials > 2**53)
        ):
            parser.error("use 1..1000 trials and a valid seed range")
    return args, parser


def main():
    args, parser = parse_args()
    if args.mode == "trend":
        trend(args)
        return
    out = ROOT / "out"
    if args.mode == "packet":
        for path in args.packets:
            with TemporaryDirectory(dir=out) as temp:
                print(json.dumps(replay_packet(path, Path(temp))))
        return
    if args.mode in ("prepare", "capture"):
        if (
            args.output.absolute() != args.output.resolve()
            or not args.output.resolve().is_relative_to(out)
        ):
            parser.error("write only under out/")
        args.output.mkdir(parents=True)
    if args.mode == "capture":
        for index, selector in enumerate(args.selectors, 1):
            packet = capture_packet(ROOT, parse_function_id(selector))
            if "diff" not in packet:
                raise ValueError("capture requires measured partials")
            path = args.output / f"{index}.json"
            with path.open("x") as stream:
                json.dump(packet, stream, separators=(",", ":"))
            print(json.dumps({"selector": selector, "packet": str(path)}))
        return
    exercises = cohort_exercises(args.cohort or "positive")
    if args.mode == "grade":
        args.answer = json.loads(args.answer.read_text())
        if not isinstance(args.answer, dict) or set(args.answer) != {
            "exercise",
            "edits",
        }:
            parser.error("expected exercise and edits")
        number = args.answer["exercise"]
        if type(number) is not int or number not in exercises:
            parser.error("invalid exercise")
        exercises = {number: exercises[number]}
    measured = []
    start = perf_counter()
    for index, control in exercises.items():
        with TemporaryDirectory(dir=out) as temp:
            result = run_case(index, control, Path(temp), args)
            print(json.dumps(result))
            if args.mode == "native":
                measured.append(result)
            if "error" in result.get("candidate", {}):
                raise SystemExit(1)
    if args.mode == "native":
        summary = native_summary(measured)
        if args.trials > 1:
            summary["simulation"] = simulate(measured, args)
        summary["ms"] = round(1000 * (perf_counter() - start), 2)
        print(json.dumps({"summary": summary}))


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, RuntimeError, subprocess.SubprocessError) as error:
        raise SystemExit(str(error)) from None
