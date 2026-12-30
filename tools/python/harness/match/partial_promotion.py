from contextlib import contextmanager, nullcontext
import hashlib
import json
from pathlib import Path
import re

from harness.common.files import (
    atomic_write,
    publish_verified_bytes,
    read_file,
    restore_quarantined,
    safe_unlink,
)
from harness.common.io import unique_object
from harness.common.lexicon import c_preprocessing_tokens, mask_c_text
from harness.domain.functions import parse_function_records, select_lift_metadata
from harness.domain.policy import validate_matching_text
from harness.domain.registry import resolve_function
from harness.domain.tags import (
    _set_single_tag_line,
    canonical_exact_progress,
    parse_progress_tags,
)
from harness.match.sweep_receipts import improved_partial, scratch_file


def _progress_source(candidate, ref, score, residual):
    exact = score == 100
    status = "exact" if exact else "partial"
    if exact:
        residual = "none"
    elif (
        residual.strip().lower() == "none"
        or not residual.isprintable()
        or re.search(r"\*/|/\*|@\w|\\|\?\?/", residual)
    ):
        raise ValueError("expected a single safe residual comment line")
    text = candidate.decode()
    record = _owned_record(text, ref)
    metadata = record.metadata
    if exact and re.search(r"@status\s+exact\b", metadata):
        metadata, _ = canonical_exact_progress(metadata)
    if not parse_progress_tags(metadata):
        raise ValueError("missing progress metadata")
    changed = re.sub(
        r"(?m)^([ \t]*\*[ \t]*@residual\b)(?:(?!\*/)[^\r\n])*"
        r"(?:\r?\n[ \t]*\*[ \t]+(?![ \t@\r\n])(?:(?!\*/)[^\r\n])*)*",
        r"\1",
        metadata,
    )
    for tag, value in (
        ("status", status),
        ("match", f"{score:.2f}"),
        ("residual", residual),
    ):
        changed, present = _set_single_tag_line(changed, tag, value)
        if not present:
            raise ValueError(f"missing @{tag} comment line")
    updated = text[: record.metadata_start] + changed + text[record.metadata_end :]
    if parse_progress_tags(select_lift_metadata(updated, ref.address)) != (
        status,
        score,
        residual,
    ) or c_preprocessing_tokens(updated) != c_preprocessing_tokens(text):
        raise ValueError("progress update changed source or failed validation")
    validate_matching_text(updated)
    return updated.encode()


def _owned_record(text, ref):
    records = [
        record
        for record in parse_function_records(text, validate_progress=False)
        if record.address == ref.address and record.kind == "function"
    ]
    if len(records) != 1:
        raise ValueError("expected one owned function")
    return records[0]


def _generated_source(directory, row):
    name = row["shape"]
    path = directory / name
    record = directory / (row["batch"] + ".generated.json")
    device, inode, digest = json.loads(
        scratch_file(record), object_pairs_hook=unique_object
    )[name]
    candidate = scratch_file(path)
    info = path.lstat()
    if (
        info.st_nlink != 1
        or (info.st_dev, info.st_ino) != (device, inode)
        or digest != row["source_sha256"]
        or hashlib.sha256(candidate).hexdigest() != digest
    ):
        raise ValueError("selected variant ownership changed")
    return candidate


@contextmanager
def exact_progress(root, ref, directory, baseline, history):
    source = baseline["diff"]["source"]
    if resolve_function(root, ref).source != root / source:
        raise ValueError("exact source ownership changed")
    original = read_file(root, source, max_bytes=4 << 20)
    if (
        hashlib.sha256(original).hexdigest()
        == baseline["gate"]["input_generation"]["source"]
    ):
        yield None
        return
    text = original.decode()
    live = _owned_record(text, ref)
    for row in history["measurements"]:
        if row["effect"] != "exact" or not row["source_sha256"]:
            continue
        candidate = _generated_source(directory, row).decode()
        measured = _owned_record(candidate, ref)
        if (
            text[: live.metadata_start] == candidate[: measured.metadata_start]
            and text[live.metadata_end :] == candidate[measured.metadata_end :]
        ):
            break
    else:
        raise ValueError("live source differs from measured exact candidates")
    updated = _progress_source(original, ref, 100, "none")
    digest = hashlib.sha256(updated).hexdigest()
    row["retained_sha256"] = digest
    with (
        installed_source(root, source, original, updated)
        if updated != original
        else nullcontext()
    ):
        yield digest


def select_improvement(root, ref, args, baseline, live, history):
    gate = live["gate"]
    diff = baseline["diff"]
    source = diff["source"]
    totals = history["sweep_totals"]
    if (
        live["passed"]
        or gate != baseline["gate"]
        or resolve_function(root, ref).source != root / source
        or not re.fullmatch(r"src/bof3/[\w/-]+\.c", source)
        or gate["evidence"]["metadata"]["exit_code"] != 0
        or any(
            diff[k] != gate["evidence"][k]
            for k in ("instruction_count", "original_size", "current_size")
        )
        or diff["compiler"]["source_sha256"] != gate["input_generation"]["source"]
        or gate["score"] != diff["instruction_count"]["match_percent"]
        or totals["missing_diagnostics"]
        or totals["failed"]
        or totals["unrun"]
        or any(row["byte_match"] for row in history["measurements"])
    ):
        raise ValueError(
            "promotion requires a complete partial sweep and unchanged live baseline"
        )
    name = args.findings["variant"]
    if "experiment_deadline" in baseline:
        from harness.lift_experiments.service import Session

        session = Session.model_validate_json(
            scratch_file(args.packet.with_name("experiment.json"))
        )
        best = session.attempt.best
        if (
            session.blocked
            or not best
            or best.outcome.byte_match
            or session.packet_digest
            != hashlib.sha256(scratch_file(args.packet)).hexdigest()
            or len(session.attempt.batches) != totals["batches"]
            or len(session.attempt.observations) != totals["scored"]
            or not name.endswith(f"-{best.candidate.identity}.c")
        ):
            raise ValueError("expected the best completed planned partial")
    selected = [row for row in history["measurements"] if row["shape"] == name]
    if (
        len(selected) != 1
        or not selected[0]["source_sha256"]
        or not improved_partial(selected[0], diff)
    ):
        raise ValueError("variant must name one generated same-size improved partial")
    row = selected[0]
    candidate = _generated_source(args.packet.parent, row)
    digest = row["source_sha256"]
    if "experiment_deadline" in baseline:
        from harness.lift_experiments.evidence import Evidence
        from harness.lift_experiments.transformations import Transformations
        from harness.lift_experiments.eligibility import Eligibility

        evidence = Evidence.from_packet(root, baseline)
        forms = Transformations(
            scratch_file(args.packet.with_name("baseline.c")).decode(), evidence
        )
        screened = Eligibility(
            forms, prior=lambda _: False, review=session.reviewer(root)
        ).screen((best.candidate.proposal,))
        if (
            not screened.eligible
            or screened.eligible[0].identity != best.candidate.identity
            or screened.eligible[0].source != digest
            or row["assembly_class"] != best.outcome.assembly
            or row["instruction_count"]["matching"] != best.outcome.matching
        ):
            raise ValueError("planned candidate evidence differs from measured source")
    updated = _progress_source(
        candidate, ref, row["match_percent"], args.findings["residual"]
    )
    original = read_file(root, source, max_bytes=4 << 20)
    if (root / source).lstat().st_nlink != 1 or hashlib.sha256(
        original
    ).hexdigest() != gate["input_generation"]["source"]:
        raise ValueError("baseline source drift")
    before, after = (
        parse_function_records(data.decode()) for data in (original, candidate)
    )
    if (
        len(before) != 1
        or len(after) != 1
        or any(
            record.address != ref.address or record.kind != "function"
            for record in (*before, *after)
        )
    ):
        raise ValueError("partial retention requires one ordinary owned function")

    def outside_body(content, record):
        text = content.decode()
        opening = mask_c_text(text).index(
            "{", record.implementation_start, record.implementation_end
        )
        return text[:opening], text[record.implementation_end :]

    if outside_body(original, before[0]) != outside_body(candidate, after[0]):
        raise ValueError(
            "partial retention cannot change declarations, ABI or metadata"
        )
    snapshot = Path(args.snapshot_dir) / "baseline" / source
    if snapshot.exists():
        if scratch_file(snapshot) != original:
            raise ValueError("baseline snapshot conflict")
    else:
        atomic_write(root, str(snapshot), original, exclusive=True)
    history["promotion"] = dict(
        variant=name,
        source_sha256=digest,
        retained_sha256=hashlib.sha256(updated).hexdigest(),
        baseline_snapshot_path=str(snapshot),
    )
    return row, original, updated


@contextmanager
def installed_source(root, source, original, updated):
    backup, identity = publish_verified_bytes(root, source, updated, expected=original)
    try:
        yield
    except BaseException:
        displaced = safe_unlink(
            root, source, expected=updated, expected_identity=identity
        )
        restore_quarantined(root, source, backup, expected=original)
        (root / displaced).unlink()
        raise
    else:
        (root / backup).unlink()


def verify_partial(data, expected, row):
    gate = data["gate"]
    evidence = gate["evidence"]
    metadata = evidence["metadata"]
    if (
        data["passed"]
        or gate["input_generation"] != expected
        or gate["score"] != row["match_percent"]
        or any(
            evidence[k] != row[k]
            for k in ("instruction_count", "original_size", "current_size")
        )
        or metadata["exit_code"] != 0
        or metadata["status"] != "agrees"
        or metadata["declared_status"] != "partial"
        or metadata["declared_match"] != gate["score"]
        or metadata["measured_match_percent"] != gate["score"]
        or metadata["findings"]
    ):
        raise ValueError("retained gate does not verify selected partial")
