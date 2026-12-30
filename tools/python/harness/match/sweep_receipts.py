from collections import Counter
import hashlib
import json
from pathlib import Path
import re

from harness.match._asm_diff_payload import first_instruction_mismatch, render_diff
from harness.match.output import INSTRUCTION_WINDOW_LIMIT, _align_rows
from harness.match.compiler_probes import prediction_result
from harness.common.directory import validate_repo_path
from harness.common.io import unique_object
from harness.common.files import atomic_write, read_file, safe_unlink


def token_fingerprint(text):
    from harness.common.lexicon import c_preprocessing_tokens

    if re.search(r"__LINE__|__COUNTER__|\\\r?\n|##", text):
        return None
    rows = [
        line if line.lstrip().startswith("#") else c_preprocessing_tokens(line)
        for line in text.splitlines()
        if line.strip()
    ]
    return hashlib.sha256(json.dumps(rows, separators=(",", ":")).encode()).hexdigest()


def scratch_file(path):
    if (
        not path.is_relative_to("out")
        or ".." in path.parts
        or path.parent.resolve() != path.parent.absolute()
    ):
        raise ValueError("expected a private packet directory under out/")
    return read_file(Path.cwd(), validate_repo_path(str(path)), max_bytes=16 << 20)


def cleanup_generated(directory, batch_ids, *, preserve=()):
    removed = 0
    for key in batch_ids:
        if not re.fullmatch("[a-f0-9]{32}", key):
            continue
        record = directory / f"{key}.generated.json"
        if not record.exists():
            continue
        for name, (device, inode, digest) in json.loads(scratch_file(record)).items():
            if not re.fullmatch(key + r"-[\w-]+\.c", name):
                raise ValueError("invalid generated variant path")
            if name in preserve:
                continue
            path = directory / name
            if not path.exists():
                continue
            data = scratch_file(path)
            if hashlib.sha256(data).hexdigest() != digest:
                raise ValueError(f"generated variant changed: {path}")
            quarantine = safe_unlink(
                Path.cwd(), str(path), expected=data, expected_identity=(device, inode)
            )
            if quarantine:
                Path(quarantine).unlink()
                removed += 1
    return removed


def baseline_patch(diff):
    rows = diff.get("instruction_window", diff["window"])["rows"]
    original = [row["original"] for row in rows if row["original"] is not None]
    current = [row["current"] for row in rows if row["current"] is not None]
    counts = diff["instruction_count"]
    if len(original) != counts["original"] or len(current) != counts["current"]:
        return None
    return render_diff(original, current)


def validate_measurement(item, diff):
    score = item["instruction_count"]
    original, current, matching = (
        score[k] for k in ("original", "current", "matching")
    )
    exact = item["byte_match"]
    if (
        item["selector"] != diff["selector"]
        or type(exact) is not bool
        or not isinstance(item["patch"], str)
        or not item["patch"]
        or not (
            item["first_mismatch"] is None or isinstance(item["first_mismatch"], dict)
        )
        or not isinstance(item["variant"], str)
        or not item["variant"]
        or any(type(n) is not int or n < 0 for n in (original, current, matching))
        or original != diff["instruction_count"]["original"]
        or matching > min(original, current)
        or type(score["match_percent"]) not in (int, float)
        or score["match_percent"]
        != (100.0 if exact else round(matching / max(original, current, 1) * 100, 2))
        or type(item["original_size"]) is not int
        or item["original_size"] != diff["original_size"]
        or type(item["current_size"]) is not int
        or item["current_size"] < 0
        or exact
        and (
            item["original_size"] <= 0
            or item["original_size"] % 4
            or item["current_size"] != item["original_size"]
        )
    ):
        raise ValueError("inconsistent sweep measurement")


def improved_partial(item, diff):
    return (
        not item["byte_match"]
        and 0
        < diff["original_size"]
        == diff["current_size"]
        == item["original_size"]
        == item["current_size"]
        and diff["instruction_count"]["match_percent"]
        < item["instruction_count"]["match_percent"]
        < 100
    )


def patched_instructions(original, patch):
    current = []
    cursor = 0
    for line in patch.splitlines()[2:]:
        if line.startswith("@@"):
            header = re.fullmatch(r"@@ -(\d{1,9})(?:,(\d+))? \+\d+(?:,\d+)? @@", line)
            if not header:
                return None
            start = int(header[1]) - (header[2] != "0")
            if not cursor <= start <= len(original):
                return None
            current.extend(original[cursor:start])
            cursor = start
        elif line.startswith((" ", "-", "+")) and line[1:].strip():
            if line[0] != "-":
                current.append(line[1:])
            if line[0] != "+":
                cursor += 1
        else:
            return None
    current.extend(original[cursor:])
    return current if render_diff(original, current) == patch else None


def _instruction_errors(original, current, evidence, rows=None):
    score = evidence["instruction_count"]
    if (
        len(original) != score["original"]
        or len(current) != score["current"]
        or score["match_percent"]
        != round(score["matching"] / max(len(original), len(current)) * 100, 2)
        or (evidence["byte_match"] and current != original)
        or evidence["original_size"] != len(original) * 4
        or evidence["current_size"] != len(current) * 4
        or first_instruction_mismatch(original, current) != evidence["first_mismatch"]
    ):
        return None
    aligned = _align_rows(original, current)
    if sum(not row.differs for row in aligned) != score["matching"]:
        return None
    if rows is not None and any(
        row["index"] != expected.index
        or row["original"] != expected.original
        or row["current"] != expected.current
        or row["differs"] is not expected.differs
        for row, expected in zip(rows, aligned, strict=True)
    ):
        return None
    errors = Counter()
    index = 0
    for row in aligned:
        if row.original is None:
            errors[-index - 1] += 1
        else:
            if row.differs:
                errors[index] += 1
            index += 1
    return errors


def instruction_attribution(item, diff):
    """Index target instructions from zero; extra instructions repeat -(boundary + 1)."""
    try:
        if any(
            evidence["instruction_count"][side] > INSTRUCTION_WINDOW_LIMIT
            for evidence in (diff, item)
            for side in ("original", "current")
        ):
            return None
        window = diff.get("instruction_window", diff["window"])
        rows = window["rows"]
        if len(rows) > 2 * INSTRUCTION_WINDOW_LIMIT:
            return None
        if "instruction_window" in diff and any(
            not 0 <= row["index"] < len(rows) or rows[row["index"]] != row
            for row in diff["window"]["rows"]
        ):
            return None
        if window["next_offset"] is not None or window["total"] != len(rows):
            return None
        original = [row["original"] for row in rows if row["original"] is not None]
        baseline = [row["current"] for row in rows if row["current"] is not None]
        if not original or any(
            not isinstance(line, str) or not line.strip()
            for line in original + baseline
        ):
            return None
        before = _instruction_errors(original, baseline, diff, rows)
        if before is None:
            return None
        current = patched_instructions(original, item["patch"])
        if current is None:
            return None
        after = _instruction_errors(original, current, item)
        if after is None:
            return None
        from harness.match.sweep_dependencies import dependency_change

        fixed, lost = (
            dependency_change(original, baseline, current)
            if len(original) == len(current)
            else (0, 0)
        )
        return dict(
            edges_fixed=fixed,
            edges_lost=lost,
            fixed=sorted((before - after).elements()),
            introduced=sorted((after - before).elements()),
            preserved=[
                i for i in range(len(original)) if i not in before and i not in after
            ],
        )
    except (KeyError, TypeError, ValueError, AttributeError):
        return None


def closer_instruction(target, before, after):
    if after == target:
        return True
    operands = []
    for instruction in (target, before, after):
        opcode, _, arguments = instruction.partition(" ")
        if opcode != target.partition(" ")[0] or not arguments:
            return False
        operands.append([part.strip() for part in arguments.split(",")])
    if len({len(parts) for parts in operands}) != 1:
        return False
    return operands[1] != operands[2] and all(
        new in (old, expected) for expected, old, new in zip(*operands)
    )


def residual_changed(item, diff):
    before = diff.get("first_mismatch")
    after = item.get("first_mismatch")
    if not before or not after or before == after or item["byte_match"]:
        return False
    counts = diff["instruction_count"]
    score = item["instruction_count"]
    if (
        score["matching"] < counts["matching"]
        or score["match_percent"] < counts["match_percent"]
        or abs(score["current"] - counts["original"])
        > abs(counts["current"] - counts["original"])
        or abs(item["current_size"] - diff["original_size"])
        > abs(diff["current_size"] - diff["original_size"])
    ):
        return False
    rows = diff.get("instruction_window", diff["window"])["rows"]
    original = [row["original"] for row in rows if row["original"] is not None]
    baseline = [row["current"] for row in rows if row["current"] is not None]
    if len(original) != counts["original"] or len(baseline) != counts["current"]:
        return False
    current = patched_instructions(original, item["patch"])
    if (
        current is None
        or len(current) != score["current"]
        or first_instruction_mismatch(original, baseline) != before
        or first_instruction_mismatch(original, current) != after
    ):
        return False
    pinned = _align_rows(original, baseline)
    aligned = _align_rows(original, current)
    if (
        len(pinned) != len(aligned)
        or sum(not row.differs for row in pinned) != counts["matching"]
        or sum(not row.differs for row in aligned) != score["matching"]
    ):
        return False
    improved = False
    for old, new in zip(pinned, aligned):
        if old.original != new.original:
            return False
        if old.current == new.current:
            continue
        if new.index == before["original_index"] == before["current_index"]:
            if not new.current or not closer_instruction(
                new.original, old.current, new.current
            ):
                return False
            improved = True
        elif new.differs:
            return False
    return improved


def composition_family(row):
    from harness.match.probe_selection import transformation_family

    name = row["shape"].removeprefix(row["batch"] + "-").removesuffix(".c")
    return None if re.fullmatch(r"compose-\d+", name) else transformation_family(name)


def _composition_families(sources, batches, measurements, ownership):
    if (
        len(batches) != 2
        or batches[0]["failed"]
        or batches[0]["unrun"]
        or len(measurements) != batches[0]["scored"]
        or not isinstance(sources, dict)
        or not sources
        or len(sources) != len(ownership)
    ):
        raise ValueError("unexpected composition batch")
    parents = {
        row["source_sha256"]: family
        for row in measurements
        if row["source_sha256"]
        and row["attribution"]
        and row["attribution"]["fixed"]
        and not row["attribution"]["introduced"]
        and not row.get("composed_from")
        and (family := composition_family(row))
    }
    families = {}
    seen = set()
    for candidate, pair in sources.items():
        name = f"{batches[-1]['id']}-{candidate}.c"
        if (
            not re.fullmatch(r"compose-[1-4]", candidate)
            or name not in ownership
            or ownership[name][-1] in parents
            or not isinstance(pair, list)
            or len(pair) != 2
            or pair[0] == pair[1]
            or any(not isinstance(key, str) or key not in parents for key in pair)
            or frozenset(pair) in seen
        ):
            raise ValueError("unexpected composition sources")
        seen.add(frozenset(pair))
        families[name] = sorted(parents[key] for key in pair)
    return families


def plateau_streak(previous, *, complete, novel, progress):
    return previous + 1 if complete and not novel and not progress else 0


def sweep_history(path, packet, *, for_composition=False):
    counts = dict.fromkeys(("submitted", "scored", "failed", "unrun"), 0)
    receipts = sorted(
        path.parent.glob("*.response.json"), key=lambda p: p.lstat().st_mtime_ns
    )
    diff = packet.get("diff")
    if diff is None:
        if packet.get("route") != "lift" or for_composition or receipts:
            raise ValueError("unlifted intake cannot have sweep results")
        best = None
    else:
        pin = packet["gate"]["input_generation"]["source"]
        selector = packet["gate"]["selector"]
        if diff["selector"] != selector:
            raise ValueError("packet selector mismatch")
        original = baseline_patch(diff)
        best = diff["instruction_count"]["match_percent"]
    patches = {}
    inherited = packet.get("prior_classes", {})
    batches = []
    diagnostics = 0
    streak = 0
    measurements = []
    for receipt in receipts:
        raw = scratch_file(receipt)
        [row] = json.loads(raw, object_pairs_hook=unique_object)
        batch = row["result"]["batch"]
        if (
            not re.fullmatch("[a-f0-9]{32}", batch["id"])
            or receipt.name != batch["id"] + ".response.json"
            or batch["baseline_sha256"] != pin
        ):
            raise ValueError(f"unexpected sweep identity: {receipt}")
        if (
            any(type(batch[k]) is not int or batch[k] < 0 for k in counts)
            or batch["submitted"] != batch["scored"] + batch["failed"] + batch["unrun"]
        ):
            raise ValueError(f"inconsistent sweep counts: {receipt}")
        for key in counts:
            counts[key] += batch[key]
        batches.append(
            dict(
                batch,
                response_path=str(receipt),
                response_sha256=hashlib.sha256(raw).hexdigest(),
            )
        )
        if (
            (for_composition or packet.get("retain_improvement"))
            and not (batch["failed"] or batch["unrun"])
            and (row.get("exit_code") != 0 or row["result"].get("retained") is not None)
        ):
            raise ValueError("expected a successful non-retaining sweep receipt")
        items = row["result"]["variants"]
        if len(items) > batch["scored"]:
            raise ValueError(f"excess diagnostics: {receipt}")
        record = receipt.with_name(batch["id"] + ".generated.json")
        ownership = {}
        if record.exists():
            ownership = json.loads(
                scratch_file(record), object_pairs_hook=unique_object
            )
            if (
                len(ownership) != batch["submitted"]
                or [item["variant"] for item in items]
                != [str(path.parent / name) for name in ownership][: len(items)]
                or any(
                    not re.fullmatch(batch["id"] + r"-[\w-]+\.c", name)
                    or not re.fullmatch("[a-f0-9]{64}", digest)
                    for name, (_, _, digest) in ownership.items()
                )
            ):
                raise ValueError(f"unexpected generated variants: {receipt}")
        compositions = (
            _composition_families(row["compositions"], batches, measurements, ownership)
            if "compositions" in row
            else {}
        )
        novel = False
        for item in items:
            validate_measurement(item, packet["diff"])
            diagnostics += 1
            name = Path(item["variant"]).name
            digest = ownership.get(name, [None])[-1]
            if (
                (compositions or packet.get("retain_improvement"))
                and digest
                and item.get("source_sha256") != digest
            ):
                raise ValueError("measured source differs from generated ownership")
            score = item["instruction_count"]
            key = hashlib.sha256(item["patch"].encode()).hexdigest()
            repeated = (
                item["patch"] == original
                or key in inherited
                or item["patch"] in patches
            )
            novel |= not repeated
            measurements.append(
                dict(
                    batch=batch["id"],
                    shape=name,
                    source_sha256=digest,
                    tokens_sha256=item.get("tokens_sha256"),
                    **(
                        dict(
                            instruction_count=score,
                            current_size=item["current_size"],
                            original_size=item["original_size"],
                            byte_match=item["byte_match"],
                        )
                        if packet.get("retain_improvement")
                        else {}
                    ),
                    match_percent=score["match_percent"],
                    assembly_class=key,
                    attribution=instruction_attribution(item, packet["diff"])
                    if not digest or item.get("source_sha256") == digest
                    else None,
                    residual_changed=not repeated
                    and residual_changed(item, packet["diff"]),
                    effect=(
                        "exact"
                        if item["byte_match"]
                        else "repeat"
                        if repeated
                        else "improved"
                        if score["match_percent"]
                        > packet["diff"]["instruction_count"]["match_percent"]
                        else "changed-first"
                        if item["first_mismatch"] != packet["diff"]["first_mismatch"]
                        else "same-first"
                    ),
                    measured=f"{score['matching']}/{max(score['original'], score['current'], 1)} ({score['match_percent']}%)",
                )
            )
            if probe := row.get("probes", {}).get(name):
                measurements[-1].update(
                    probe=probe,
                    prediction=prediction_result(
                        probe, measurements[-1]["attribution"]
                    ),
                )
            if compositions:
                measurements[-1]["composed_from"] = compositions[name]
            best = max(best, item["instruction_count"]["match_percent"])
            patches.setdefault(item["patch"], f"{batch['id']}/{name}")
        streak = plateau_streak(
            streak,
            complete=bool(items) and len(items) == batch["submitted"],
            novel=novel,
            progress=any(
                item["byte_match"]
                or item["instruction_count"]["match_percent"]
                > packet["diff"]["instruction_count"]["match_percent"]
                for item in items
            ),
        )
    complete = diagnostics == counts["scored"]
    totals = dict(
        counts,
        batches=len(batches),
        plateau_streak=streak,
        repeated_plateau=streak >= 2,
        changed_residuals=sum(row["residual_changed"] for row in measurements),
        distinct_diffs=len(patches) if complete else None,
        best_including_baseline=best if complete else None,
        missing_diagnostics=counts["scored"] - diagnostics,
    )
    return patches, dict(
        sweep_batches=batches, sweep_totals=totals, measurements=measurements
    )


def _campaign_misses(base, packet):
    gate = packet["gate"]
    target, address = gate["selector"].split("@")
    suffix = target.removeprefix("emi/").replace("/", "-")
    folder = Path("out/lift-batches")
    if folder.resolve() != folder.absolute():
        raise ValueError("unexpected campaign directory")
    paths = sorted(
        folder.glob(f"*-{suffix}-{address}.md"),
        key=lambda path: path.lstat().st_mtime_ns,
        reverse=True,
    )
    for path in paths[:12]:
        if path == Path(base + ".md"):
            continue
        try:
            report = json.loads(scratch_file(path), object_pairs_hook=unique_object)
            if report["selector"] != gate["selector"]:
                continue
            for entry in reversed(report["history"][-5:]):
                result = entry["result"]
                if result["input_generation"] != gate["input_generation"]:
                    continue
                evidence = Path(entry["measured_report"])
                if not re.fullmatch(
                    r"out/lane-[\w-]+/measured-[a-f0-9]+-\d+\.json", str(evidence)
                ):
                    continue
                measured = json.loads(
                    scratch_file(evidence), object_pairs_hook=unique_object
                )
                final = measured["final_gate"]["gate"]
                if (
                    measured["baseline"] != gate["input_generation"]
                    or final["input_generation"] != gate["input_generation"]
                    or final["selector"] != gate["selector"]
                    or measured["source_path"] != packet["diff"]["source"]
                    or measured["sweep_totals"]["missing_diagnostics"]
                ):
                    continue
                valid = {
                    b["id"]
                    for b in measured["sweep_batches"]
                    if not b["failed"] and not b["unrun"]
                }
                for row in measured["measurements"]:
                    if (
                        row["batch"] in valid
                        and row["match_percent"] <= gate["score"]
                        and re.fullmatch(r"[a-f0-9]{64}", row["assembly_class"])
                        and re.fullmatch(r"[a-f0-9]{64}", row["source_sha256"])
                        and re.fullmatch(r"[\w-]+\.c", row["shape"])
                    ):
                        yield row
        except (FileNotFoundError, ValueError, KeyError, TypeError):
            continue


def retry_context(directory, packet):
    base, number = directory.rsplit("-attempt-", 1)
    prior = None
    if int(number) > 1:
        prior = _prior_attempt(base, number, packet)
    classes = {}
    sources = {}
    equivalents = {}
    history = [] if prior is None else _attempt_measurements(prior, packet)
    for row in history:
        _remember_shape(row, classes, sources, equivalents)
    recent = {}
    feedback = Counter()
    for row in reversed(history):
        if probe := row.get("probe"):
            feedback[
                (
                    probe["line"],
                    probe["stage"],
                    probe["cause"],
                    probe["fix"],
                    row["prediction"],
                )
            ] += 1
    if feedback:
        packet["probe_feedback"] = [
            f"L{line} {stage}/{cause} target {fix}: {result} x{count}"
            for (line, stage, cause, fix, result), count in feedback.most_common(3)
        ]
    for row in _campaign_misses(base, packet):
        if row["source_sha256"] in sources:
            continue
        name = _remember_shape(row, classes, sources, equivalents)
        recent.setdefault(row["assembly_class"], []).append(name)
        if len(sources) >= 1024:
            break
    if recent:
        groups = sorted(recent.values(), key=len, reverse=True)
        packet["campaign_memory"] = dict(
            misses=sum(map(len, groups)),
            distinct=len(groups),
            equivalent_shapes=[
                [name[:36] for name in group[:3]] for group in groups[:4]
            ],
        )
    if history or recent:
        packet.update(prior_classes=classes, prior_sources=sources)
    if prior is None:
        return None
    return _retry_summary(prior, classes, equivalents)


def _prior_attempt(base, number, packet):
    prior = json.loads(scratch_file(Path(base + ".md")))
    if (
        prior["attempt"] != int(number) - 1
        or prior["selector"] != packet["gate"]["selector"]
    ):
        raise ValueError("prior attempt identity mismatch")
    last = prior["results"][0]
    if last["input_generation"] != packet["gate"]["input_generation"]:
        raise ValueError("retry inputs changed; reconcile before probing")
    if (
        hashlib.sha256(scratch_file(Path(last["snapshot_path"]))).hexdigest()
        != last["source_sha256"]
    ):
        raise ValueError("retained snapshot drift")
    return prior


def _attempt_measurements(prior, packet):
    history = []
    for entry in prior["history"]:
        measured = json.loads(
            scratch_file(Path(entry["measured_report"])),
            object_pairs_hook=unique_object,
        )
        if (
            measured["final_gate"]["gate"]["selector"] != packet["gate"]["selector"]
            or measured["source_path"] != packet["diff"]["source"]
        ):
            raise ValueError("foreign measured history")
        if measured["baseline"] != packet["gate"]["input_generation"]:
            continue
        valid = {
            batch["id"]
            for batch in measured["sweep_batches"]
            if not batch["failed"] and not batch["unrun"]
        }
        history.extend(row for row in measured["measurements"] if row["batch"] in valid)
    return history


def _remember_shape(row, classes, sources, equivalents):
    name = row["shape"].removeprefix(row["batch"] + "-").removesuffix(".c")
    representative = classes.setdefault(row["assembly_class"], name)
    if representative != name:
        equivalents.setdefault(representative, []).append(name)
    if row.get("tokens_sha256"):
        sources["tokens:" + row["tokens_sha256"]] = representative
    if row.get("source_sha256"):
        sources[row["source_sha256"]] = name
    return name


def _retry_summary(prior, classes, equivalents):
    last = prior["results"][0]
    outcomes = [
        dict(
            attempt=row["attempt"],
            shape=row["shape"].removeprefix(row["batch"] + "-")[:80],
            score=row["match_percent"],
            effect=row["effect"],
            disposition=row["disposition"],
        )
        for row in prior["ledger"]
        if row.get("batch")
    ]
    return dict(
        best=sorted(outcomes, key=lambda x: -x["score"])[:5],
        misses=[row for row in outcomes if row["effect"] not in ("improved", "exact")][
            -8:
        ],
        proposal=last["next_fix"],
        retained_scores=[entry["result"]["score"] for entry in prior["history"]],
        previous_attempts=[
            dict(
                attempt=e["attempt"],
                hypotheses=e["findings"]["hypotheses"][:240],
                residual=e["result"]["residual"][:180],
            )
            for e in prior["history"]
        ],
        closed_shapes=list(classes.values())[:8],
        same_assembly={
            name: names[:3] for name, names in list(equivalents.items())[:3]
        },
        distinct=len(classes),
    )


def validate_findings(findings):
    if (
        not isinstance(findings, dict)
        or "next_fix" not in findings
        or (
            findings["next_fix"] is not None
            and not isinstance(findings["next_fix"], str)
        )
        or not all(
            isinstance(findings.get(k), str) and findings[k].strip()
            for k in ("residual", "symbols", "types", "hypotheses")
        )
    ):
        raise ValueError("expected residual, symbols, types and hypotheses strings")


def lane_report(directory, fields, measured, findings):
    member = fields["final_gate"]["gate"]
    selector = member["selector"]
    target, address = selector.split("@")
    base, number = directory.rsplit("-attempt-", 1)
    attempt = int(number)
    suffix = "-" + target.removeprefix("emi/").replace("/", "-") + "-"
    lane, sep, raw_address = Path(base).name.rpartition(suffix)
    if not sep or not lane or raw_address.lower().removeprefix("0x") != address:
        raise ValueError("report path does not match selector")
    path = Path(base + ".md")
    original = scratch_file(path) if path.exists() else None
    prior = json.loads(original) if original is not None else {}
    if prior and (
        prior["lane"] != lane
        or prior["selector"] != selector
        or prior["attempt"] != attempt - 1
    ):
        raise ValueError("prior report identity or attempt mismatch")
    if attempt > 1 and not prior:
        raise ValueError("missing prior report")
    exact = fields["final_gate"]["passed"]
    pin = member["input_generation"]["source"]
    score = member["score"]
    validate_findings(findings)
    if type(score) not in (float, int) or not 0 <= score <= 100:
        raise ValueError("invalid gate score")
    if fields["sweep_totals"]["missing_diagnostics"]:
        raise ValueError("incomplete variant evidence; reconcile manually")
    gate = dict(
        member,
        verdict="PASS" if exact else "FAIL",
        diff_check=fields["final_gate"]["diff_check"],
    )
    result = dict(
        selector=selector,
        outcome="exact" if exact else "partial",
        gate=gate,
        score=score,
        source_path=fields["source_path"],
        source_sha256=pin,
        snapshot_path=fields["snapshot_path"],
        input_generation=member["input_generation"],
        residual="none" if exact else findings["residual"],
        symbols=findings["symbols"],
        next_fix=findings.get("next_fix"),
    )
    promotion = fields.get("promotion")
    if promotion:
        result["promotion"] = promotion
    ledger = prior.get("ledger", [])
    recorded = {row["batch"] for row in ledger if "batch" in row}
    for row in fields["measurements"]:
        if row["batch"] not in recorded:
            if promotion and row["shape"] == promotion["variant"]:
                row = dict(row, retained_sha256=pin)
            ledger.append(
                dict(
                    row,
                    attempt=attempt,
                    disposition="retained"
                    if row.get("retained_sha256", row["source_sha256"]) == pin
                    else "reverted",
                )
            )
    history = prior.get("history", [])
    history.append(
        dict(
            attempt=attempt,
            measured_report=str(measured),
            findings=findings,
            result=result,
        )
    )
    report = dict(
        lane=lane,
        target=target,
        selector=selector,
        attempt=attempt,
        results=[result],
        baseline=prior.get("baseline", fields["baseline_evidence"]),
        ledger=ledger,
        ledger_count=len(ledger),
        history=history,
        measured_report=str(measured),
        packet=fields["packet"],
        sweep_totals=fields["sweep_totals"],
    )
    atomic_write(
        Path.cwd(),
        str(path),
        json.dumps(report, indent=2).encode() + b"\n",
        expected=original,
    )
    handoff = result
    if not exact and not promotion:
        handoff = {
            k: result[k]
            for k in (
                "selector",
                "outcome",
                "score",
                "source_path",
                "source_sha256",
                "snapshot_path",
            )
        }
        handoff["gate"] = {
            k: gate[k] for k in ("bytes", "exit_code", "verdict", "diff_check")
        }
        handoff["residual"] = (
            result["residual"]
            if len(result["residual"]) <= 180
            else "See measured report"
        )
        proposal = result["next_fix"]
        handoff["next_fix"] = (
            proposal
            if proposal
            and len(proposal) <= 480
            and (
                fields["sweep_totals"].get("scored")
                or (
                    not fields["sweep_batches"]
                    and fields["baseline"] == member["input_generation"]
                )
                or (
                    attempt == 1
                    and fields["baseline"] is None
                    and not fields["sweep_batches"]
                )
            )
            else None
        )
        if proposal and not handoff["next_fix"]:
            handoff["review_required"] = (
                "No scored sweep or oversized proposal; see retained report"
            )
    return dict(
        lane=lane,
        target=target,
        results=[handoff],
        report_path=str(path),
        ledger_count=len(ledger),
        measured_report=str(measured),
        sweep_totals=fields["sweep_totals"],
    )
