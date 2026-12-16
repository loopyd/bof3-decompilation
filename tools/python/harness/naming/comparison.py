"""Compare native views, program identities and saved naming measurements."""

from __future__ import annotations

import json
from pathlib import Path
import re

from harness.domain.ids import parse_function_id


def program_facts(
    descriptions: list[dict], root: Path, *, mapped_owners=False
) -> list[dict]:
    """Compare programs while retaining separate private-workspace identities."""
    values = json.loads(json.dumps(descriptions))
    for value in values:
        for container, key in (
            (value["roots"], "repository"),
            (value["nodes"], str(root)),
        ):
            # The sandbox root is deliberately a fresh directory in each phase.
            # Every program/input node below it retains its full identity/content.
            container[key].pop("identity")
        if mapped_owners:
            # The user namespace maps host owners that are not in its ID map.
            # Preserve device, inode, type, links, timestamps and content.
            identities = [value["roots"]["external"]["identity"]]
            identities.extend(
                node["identity"]
                for node in value["nodes"].values()
                if "identity" in node
            )
            for identity in identities:
                del identity[3:5]
    return values


def companion_coverage(pre, post):
    """Keep support build obligations for either phase, without claiming a build."""
    coverage = {}
    for phase, result in (("pre", pre), ("post", post)):
        for row in result["companion_build_coverage"]:
            target, source = row["target"], row["source"]
            item = coverage.setdefault(
                (target, source),
                {
                    "target": target,
                    "source": source,
                    "required_check": row["required_check"],
                    "phases": {},
                },
            )
            item["phases"][phase] = {"profile": row.get("profile")}
            profiles = item["phases"]
            if len(profiles) == 2 and profiles["pre"] != profiles["post"]:
                raise ValueError(
                    f"preservation support build profile changed: {source}"
                )
    return list(coverage.values())


def compare_view(root, pre, post, records, names, *, prospective=False, moves=None):
    moves = moves or {}
    if any(
        pre[key] != post[key]
        for key in (
            "inspection_unavailable",
            "environment_sha256",
            "tools",
        )
    ):
        raise ValueError(
            "preservation coverage, environment, profiles or tools changed"
        )
    if program_facts(pre["programs"], root) != program_facts(post["programs"], root):
        raise ValueError("preservation native program inputs changed")
    before = {row["selector"]: row for row in pre["records"]}
    after = {row["selector"]: row for row in post["records"]}
    current = {str(parse_function_id(row["selector"])): row for row in records}
    if (
        len(before) != len(pre["records"])
        or len(after) != len(post["records"])
        or before.keys() != after.keys()
        or (not prospective and after.keys() != current.keys())
    ):
        raise ValueError(
            "preservation native coverage differs from current naming check"
        )
    outcomes, blockers = [], []
    fields = (
        "original_size",
        "current_size",
        "size_delta",
        "byte_match",
        "exact_match",
        "instruction_count",
        "first_mismatch",
        "function_image",
    )
    for selector, first in before.items():
        last = after[selector]
        a, b = first["payload"], last["payload"]
        old_profile = dict(first["profile"])
        if moves:
            old_profile["arguments"] = [
                str(root / moves[str(Path(arg).relative_to(root))])
                if Path(arg).is_absolute()
                and Path(arg).is_relative_to(root)
                and str(Path(arg).relative_to(root)) in moves
                else arg
                for arg in old_profile["arguments"]
            ]
        expected_claim = dict(first["claim"])
        if prospective and names and expected_claim.get("behavior"):
            mapping = dict(names)
            expected_claim["behavior"] = re.sub(
                r"\b[A-Za-z_]\w*\b",
                lambda token: mapping.get(token.group(), token.group()),
                expected_claim["behavior"],
            )
        _field_diff = [
            key
            for key in fields
            if key not in a or key not in b or a[key] != b[key]
        ]
        _failed = {
            "profile": old_profile != last["profile"],
            "claim": expected_claim != last["claim"],
            "progress_text": first["progress_text"] != last["progress_text"],
            "claim_vs_current": not prospective
            and last["claim"] != current[selector]["claim"],
            "payload_fields": _field_diff,
        }
        if any(_failed.values()):
            _detail = {
                key: value
                for key, value in _failed.items()
                if value is True or value
            }
            if _detail.get("payload_fields"):
                _detail["payload_field_values"] = {
                    key: (a.get(key), b.get(key))
                    for key in _failed["payload_fields"]
                }
            if _failed["claim"]:
                _detail["claim_diff"] = {
                    key: (expected_claim.get(key), last["claim"].get(key))
                    for key in sorted(set(expected_claim) | set(last["claim"]))
                    if expected_claim.get(key) != last["claim"].get(key)
                }
            raise ValueError(
                "preservation code, profile, progress metadata or mismatch evidence "
                f"changed; selector={selector!r} failed={_detail!r}"
            )
        expected = a["function"]
        for old, new in names:
            if expected == old:
                expected = new
        if b["function"] != expected:
            raise ValueError("preservation emitted symbol does not follow transactions")
        if prospective:
            measurement = {"match_percent": b["instruction_count"]["match_percent"]}
        else:
            measurement = current[selector]["measurement"]
        if not prospective and (
            measurement.get("state") != "live"
            or any(
                b[key] != measurement[key]
                for key in ("original_size", "current_size", "instruction_count")
            )
            or b["instruction_count"]["match_percent"] != measurement["match_percent"]
            or measurement["status"] != ("exact" if b["exact_match"] else "partial")
        ):
            raise ValueError("preservation native result differs from current check")
        claim = last["claim"]
        if (
            claim["status"] not in ("exact", "partial")
            or claim["match_percent"] is None
        ):
            raise ValueError(
                "preservation requires a complete exact or partial progress claim"
            )
        mismatch = (
            bool(b["exact_match"]) != (claim["status"] == "exact")
            or abs(claim["match_percent"] - measurement["match_percent"]) > 0.005
        )
        outcome = (
            "preserved-progress-mismatch"
            if mismatch
            else "exact"
            if b["exact_match"]
            else "preserved-partial"
        )
        if mismatch:
            blockers.append(
                {
                    "selector": selector,
                    "code": "progress",
                    "status": "failed",
                    "message": "unchanged progress claim disagrees with native measurement",
                }
            )
        outcomes.append(
            {
                "selector": selector,
                "outcome": outcome,
                "profile": last["profile"],
                "metadata_equal": True,
                "pre_claim": first["claim"],
                "post_claim": last["claim"],
                "pre_progress_text": first["progress_text"],
                "post_progress_text": last["progress_text"],
                "function_images": {
                    "pre": a["function_image"],
                    "post": b["function_image"],
                },
                "image_provenance": "each phase hashes reviewed original and complete generated current bytes; not persisted file pairs",
                "pre_measurement": {
                    key: a[key] for key in fields if key != "function_image"
                },
                "post_measurement": {
                    key: b[key] for key in fields if key != "function_image"
                },
            }
        )
    return outcomes, blockers


def absolute_weak_export(address):
    """Expected ELF symbol for a binding-only WEAK_SYMBOL_AT definition."""
    return {
        "address": address,
        "size": 0,
        "info": 32,
        "visibility": 0,
        "section": None,
    }


def verify_field_consumers(phase, target, binding, storage):
    """Check each reviewed field and overlapping array against one native build."""
    address = storage["address"]
    verified = {
        r["selector"]
        for r in phase["records"]
        if r["payload"]["function_image"]["current_sha256"]
        == r["payload"]["function_image"]["original_sha256"]
        or (
            storage["kind"] == "resident-scalar"
            and phase["retained_references"]
            .get(r["selector"], {})
            .get(binding, {})
            .get("peer_accesses")
        )
    }
    if storage["kind"] == "scratchpad-pointer":
        # Partial consumers still need a relocation and an original access of
        # the same kind. The paired image comparison preserves existing drift.
        for start in storage["consumers"].values():
            selector = f"{target}@{start:08x}"
            refs = phase["retained_references"].get(selector, {}).get(binding, {})
            if (
                refs.get("peer_accesses")
                and set(refs["peer_accesses"]) <= {"lw", "sw"}
                or refs.get("original_loads", 0) > 0
                and refs["compiled_loads"] == refs["original_loads"] + 1
            ):
                verified.add(selector)
    views = [(binding, storage["consumers"], storage.get("scalar_export"))]
    for alias in storage["aliases"]:
        views.append(
            (alias, storage["alias_consumers"], alias != storage.get("implicit_alias"))
        )
    for label, consumers, exported in views:
        actual = {
            source
            for source, imports in phase["data_consumers"].items()
            if imports.get(label) == address
        }
        expected = set(consumers)
        if exported:
            support_path = storage["support"]
            expected.add(support_path)
            symbol = phase["support_images"][support_path]["image"]["exports"].get(
                label, {}
            )
            if (
                symbol.get("address") != address
                or symbol["info"] >> 4 != 2
                or symbol["section"] is not None
            ):
                raise ValueError(f"unverified weak byte export: {label}")
        if actual != expected:
            raise ValueError(f"field consumers differ: {label}")
        if any(f"{target}@{start:08x}" not in verified for start in consumers.values()):
            raise ValueError(f"field consumer lacks a reviewed image: {label}")


def compare_prospective_support(pre, post, names, moves, weak_origins=()):
    """Accept complete placed companion images or reviewed binding-only objects."""
    spellings = dict(names)
    images = {}
    for phase in (pre, post):
        if phase["support_images"].keys() != {
            row["source"] for row in phase["companion_build_coverage"]
        }:
            raise ValueError("prospective support proof omits an affected unit")
    if any(path not in pre["support_images"] for path, _, _ in weak_origins):
        raise ValueError("retained function lacks a compiled weak origin")
    for source, row in pre["support_images"].items():
        dest = moves.get(source, source)
        linked = post["support_images"].get(dest)
        if linked is None:
            raise ValueError("prospective support member disappeared")
        image = row["image"]
        expected = {}
        for kind in ("exports", "bindings", "link_inputs"):
            expected[kind] = {
                spellings.get(name, name): value for name, value in image[kind].items()
            }
            if len(expected[kind]) != len(image[kind]):
                raise ValueError(
                    "prospective support rename collides with an existing binding"
                )
        for path, symbol, address in weak_origins:
            if source != path:
                continue
            if image["sections"] or symbol in expected["exports"]:
                raise ValueError("retained origin requires a fresh binding-only export")
            expected["exports"][symbol] = absolute_weak_export(address)
        expected["sections"] = image["sections"]
        arguments = [
            arg[: -len(source)] + dest if arg.endswith("/" + source) else arg
            for arg in row["arguments"]
        ]
        if linked != {"arguments": arguments, "image": expected}:
            raise ValueError(
                f"prospective support bytes, placement, bindings or profile changed: {source}"
            )
        images[dest] = expected
    if images.keys() != post["support_images"].keys():
        raise ValueError("prospective support member roster changed")
    return images


def compare_baseline(baseline, current, target):
    """Preserve saved facts for current affected members, not unrelated history."""
    before = {}
    for row in baseline["records"]:
        if row.get("kind") != "function_metadata" or not row.get("selector"):
            raise ValueError("preservation baseline contains unsupported records")
        identity = str(parse_function_id(row["selector"]))
        if identity in before or parse_function_id(identity).target.value != target:
            raise ValueError(
                "preservation baseline contains duplicate or foreign identities"
            )
        before[identity] = row
    for identity, row in current.items():
        original = before.get(identity)
        if original is None or any(
            original[key] != row[key] for key in ("measurement", "claim", "findings")
        ):
            raise ValueError(
                "preservation baseline omits a consumer or its saved result changed"
            )
