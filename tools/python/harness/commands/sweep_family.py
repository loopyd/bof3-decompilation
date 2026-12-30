"""Check a complete generated family, then submit one pinned native sweep."""

from __future__ import annotations

import argparse
from collections import Counter
import hashlib
from itertools import combinations
import json
from pathlib import Path
import re
import subprocess
from uuid import uuid4

from harness.common.action_client import run_local
from harness.common.fields import json_array, json_object
from pydantic import BaseModel, Field, RootModel, StringConstraints, ValidationError
from typing import Annotated
from harness.common.logging import emit_json, emit_warning, emit_error
from harness.common.lexicon import c_preprocessing_tokens, mask_c_text
from harness.build.compilation import configured_command
from harness.common.directory import validate_repo_path
from harness.common.files import atomic_write, read_file
from harness.common.io import unique_object
from harness.common.paths import BUILD_ROOT
from harness.domain.policy import validate_matching_text
from harness.match.compiler_probes import Probe, prediction_result, validate_probes
from harness.match.sweep_receipts import (
    baseline_patch,
    cleanup_generated,
    composition_family,
    improved_partial,
    instruction_attribution,
    plateau_streak,
    residual_changed,
    scratch_file,
    sweep_history,
    token_fingerprint,
    validate_measurement,
)


def preflight(root, source, variants, baseline, prior_sources, generated):
    original = read_file(root, validate_repo_path(source), max_bytes=4 << 20)
    if hashlib.sha256(original).hexdigest() != baseline:
        raise ValueError("source differs from the measured baseline")
    seen = {baseline: [source]}
    if not generated:
        text = original.decode("utf-8")
        shapes = {c_preprocessing_tokens(text): source}
        effects = sweep_constraints(text)
    for path in variants:
        if not path.startswith("out/") or not path.endswith(".c"):
            raise ValueError("variants must be .c files under out/")
        data = read_file(root, validate_repo_path(path), max_bytes=4 << 20)
        digest = hashlib.sha256(data).hexdigest()
        seen.setdefault(digest, []).append(path)
        text = data.decode("utf-8")
        validate_matching_text(text)
        if generated:
            if generated[path] != digest:
                raise ValueError(f"generated variant changed: {path}")
        elif len(seen[digest]) == 1:
            if digest in prior_sources:
                raise ValueError(f"{path}: identical source to {prior_sources[digest]}")
            reason = candidate_rejection(text, shapes, effects, path)
            if reason:
                raise ValueError(f"{path}: {reason}")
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
    command = [
        "clang",
        "-target",
        "mipsel-none-elf",
        "-std=gnu89",
        "-D_LANGUAGE_C=1",
        "-fsyntax-only",
        "-Wno-everything",
        "-Werror=declaration-after-statement",
        "-Werror=shadow",
        "-Werror=implicit-function-declaration",
        "-Werror=division-by-zero",
        "-Werror=shift-count-negative",
        "-Werror=shift-count-overflow",
        "-Werror=shift-negative-value",
        "-Werror=shift-overflow",
        "-iquote",
        str((root / source).parent),
        *flags,
        "--",
    ]
    try:
        check_syntax(command, variants)
    except subprocess.CalledProcessError as error:
        if not generated or error.returncode != 1:
            raise
        rejected = {}
        for line in error.stderr.splitlines():
            if "error:" not in line:
                continue
            match = re.fullmatch(r"(.+?):(\d+:\d+): error: (.+)", line)
            if not match or match[1] not in generated:
                raise
            if (
                match[1] not in rejected
                or "undeclared" in match[3]
                or "implicit declaration" in match[3]
            ):
                rejected[match[1]] = f"{match[2]}: {match[3]}"[:360]
        survivors = [path for path in variants if path not in rejected]
        if not rejected or not survivors:
            raise
        check_syntax(command, survivors)
        return rejected
    return {}


def check_syntax(command, paths):
    subprocess.run(
        [*command, *paths], check=True, capture_output=True, text=True, timeout=120
    )


def discard_rejected(directory, batch_id, generated, rejected):
    record = directory / f"{batch_id}.generated.json"
    original = scratch_file(record)
    ownership = json.loads(original, object_pairs_hook=unique_object)
    if [str(directory / name) for name in ownership] != list(generated):
        raise ValueError("generated manifest paths changed")
    keep = {}
    for name, (device, inode, digest) in ownership.items():
        path = directory / name
        info = path.stat()
        if (device, inode, digest) != (info.st_dev, info.st_ino, generated[str(path)]):
            raise ValueError(f"generated ownership changed: {name}")
        if str(path) not in rejected:
            keep[name] = ownership[name]
    cleanup_generated(directory, [batch_id], preserve=keep)
    quarantine = atomic_write(
        Path.cwd(), str(record), json.dumps(keep).encode(), expected=original
    )
    if quarantine:
        Path(quarantine).unlink()


def scaled_differences(text):
    scales = Counter()
    for statement in mask_c_text(text).split(";"):
        tokens = c_preprocessing_tokens(statement)
        if "-" not in tokens or not {"/", ">>"}.intersection(tokens):
            continue
        if "*" in tokens or "<<" in tokens:
            scales[tokens] += 1
    return scales


def sweep_constraints(text):
    masked = mask_c_text(text)
    volatile = set()
    for declaration in re.findall(r"\bvolatile\b([^;{}()]+)", masked):
        for part in declaration.split(","):
            declarator = part.partition("=")[0].strip()
            if match := re.search(r"\b(\w+)\s*(?:\[[^]]*\]\s*)*$", declarator):
                volatile.add(match[1])
            if "=" in part:
                break
    return scaled_differences(text), volatile, observable_sequence(masked, volatile)


_CALL_OPEN = re.compile(r"\s*\(")
_ACCESS = re.compile(
    r"(?P<target>[A-Za-z_]\w*(?:\s*(?:\[[^\[\];{}]*\]|(?:\.|->)\s*\w+))*)"
    r"\s*(?P<op>\+\+|--|(?:<<|>>|[-+*/%&^|])?=(?!=))?"
)


def observable_sequence(masked, names):
    events = []
    for match in re.finditer(r"\b[A-Za-z_]\w*\b", masked):
        name = match[0]
        if name in names:
            access = _ACCESS.match(masked, match.start())
            start = match.start()
            while start and masked[start - 1].isspace():
                start -= 1
            prefix = masked[max(0, start - 2) : start]
            op = access["op"] or (prefix if prefix in {"++", "--"} else "read")
            events.append((c_preprocessing_tokens(access["target"]), op))
        if name not in {
            "if",
            "for",
            "while",
            "switch",
            "return",
            "sizeof",
        } and _CALL_OPEN.match(masked, match.end()):
            events.append((name, "call"))
    return tuple(events)


def candidate_rejection(text, shapes, effects, name):
    shape = c_preprocessing_tokens(text)
    if shape in shapes:
        return f"same C tokens as {shapes[shape]}"
    scales, volatile, accesses = effects
    candidate_scales, candidate_volatile, candidate_accesses = sweep_constraints(text)
    if candidate_volatile != volatile or candidate_accesses != accesses:
        calls = [target for target, op in accesses if op == "call"]
        changed = [target for target, op in candidate_accesses if op == "call"]
        if calls != changed:
            added = Counter(changed) - Counter(calls)
            detail = f": added {', '.join(added)[:160]}" if added else ""
            return f"changed call sequence requires separate review{detail}"
        return "changed volatile reference order or assignment requires separate review"
    if candidate_scales - scales:
        return "scaled subtraction requires separate equivalence review"
    shapes[shape] = name
    return None


VariantName = Annotated[str, StringConstraints(pattern=r"^[\w-]+$", max_length=100)]


class LineEdit(BaseModel, strict=True, extra="forbid"):
    start: int = Field(ge=1)
    end: int = Field(ge=1)
    replacement: str


class Variant(BaseModel, strict=True, extra="forbid"):
    name: VariantName
    probe: Probe | None = None
    edits: list[LineEdit] = Field(min_length=1)


class VariantPlans(RootModel[list[Variant]], strict=True):
    root: list[Variant] = Field(min_length=1)

    def render(self, text):
        lines = text.splitlines(keepends=True)
        default_ending = lines[0][len(lines[0].rstrip("\r\n")) :] if lines else ""
        names = set()
        for variant in self.root:
            name = variant.name
            if name in names:
                raise ValueError(f"duplicate variant: {name}")
            names.add(name)
            parts = []
            boundary = 0
            for edit in sorted(variant.edits, key=lambda item: item.start):
                if not edit.start <= edit.end <= len(lines):
                    raise ValueError(
                        f"{name}: invalid line range {edit.start}-{edit.end}"
                    )
                if edit.start <= boundary:
                    raise ValueError(f"{name}: overlapping edits")
                parts.extend(lines[boundary : edit.start - 1])
                last = lines[edit.end - 1]
                ending = last[len(last.rstrip("\r\n")) :]
                newline = ending or default_ending or "\n"
                replacement = edit.replacement.replace("\r\n", "\n").replace("\r", "\n")
                parts.extend((replacement.replace("\n", newline), ending))
                boundary = edit.end
            parts.extend(lines[boundary:])
            yield name, "".join(parts)


def _scalar_accesses(lines, edits, excluded):
    writes = set()
    reads = set()
    for edit in edits:
        for block in (lines[edit.start - 1 : edit.end], edit.replacement.splitlines()):
            for line in block:
                if not line.strip():
                    continue
                if mask_c_text(line) != line or "\\" in line:
                    return None
                match = re.fullmatch(r"\s*([A-Za-z_]\w*)\s*=\s*([^;]+);\s*", line)
                if not match:
                    return None
                writes.add(match[1])
                tokens = c_preprocessing_tokens(match[2])
                for i, token in enumerate(tokens):
                    if token.isidentifier():
                        if tokens[i + 1 : i + 2] == ("(",):
                            return None
                        reads.add(token)
                    elif (
                        token
                        not in {"(", ")", "+", "-", "~", "!", "^", "|", "<<", ">>"}
                        and not token[0].isdigit()
                    ):
                        return None
    if not writes or (reads | writes) & excluded:
        return None
    return writes, reads


def compose_variants(
    text: str,
    plans: VariantPlans,
    measurements: list[dict],
    *,
    compositions=None,
    deferred_pairs=(),
) -> list[Variant]:
    by_source = {
        row["source_sha256"]: row for row in measurements if row.get("source_sha256")
    }
    if any(row["effect"] == "exact" for row in measurements):
        return []
    lines = text.splitlines()
    _, volatile, _ = sweep_constraints(text)
    macros = set(re.findall(r"^\s*#\s*define\s+(\w+)", text, re.M))
    candidates = []
    deferred = {tuple(sorted(pair)) for pair in deferred_pairs}
    for plan, (_, rendered) in zip(plans.root, plans.render(text), strict=True):
        digest = hashlib.sha256(rendered.encode()).hexdigest()
        row = by_source.pop(digest, None)
        if not row or row.get("composed_from"):
            continue
        attribution = row.get("attribution")
        if not attribution or not attribution["fixed"] or attribution["introduced"]:
            continue
        accesses = _scalar_accesses(lines, plan.edits, volatile | macros)
        if accesses and (family := composition_family(row)):
            candidates.append(
                (plan, set(attribution["fixed"]), *accesses, digest, family)
            )
    preferred = []
    delayed = []
    for left, right in combinations(candidates, 2):
        a, fixed_a, writes_a, reads_a, source_a, family_a = left
        b, fixed_b, writes_b, reads_b, source_b, family_b = right
        if (
            fixed_a & fixed_b
            or writes_a & (writes_b | reads_b)
            or writes_b & reads_a
            or any(
                x.start <= y.end and y.start <= x.end for x in a.edits for y in b.edits
            )
        ):
            continue
        queue = (
            delayed if tuple(sorted((family_a, family_b))) in deferred else preferred
        )
        if len(queue) < 4:
            queue.append((a.edits + b.edits, [source_a, source_b]))
        if len(preferred) == 4:
            break
    composed = []
    for index, (edits, sources) in enumerate((preferred + delayed)[:4], 1):
        name = f"compose-{index}"
        composed.append(Variant(name=name, edits=edits))
        if compositions is not None:
            compositions[name] = sources
    return composed


def generate_variants(
    directory,
    batch_id,
    source,
    pin,
    plans,
    prior_sources,
    rejected=None,
    *,
    compiler_evidence=None,
    compose_from=None,
    compositions=None,
    deferred_pairs=(),
):
    original = read_file(Path.cwd(), validate_repo_path(source), max_bytes=4 << 20)
    if hashlib.sha256(original).hexdigest() != pin:
        raise ValueError("baseline drift")
    text = original.decode("utf-8")
    try:
        validated = VariantPlans.model_validate(plans)
    except ValidationError as error:
        issue = error.errors(include_url=False, include_input=False)[0]
        location = ".".join(map(str, ("variants", *issue["loc"])))
        if (
            compiler_evidence is not None
            and rejected is not None
            and "probe" in issue["loc"]
        ):
            rejected[location] = issue["msg"]
            return {}
        raise ValueError(f"{location}: {issue['msg']}") from error
    if compiler_evidence is not None:
        try:
            validate_probes(validated.root, compiler_evidence)
        except ValueError as error:
            if rejected is None:
                raise
            rejected["probe"] = str(error)
            return {}
    if compose_from is not None:
        pairs = compose_variants(
            text,
            validated,
            compose_from,
            compositions=compositions,
            deferred_pairs=deferred_pairs,
        )
        if not pairs:
            return {}
        validated = VariantPlans(pairs)
    seen = {**prior_sources, pin: "baseline"}
    variants = {}
    ownership = {}
    shapes = {c_preprocessing_tokens(text): "baseline"}
    effects = sweep_constraints(text)
    if rejected is None:
        rejected = {}
    prepared = {}
    for name, result in validated.render(text):
        data = result.encode()
        digest = hashlib.sha256(data).hexdigest()
        tokens = token_fingerprint(result)
        prior = seen.get(digest) or (tokens and seen.get("tokens:" + tokens))
        if prior:
            reason = f"previously measured source shape {prior}"
        else:
            reason = candidate_rejection(result, shapes, effects, name)
        if reason:
            rejected[name] = reason
            emit_warning(f"Skipped {name}: {reason}")
            continue
        seen[digest] = name
        prepared[name] = data, digest
    for name, (data, digest) in prepared.items():
        path = directory / f"{batch_id}-{name}.c"
        with path.open("xb") as stream:
            stream.write(data)
        info = path.stat()
        ownership[path.name] = [
            info.st_dev,
            info.st_ino,
            digest,
        ]
        variants[str(path)] = digest
    if not variants:
        if rejected and all(
            reason.startswith(
                ("previously measured source shape ", "same C tokens as ")
            )
            for reason in rejected.values()
        ):
            return {}
        raise ValueError("no distinct sources to measure; retain existing evidence")
    with (directory / f"{batch_id}.generated.json").open("x") as stream:
        json.dump(ownership, stream)
    return variants


def patch_changes(text):
    return Counter(
        line for line in text.splitlines()[2:] if line.startswith(("+", "-"))
    )


def patch_delta(before, patch):
    after = patch_changes(patch)
    if before is None:
        return {"sample": list(after.elements())[:4], "total": after.total()}
    return {
        label: {"count": delta.total(), "rows": list(delta.elements())[:3]}
        for label, delta in (("removed", before - after), ("added", after - before))
        if delta
    } or {"reordered": True}


def summarize_variants(items, diff, previous, inherited, *, previous_streak, complete):
    baseline = diff["instruction_count"]["match_percent"]
    original = baseline_patch(diff)
    before = patch_changes(original) if original is not None else None
    seen = dict(previous)
    rows = []
    distinct = set()
    novel = 0
    for item in items:
        patch = item["patch"]
        key = hashlib.sha256(patch.encode()).hexdigest()
        distinct.add(key)
        prior = (
            "baseline" if patch == original else seen.get(patch) or inherited.get(key)
        )
        counts = item["instruction_count"]
        delta = round(counts["match_percent"] - baseline, 2)
        row = dict(
            variant=Path(item["variant"]).name,
            matching=counts["matching"],
            attribution=instruction_attribution(item, diff),
            total=max(counts["original"], counts["current"], 1),
            delta=delta,
            residual_changed=not prior and residual_changed(item, diff),
            byte_match=item["byte_match"],
        )
        if prior:
            row["same_as"] = prior
        else:
            novel += 1
        if not prior or item["byte_match"] or patch == original:
            row["effect"] = (
                "exact"
                if item["byte_match"]
                else "improved"
                if delta > 0
                else "unchanged"
                if patch == original
                else "regressed"
                if delta < 0
                else "tie"
            )
            if item["first_mismatch"] != diff["first_mismatch"]:
                row["first"] = item["first_mismatch"]
            if patch != original:
                row["changes"] = patch_delta(before, patch)
            seen[patch] = row["variant"]
        rows.append(row)
    progress = any(row["byte_match"] or row["delta"] > 0 for row in rows)
    streak = plateau_streak(
        previous_streak,
        complete=complete and bool(rows),
        novel=novel,
        progress=progress,
    )
    repeated = streak >= 2
    return dict(
        next_action="review_exact"
        if any(row["byte_match"] for row in rows)
        else "require_new_evidence",
        variants=rows,
        distinct_diffs=len(distinct),
        new_diffs=novel,
        changed_residuals=sum(row["residual_changed"] for row in rows),
        plateau=not progress,
        plateau_streak=streak,
        repeated_plateau=repeated,
    )


def build_parser():
    parser = argparse.ArgumentParser(prog="lift family", description=__doc__)
    parser.add_argument("packet", type=Path)
    parser.add_argument(
        "--experiment",
        type=json_object,
        help="Measure selected candidate IDs from a pinned plan",
    )
    parser.add_argument("paths", nargs="*")
    parser.add_argument(
        "--variants",
        type=json_array,
        help="Array of {name, probe:{line,stage,cause,fix,why}, edits: [{start, end, replacement}]} on inclusive pinned lines (1-based); omit final newline",
    )
    parser.add_argument(
        "--compose",
        action="store_true",
        help="Measure only up to four independent pairs from previously measured --variants",
    )
    parser.add_argument("--probe-deadline", type=int, required=True)
    parser.add_argument("--retry-of")
    parser.add_argument("--check-only", action="store_true")
    return parser


def main(argv=None):
    parser = build_parser()
    args = parser.parse_args(argv)
    if args.experiment is not None:
        from harness.lift_experiments.service import experiment

        if (
            args.variants is not None
            or args.paths
            or args.compose
            or args.check_only
            or args.retry_of
        ):
            parser.error("experiment takes only plan and candidate identities")
        try:
            result = experiment(
                Path.cwd(),
                args.packet,
                args.experiment,
                args.probe_deadline,
                execute=True,
            )
            emit_json(result)
            return 0 if result["complete"] else 2
        except (OSError, ValueError, TypeError, KeyError) as error:
            parser.error(str(error))
    if (args.variants is not None) == bool(args.paths):
        parser.error("supply --variants or full variant paths")
    if args.compose and args.variants is None:
        parser.error("--compose requires previously measured --variants")
    args.batch_id = uuid4().hex
    packet = json.loads(scratch_file(args.packet))
    if "experiment_deadline" in packet:
        parser.error(
            "planned packet requires experiment.plan and experiment.candidates"
        )
    source = packet["diff"]["source"]
    selector = packet["gate"]["selector"]
    pin = packet["gate"]["input_generation"]["source"]
    if (
        packet["diff"]["selector"] != selector
        or packet["gate"]["bytes"] != "DIFFER"
        or packet["diff"]["byte_match"] is not False
        or packet["diff"]["compiler"]["source_sha256"] != pin
        or not source.startswith("src/bof3/")
    ):
        parser.error("expected one measured partial")
    try:
        previous, history = sweep_history(
            args.packet, packet, for_composition=args.compose
        )
        if history["sweep_totals"]["missing_diagnostics"]:
            parser.error("incomplete variant evidence; reconcile manually")
        totals = history["sweep_totals"]
        limit = packet.get("sweep_limit", 50)
        if type(limit) is not int or not 1 <= limit <= 50 or totals["batches"] >= limit:
            parser.error("Sweep limit reached; use final_gate")
        if (
            totals["failed"]
            or totals["unrun"]
            or any(row["effect"] == "exact" for row in history["measurements"])
        ):
            parser.error(
                "Packet already has a failure or an exact candidate; use final_gate"
            )
        if args.compose and (
            totals["batches"] != 1
            or totals["scored"] < 2
            or totals["failed"]
            or totals["unrun"]
        ):
            parser.error(
                "composition requires one complete batch with at least two measurements"
            )
        prior_sources = dict(packet.get("prior_sources", {}))
        prior_sources.update(
            (row["source_sha256"], row["shape"])
            for row in history["measurements"]
            if row["source_sha256"]
        )
        prior_sources.update(
            ("tokens:" + row["tokens_sha256"], row["shape"])
            for row in history["measurements"]
            if row.get("tokens_sha256")
        )
        generated = {}
        compositions = {}
        rejected = {}
        if args.variants is not None:
            generated = generate_variants(
                args.packet.parent,
                args.batch_id,
                source,
                pin,
                args.variants,
                prior_sources,
                rejected,
                compiler_evidence=packet.get("compiler_evidence"),
                compose_from=history["measurements"] if args.compose else None,
                compositions=compositions,
                deferred_pairs=packet.get("deferred_pairs", ()),
            )
            if not generated:
                emit_json(
                    dict(
                        next_action="require_new_evidence"
                        if packet.get("compiler_evidence")
                        else "final_gate",
                        exhausted=not bool(packet.get("compiler_evidence")),
                        sweeps_remaining=limit - totals["batches"],
                        guidance="No new source measured. Change the dependency, not the spelling."
                        if rejected
                        else "No independent pairs. Test a new individual dependency without compose.",
                        preflight_rejections=rejected,
                        variants=[],
                        new_diffs=0,
                    )
                )
                return 0
            args.paths = list(generated)
        try:
            failures = preflight(
                Path.cwd(), source, args.paths, pin, prior_sources, generated
            )
            if failures:
                discard_rejected(args.packet.parent, args.batch_id, generated, failures)
                for path, reason in failures.items():
                    name = Path(path).stem.removeprefix(args.batch_id + "-")
                    rejected[name] = reason
                    emit_warning(f"Skipped {name}: {reason}")
                    del generated[path]
                args.paths = list(generated)
        except (ValueError, OSError, subprocess.SubprocessError) as exc:
            if args.variants is not None:
                cleanup_generated(args.packet.parent, [args.batch_id])
            if isinstance(exc, subprocess.CalledProcessError):
                errors = list(
                    dict.fromkeys(
                        line for line in exc.stderr.splitlines() if "error:" in line
                    )
                )
                errors.sort(
                    key=lambda line: (
                        not ("undeclared" in line or "implicit declaration" in line)
                    )
                )
                raise ValueError(
                    "; ".join(errors[:2])[:360] or "syntax_check_failed"
                ) from exc
            raise
    except (
        ValueError,
        OSError,
        KeyError,
        TypeError,
        subprocess.SubprocessError,
    ) as error:
        parser.error(str(error))
    if args.check_only:
        return 0
    request = {
        "lift sweep": dict(
            selector=selector,
            source=source,
            baseline_sha256=pin,
            batch_id=args.batch_id,
            variants=args.paths,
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
    output = run_local(request)
    row = output.compact()
    probes = {}
    if packet.get("compiler_evidence") and generated and not args.compose:
        probes = {
            f"{args.batch_id}-{plan['name']}.c": plan["probe"]
            for plan in args.variants
            if plan["name"] not in rejected
        }
        row["probes"] = probes
    if args.compose and isinstance(row, dict):
        row["compositions"] = {
            name: pair for name, pair in compositions.items() if name not in rejected
        }
    encoded = json.dumps(
        [row], separators=(",", ":"), ensure_ascii=False, allow_nan=False
    ).encode()
    with response.open("xb") as stream:
        stream.write(encoded)
    payload = row.get("result") if isinstance(row, dict) else None
    if not isinstance(payload, dict) or not payload.get("batch"):
        parser.error(
            str(row.get("error") or "missing_batch")
            if isinstance(row, dict)
            else "invalid_envelope"
        )
    items = payload["variants"]
    batch = payload["batch"]
    counts = [batch.get(k) for k in ("scored", "failed", "unrun")]
    if (
        batch.get("id") != args.batch_id
        or batch.get("baseline_sha256") != pin
        or type(batch.get("submitted")) is not int
        or batch.get("submitted") != len(args.paths)
        or not all(type(n) is int and n >= 0 for n in counts)
        or sum(counts) != len(args.paths)
        or len(items) != counts[0]
        or [item["variant"] for item in items] != args.paths[: counts[0]]
    ):
        parser.error("sweep_identity_or_count_mismatch")
    try:
        for item in items:
            validate_measurement(item, packet["diff"])
            if generated and item["source_sha256"] != generated[item["variant"]]:
                raise ValueError("measured source differs from generated ownership")
    except (ValueError, KeyError, TypeError) as error:
        parser.error(str(error))
    summary = summarize_variants(
        items,
        packet["diff"],
        previous,
        packet.get("prior_classes", {}),
        previous_streak=totals["plateau_streak"],
        complete=not any(counts[1:]),
    )
    for result in summary["variants"]:
        if probe := probes.get(result["variant"]):
            result["prediction"] = prediction_result(probe, result["attribution"])
    if summary["plateau_streak"]:
        summary["guidance"] = (
            "Close this hypothesis, not the attempt. Change the dependency or target and sweep again in this packet."
        )
    if rejected:
        summary["preflight_rejections"] = rejected
    summary["sweep_batch"] = dict(
        **batch,
        exact_candidates=[item["variant"] for item in items if item["byte_match"]],
        response_path=str(response),
        response_sha256=hashlib.sha256(encoded).hexdigest(),
        retry_of=args.retry_of,
        carried=0,
    )
    if (
        packet.get("retain_improvement")
        and generated
        and not any(counts[1:])
        and not output.exit_code
        and not summary["sweep_batch"]["exact_candidates"]
    ):
        summary["sweep_batch"]["improved_candidates"] = [
            Path(item["variant"]).name
            for item in items
            if improved_partial(item, packet["diff"])
        ]
    summary["sweeps_remaining"] = limit - totals["batches"] - 1
    if (
        not summary["sweeps_remaining"]
        and not summary["sweep_batch"]["exact_candidates"]
    ):
        summary["next_action"] = "final_gate"
    emit_json(summary)
    if output.exit_code or any(counts[1:]):
        emit_error(row.get("error") or "incomplete_sweep")
        return output.exit_code or 2
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
