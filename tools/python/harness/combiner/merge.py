"""Capture and independently recheck installed template families across targets."""

from collections import defaultdict
from contextlib import closing
from hashlib import sha256
from pathlib import Path
import re

from harness.analysis.index import connect
from harness.analysis.refresh import connect_fresh
from harness.commands.lane_packet import save_packet
from harness.common.files import read_file
from harness.context.base import render_context
from harness.common.paths import target_manifest_relative
from harness.domain.functions import parse_function_records
from harness.domain.ids import FunctionId, normalize_target_id, parse_function_id
from harness.domain.manifests import load_target_manifests
from harness.domain.registry import resolve_target_functions
from harness.domain.target_units import unit_path
from harness.macros.packet import reviewed_range
from harness.macros.queries import macro_uses_payload, macros_payload
from .extraction import _measure, _plan
from .inspection import _profiles


def _family(root, definition, manifests):
    query = dict(target=None, pattern=None, limit=0, definition_ids=[definition])
    with closing(connect_fresh(root, opener=connect, manifests=manifests)) as index:
        (template,) = macros_payload(
            index, classification="body_emitting_template", **query
        )
        uses = macro_uses_payload(index, **query)
    if template["generated"] or template["diagnostic"] or template["restrictions"]:
        raise ValueError("unsafe merge definition")
    users = {}
    for use in uses:
        key = use["function_id"]
        if (
            not key
            or key in users
            or use["generated"]
            or use["conditional_context"]
            or use["use_context"] != "expansion"
            or use["target_id"] != parse_function_id(key).target.value
        ):
            raise ValueError(f"ambiguous merge invocation: {key}")
        users[key] = use
    return template, users


def _snapshot(root, target, selector, definition, *, post=False):
    manifests = load_target_manifests(root)
    template, users = _family(root, definition, manifests)
    if selector not in users or users[selector]["target_id"] != target:
        raise ValueError(
            "merge anchor must be an installed user in the requested target"
        )
    by_target = defaultdict(set)
    for use in users.values():
        by_target[use["target_id"]].add(use["source_path"])
    before = {}
    members = {}
    views = {}
    for owner, sources in sorted(by_target.items()):
        manifest = manifests[owner]
        for path in (target_manifest_relative(owner), manifest.splat):
            before[path] = read_file(root, path).decode()
        for path in manifest.target_sources:
            view = unit_path(owner, path)
            if view in sources:
                views[view] = path
                if path not in before:
                    before[path] = read_file(root, path).decode()
        records = {}
        for source in sorted(sources):
            if source in before or source not in (
                *manifest.sources,
                *manifest.support_sources,
            ):
                raise ValueError(f"ambiguous or unclaimed merge source: {source}")
            before[source] = read_file(root, source).decode()
            for record in parse_function_records(before[source]):
                ref = FunctionId(normalize_target_id(owner), record.address)
                if str(ref) in records or record.status != "exact":
                    raise ValueError(f"duplicate or non-exact merge member: {ref}")
                records[str(ref)] = source, record
        refs = tuple(map(parse_function_id, sorted(records)))
        for fn in resolve_target_functions(root, refs, manifests=manifests):
            key = str(fn.id)
            source, record = records[key]
            boundary, (original, size) = reviewed_range(root, fn, "c")
            if (
                fn.source != root / source
                or boundary.name != fn.compiled_symbol
                or (boundary.source != source and (post or boundary.source is not None))
            ):
                raise ValueError(f"inconsistent merge claim or placement: {key}")
            use = users.get(key)
            if use and (
                use["source_path"] != source
                or use["source_line"] != record.line
                or record.kind != "template"
                or record.spelling != template["name"]
            ):
                raise ValueError(f"unverified merge invocation: {key}")
            members[key] = dict(
                source=source,
                symbol=fn.compiled_symbol,
                size=size,
                offset=boundary.file_start,
                original_sha256=original,
                metadata=record.metadata,
            )
    if users.keys() - members.keys():
        raise ValueError("incomplete installed merge coverage")
    profiles, findings = _profiles(root, list(members.values()))
    if findings:
        raise ValueError(str(findings[0]))
    groups = {}
    for key, member in members.items():
        owner = parse_function_id(key).target.value
        source = member["source"]
        profile = profiles[source]
        identity = owner, profile["compiler_id"], tuple(profile["arguments"])
        group = groups.setdefault(
            identity,
            dict(
                target=owner,
                profile=profile,
                manifest=target_manifest_relative(owner),
                splat=manifests[owner].splat,
                sources=[],
                selectors=[],
            ),
        )
        if source not in group["sources"]:
            group["sources"].append(source)
        group["selectors"].append(key)
    return dict(
        target=target,
        selector=selector,
        definition=definition,
        header=template["source_path"],
        header_sha256=template["source_sha256"],
        groups=list(groups.values()),
        members=members,
        users=sorted(users),
        profiles=profiles,
        views=views,
        before=before,
    )


def _native(root, data):
    members = data["members"]
    gates = _measure(root, members)
    before = data["before"]
    if (
        gates.keys() != members.keys()
        or any(read_file(root, path) != text.encode() for path, text in before.items())
        or sha256(read_file(root, data["header"])).hexdigest() != data["header_sha256"]
        or any(
            gates[key]["source"] != sha256(before[row["source"]].encode()).hexdigest()
            for key, row in members.items()
        )
    ):
        raise ValueError("merge inputs changed during native verification")
    return gates


def prepare_merge(root, target, selector, definition):
    root = root.resolve()
    target = normalize_target_id(target).value
    selector = str(parse_function_id(selector))
    data = _snapshot(root, target, selector, definition)
    data["gates"] = _native(root, data)
    path = str(save_packet(root, data, indent=2))
    digest = sha256(read_file(root, path)).hexdigest()
    return dict(
        passed=True,
        packet=path,
        digest=digest,
        prefill=render_context(root, "bof3-cleaner"),
        groups=len(data["groups"]),
        members=len(data["members"]),
        application_request=dict(
            action="combiner",
            args=dict(command="apply-merge", packet=path, digest=digest),
        ),
        validation_request=dict(
            action="combiner",
            args=dict(command="verify-merge", packet=path, digest=digest),
        ),
    )


def verify_merge(root, packet, digest):
    root = root.resolve()
    plan = _plan(root, packet, digest)
    current = _snapshot(
        root, plan["target"], plan["selector"], plan["definition"], post=True
    )
    if (
        any(current[key] != plan[key] for key in ("header", "header_sha256", "users"))
        or current["members"].keys() != plan["members"].keys()
        or plan["gates"].keys() != plan["members"].keys()
    ):
        raise ValueError("merge definition or member coverage changed")
    for key, previous in plan["members"].items():
        member = current["members"][key]
        source = member["source"]
        if (
            member != dict(previous, source=source)
            or current["profiles"][source] != plan["profiles"][previous["source"]]
        ):
            raise ValueError(f"merge identity, metadata or profile changed: {key}")
    for group in current["groups"]:
        sources = group["sources"]
        if len(sources) != 1 or re.search(r"\d$", Path(sources[0]).stem):
            raise ValueError(f"expected one non-ordinal merge source: {sources}")
    authored = {current["views"].get(s, s) for s in current["profiles"]}
    if len(current["groups"]) > 1 or plan["views"]:
        if len(authored) != 1 or current["views"].keys() != current["profiles"].keys():
            raise ValueError("expected a single target-qualified family source")
    for old in plan["profiles"].keys() - plan["views"].keys() - authored:
        if read_file(root, old, missing_ok=True) is not None:
            raise ValueError(f"obsolete merge source remains: {old}")
    gates = _native(root, current)
    anchor = current["members"][plan["selector"]]["source"]
    source = current["views"].get(anchor, anchor)
    return dict(
        passed=True,
        groups=len(current["groups"]),
        selector=plan["selector"],
        definition=plan["definition"],
        digest=digest,
        source=source,
        source_sha256=sha256(current["before"][source].encode()).hexdigest(),
        members=len(current["members"]),
        native_exact=len(gates),
    )
