"""Shared helpers for the bof3-macros fast-path scripts.

Collapses the repetitive harness round-trips — ActionOutput envelope unwrapping,
selector normalization, recorded-candidate scanning and byte-repeat ranking — so
each script stays a thin, single-call bundle. Imported via sys.path by
macro-coverage.py and macro-preflight.py (sibling-module convention, as
lift-preflight.py imports psyco).
"""

from __future__ import annotations

import ast
import json
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[4]
HARNESS = ROOT / "bin" / "harness"


def run_harness(actions):
    """Pipe one JSON action array to bin/harness; return (stdout, stderr, rc)."""
    proc = subprocess.run(
        [str(HARNESS)],
        input=json.dumps(actions),
        capture_output=True,
        text=True,
    )
    return proc.stdout, proc.stderr, proc.returncode


def decode_envelope(envelope, stderr):
    """Unwrap one ActionOutput envelope dict into ``(ok, payload, detail)``."""
    if not isinstance(envelope, dict):
        return False, None, (stderr or "")[-300:]
    status = envelope.get("status")
    detail = envelope.get("detail")
    if status == "ok":
        result = envelope.get("result")
        return True, result if result is not None else envelope.get("stdout"), detail
    return False, envelope.get("stdout"), detail or (stderr or "")[-300:]


def decode_action(stdout, stderr):
    """Unwrap one ActionOutput envelope.

    Returns ``(ok, payload, detail)``. With ``decode_json`` the harness moves a
    valid stdout into ``result``; otherwise payload falls back to raw stdout text.
    """
    try:
        envelope = json.loads(stdout)
    except Exception:
        return False, None, (stderr or stdout)[-300:]
    if isinstance(envelope, list):
        envelope = envelope[0] if envelope else {}
    if not isinstance(envelope, dict):
        return False, None, (stderr or stdout)[-300:]
    return decode_envelope(envelope, stderr)


def decode_envelopes(stdout, stderr, count):
    """Decode a multi-action response into exactly ``count`` ordered results.

    The harness emits one envelope per action, in action order; short or
    unparseable responses pad with failures so callers always index safely.
    """
    try:
        envelopes = json.loads(stdout)
    except Exception:
        envelopes = []
    if not isinstance(envelopes, list):
        envelopes = [envelopes]
    if len(envelopes) < count:
        envelopes.extend([{}] * (count - len(envelopes)))
    return [decode_envelope(envelope, stderr) for envelope in envelopes[:count]]


def decode_request(request):
    """Run one harness action and decode its ActionOutput envelope."""
    stdout, stderr, _code = run_harness([request])
    return decode_action(stdout, stderr)


def macros_request(command, target, **fields):
    request = {"command": command, "target": target, "json": True, "decode_json": True}
    request.update(fields)
    return {"macros": request}


def split_selector(selector):
    """Return ``(target, address)`` for ``target@addr``; ``(None, None)`` otherwise."""
    if "@" in selector:
        target, address = selector.split("@", 1)
        return target, address
    return None, None


def normalize_selector(selector):
    """Canonical ``target@hexaddr`` for membership comparison (0x/case insensitive)."""
    if not isinstance(selector, str):
        return str(selector).strip().lower()
    target, address = split_selector(selector)
    if target is None:
        return selector.strip().lower()
    address = address.strip().lower()
    if address.startswith("0x"):
        address = address[2:]
    try:
        address = format(int(address, 16), "x")
    except ValueError:
        pass
    return f"{target.strip()}@{address}"


def _coerce_candidate(value):
    if isinstance(value, dict):
        return value
    if isinstance(value, str):
        text = value.strip()
        for loader in (json.loads, ast.literal_eval):
            try:
                parsed = loader(text)
            except Exception:
                continue
            if isinstance(parsed, dict):
                return parsed
    return None


LEDGER = ROOT / "out" / "macro-candidates.json"


def _lead_from_candidate(lane, candidate):
    members = candidate.get("members")
    if not isinstance(members, list) or not members:
        return None
    return {
        "lane": lane,
        "members": members,
        "shape": candidate.get("shape"),
        "targets": candidate.get("targets"),
    }


def ledger_candidates():
    """Recorded candidates from the repo-relative campaign ledger (default source)."""
    if not LEDGER.is_file():
        return []
    try:
        data = json.loads(LEDGER.read_text())
    except Exception:
        return []
    rows = data.get("candidates") if isinstance(data, dict) else data
    leads = []
    for row in rows or []:
        if not isinstance(row, dict):
            continue
        lead = _lead_from_candidate(row.get("lane"), row)
        if lead:
            leads.append(lead)
    return leads


def state_candidates(state_path):
    """Recorded candidates from every checkpoint finished-row in a state file."""
    if not state_path:
        return []
    try:
        data = json.loads(Path(state_path).read_text())
    except Exception:
        return []
    leads = []
    if not isinstance(data, dict):
        return leads
    for _key, value in data.items():
        if not isinstance(value, dict):
            continue
        for row in value.get("finished") or []:
            if not isinstance(row, dict):
                continue
            candidate = _coerce_candidate(row.get("candidate"))
            if not candidate:
                continue
            lead = _lead_from_candidate(row.get("lane"), candidate)
            if lead:
                leads.append(lead)
    return leads


def recorded_candidates(state_path):
    """Recorded candidate leads: the repo-relative ledger plus any --state file.

    A candidate is a recorded macro opportunity awaiting combiner resolution;
    membership in one is the fast-path coverage signal.
    """
    return ledger_candidates() + state_candidates(state_path)


def candidate_covers(leads, selector):
    """Return the lead whose recorded member set contains ``selector``."""
    target = normalize_selector(selector)
    for lead in leads:
        if any(normalize_selector(member) == target for member in lead.get("members") or []):
            return lead
    return None


def _member_selector(member):
    """Byte-repeat members are dicts carrying the selector under `function`."""
    if isinstance(member, dict):
        return member.get("function") or member.get("address") or ""
    return str(member)


def rank_families(records):
    """Rank byte-repeat families: instruction count desc, members desc, then id.

    Member dicts collapse to their function selectors so bundles stay compact.
    """
    rows = []
    for record in records or []:
        if not isinstance(record, dict):
            continue
        members = record.get("members") or []
        rows.append(
            {
                "id": record.get("id"),
                "kind": record.get("kind"),
                "instruction_count": record.get("instruction_count"),
                "members_count": len(members),
                "members": [_member_selector(member) for member in members],
                "pattern": record.get("pattern"),
                "evidence": record.get("evidence"),
                "target_scope": record.get("target_scope"),
            }
        )
    rows.sort(
        key=lambda row: (
            -(row["instruction_count"] or 0),
            -row["members_count"],
            str(row["id"] or ""),
        )
    )
    return rows
