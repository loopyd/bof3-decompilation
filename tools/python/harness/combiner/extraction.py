"""Prepare and verify one extraction across independently owned source claims."""

from collections import defaultdict
from contextlib import closing
from hashlib import sha256
import json
import re

from harness.analysis.index import connect
from harness.analysis.refresh import connect_fresh
from harness.commands.gate import _generation
from harness.commands.lane_packet import save_packet
from harness.common.files import read_file
from harness.common.lease import acquire_writer
from harness.common.paths import target_manifest_relative, target_symbols_relative
from harness.context.base import render_context
from harness.domain.functions import parse_function_records
from harness.domain.c_context import _split_top_level
from harness.domain.ids import parse_function_id
from harness.domain.manifests import load_target_manifests
from harness.domain.registry import resolve_function
from harness.domain.symbols import load_target_bindings
from harness.macros.facts import parse_macro_definitions
from harness.macros.handoff import ROOT
from harness.macros.packet import packet_report, reviewed_range
from harness.macros.queries import macro_uses_payload, macros_payload
from harness.macros.review import _exact, _gate
from harness.naming.combined import CombinedEdit, publish_combined
from harness.naming.map_checks import symbol_findings
from .bindings import map_post, missing_bindings
from .inspection import _profiles


def _measure(root, members):
    if root != ROOT:
        raise ValueError("extraction requires the active checkout")
    groups = defaultdict(list)
    for selector in members:
        groups[parse_function_id(selector).target.value].append(selector)
    measured = {}
    for target, refs in groups.items():
        for member in _gate(target, sorted(refs))["members"]:
            key = member["selector"]
            if (
                not _exact(member)
                or member["evidence"]["original_size"] != members[key]["size"]
            ):
                raise ValueError(f"non-exact extraction member: {key}")
            measured[key] = member["input_generation"]
    return measured


def _source(root, function, boundary):
    if not function.source:
        raise ValueError(f"missing source: {function.id}")
    path = function.source.relative_to(root).as_posix()
    if (
        path not in (*function.manifest.sources, *function.manifest.support_sources)
        or boundary.source not in (None, path)
        or boundary.name != function.compiled_symbol
    ):
        raise ValueError(f"inconsistent source claim: {function.id}")
    content = read_file(root, path)
    records = parse_function_records(content.decode())
    if len(records) != 1 or records[0].address != function.id.address:
        raise ValueError(
            f"extraction requires a single owned function per source: {path}"
        )
    return path, content, records[0]


def _snapshot(
    root, intake, target, selector, shape, generation, original, *, pins=None
):
    candidate = intake.get("candidate", {})
    if (
        intake.get("mode") != "extraction"
        or intake["selector"] != selector
        or intake["target"] != target
        or intake["original_sha256"] != original
        or candidate["shape"] != shape
        or candidate["donor_generation"] != generation
    ):
        raise ValueError("extraction intake changed; obtain a fresh lift packet")
    manifests = load_target_manifests(root)
    selections = defaultdict(list)
    members = {}
    before = {}
    post_lift = intake.get("post_lift", False)
    claims = candidate["exact_donors"]
    if selector in claims or len(claims) != candidate["exact_count"]:
        raise ValueError("incomplete extraction donors")
    for key in [*claims, selector] if post_lift else claims:
        fn = resolve_function(root, key, manifests=manifests)
        boundary, (digest, size) = reviewed_range(root, fn, "c")
        path, content, record = _source(root, fn, boundary)
        if (
            record.kind != "function"
            or record.status != "exact"
            or digest != candidate["operands"][key]["reviewed_sha256"]
        ):
            raise ValueError(f"donor changed: {key}")
        members[key] = dict(
            source=path,
            symbol=fn.compiled_symbol,
            size=size,
            offset=boundary.file_start,
        )
        selections[fn.id.target.value].append((fn.id, fn.manifest, fn.source))
        before[path] = content.decode()
    if len(before) != len(members):
        raise ValueError("donors must have disjoint sources")
    profiles, findings = _profiles(root, list(members.values()))
    if findings:
        raise ValueError(str(findings[0]))
    anchor = resolve_function(root, selector, manifests=manifests)
    boundary, identity = reviewed_range(root, anchor, "c" if post_lift else "asm")
    if not anchor.compiled_symbol or identity != (original, intake["size"]):
        raise ValueError("unresolved or changed extraction anchor")
    if (
        post_lift
        and sha256(before[members[selector]["source"]].encode()).hexdigest()
        != intake["source_sha256"]
    ):
        raise ValueError("post-lift anchor source changed")
    symbols = target_symbols_relative(target)
    for path in (target_manifest_relative(target), anchor.manifest.splat, symbols):
        before[path] = read_file(root, path).decode()
    if pins is None:
        gates = _measure(root, members)
        current = packet_report(root, target, selector, brief=True, post_lift=post_lift)
        if current.get("combiner") != intake["combiner"]:
            raise ValueError("extraction scope changed during native PRE")
    else:
        gates = {}
        for group in selections.values():
            inputs = _generation(root, group)
            gates.update({str(ref): inputs[path] for ref, _, path in group})
        if gates != pins:
            raise ValueError("native extraction inputs changed")
    if any(read_file(root, path) != text.encode() for path, text in before.items()):
        raise ValueError("extraction scope changed during native PRE")
    if any(
        gates[key]["source"] != sha256(before[row["source"]].encode()).hexdigest()
        for key, row in members.items()
    ):
        raise ValueError("donor changed during extraction PRE")
    anchor_row = dict(
        symbol=anchor.compiled_symbol,
        size=identity[1],
        offset=boundary.file_start,
        manifest=target_manifest_relative(target),
        splat=anchor.manifest.splat,
    )
    if post_lift:
        anchor_row.update(members.pop(selector))
    data = dict(
        selector=selector,
        candidate=candidate,
        anchor=anchor_row,
        donors=members,
        profiles=profiles,
        before=before,
        gates=gates,
    )
    if post_lift:
        data["post_lift"] = True
    data["bindings"], data["unresolved_bindings"] = missing_bindings(
        root, manifests, data
    )
    map_post(before[symbols], data["bindings"])
    return data


def prepare(root, target, selector, shape, generation, original, *, post_lift=False):
    root = root.resolve()
    intake = packet_report(
        root, target, selector, brief=True, complete=True, post_lift=post_lift
    )
    data = _snapshot(root, intake, target, selector, shape, generation, original)
    path = str(save_packet(root, data, indent=2))
    digest = sha256(read_file(root, path)).hexdigest()
    return dict(
        passed=True,
        selector=selector,
        shape=shape,
        generation=generation,
        post_lift=post_lift,
        exact_count=len(data["donors"]),
        native_exact=len(data["gates"]),
        packet=path,
        digest=digest,
        anchor=data["anchor"],
        shared=data["candidate"]["shared"],
        bindings=data["bindings"],
        unresolved_bindings=data["unresolved_bindings"],
        binding_request=dict(
            action="combiner", args=dict(command="bind", packet=path, digest=digest)
        ),
        prefill=render_context(root, "bof3-cleaner"),
        validation_request=dict(
            action="combiner",
            args=dict(
                command="verify-extraction",
                packet=path,
                digest=digest,
                definition="<installed definition id>",
            ),
        ),
    )


def _installed(root, definition, sources):
    targets = tuple(sorted({parse_function_id(k).target.value for k in sources}))
    with closing(connect_fresh(root, opener=connect, targets=targets)) as index:
        query = dict(target=None, pattern=None, limit=0, definition_ids=[definition])
        (template,) = macros_payload(
            index, classification="body_emitting_template", **query
        )
        uses = macro_uses_payload(index, **query)
    if template["generated"] or template["diagnostic"] or template["restrictions"]:
        raise ValueError("unsafe extraction definition")
    header = template["source_path"]
    if sha256(read_file(root, header)).hexdigest() != template["source_sha256"]:
        raise ValueError("extraction header changed")
    if len(uses) != len(sources) or {u["function_id"] for u in uses} != set(sources):
        raise ValueError("installed consumer set differs from extraction packet")
    for use in uses:
        path, record = sources[use["function_id"]]
        args = _split_top_level(use["arguments"] or "", ",")
        if (
            not args
            or len(args) != len(template["parameters"])
            or use["conditional_context"]
        ):
            raise ValueError("ambiguous template invocation")
        if (
            use["generated"]
            or use["use_context"] != "expansion"
            or use["source_path"] != path
            or use["source_line"] != record.line
            or use["name"] != record.spelling
        ):
            raise ValueError("unverified template invocation")
    return template


def _plan(root, packet, digest):
    if not re.fullmatch(r"out/lane-[\w-]+/packet\.json", packet):
        raise ValueError("expected extraction packet path")
    content = read_file(root, packet)
    if sha256(content).hexdigest() != digest:
        raise ValueError("extraction packet changed")
    return json.loads(content)


def _binding_post(plan):
    path = target_symbols_relative(parse_function_id(plan["selector"]).target.value)
    return path, map_post(plan["before"][path], plan["bindings"]).encode()


def _check_map(root, plan):
    path, post = _binding_post(plan)
    if read_file(root, path) != post:
        raise ValueError(f"extraction map differs from planned bindings: {path}")


def bind(root, packet, digest):
    root = root.resolve()
    plan = _plan(root, packet, digest)
    selector = plan["selector"]
    target = parse_function_id(selector).target.value
    path, post = _binding_post(plan)
    pre = plan["before"][path].encode()
    candidate = plan["candidate"]
    if root != ROOT:
        raise ValueError("extraction requires the active checkout")
    intake = packet_report(
        root,
        target,
        selector,
        brief=True,
        complete=True,
        post_lift=plan.get("post_lift", False),
    )

    def check_pre():
        current = _snapshot(
            root,
            intake,
            target,
            selector,
            candidate["shape"],
            candidate["donor_generation"],
            candidate["operands"][selector]["reviewed_sha256"],
            pins=plan["gates"],
        )
        if current != plan:
            raise ValueError("stale extraction packet")

    def check_post():
        _check_map(root, plan)
        manifests = load_target_manifests(root)
        effective = load_target_bindings(root, manifests[target], manifests=manifests)
        for row in plan["bindings"]:
            if {n for n, a in effective.items() if a == row["address"]} != {
                row["name"]
            }:
                raise ValueError("ambiguous extraction binding")

    changed = []
    with acquire_writer(root):
        if pre == post:
            check_pre()
        elif read_file(root, path) == post:
            check_post()
            if intake.get("candidate") != candidate or any(
                read_file(root, key) != text.encode()
                for key, text in plan["before"].items()
                if key != path
            ):
                raise ValueError("extraction PRE changed")
        else:
            edit = CombinedEdit({path: pre}, {path: post}, {}, ())
            publish_combined(
                root, edit, verify_current=check_pre, verify_final=check_post
            )
            changed.append(path)
    return dict(
        passed=True,
        selector=selector,
        packet=packet,
        digest=digest,
        bindings=plan["bindings"],
        unresolved_bindings=plan["unresolved_bindings"],
        changed=changed,
        applied=bool(changed),
    )


def _claims(plan):
    claims = plan["donors"].copy()
    if plan.get("post_lift"):
        claims[plan["selector"]] = plan["anchor"]
    return claims


def _check_profiles(root, plan):
    profiles, findings = _profiles(root, list(_claims(plan).values()))
    if findings or profiles != plan["profiles"]:
        raise ValueError("extraction compiler settings changed")


def verify_private(root, packet, digest, selectors):
    root = root.resolve()
    plan = _plan(root, packet, digest)
    claims = _claims(plan)
    if (
        len(selectors) != 2
        or len({parse_function_id(s).target.value for s in selectors}) != 2
        or not set(selectors) <= claims.keys()
    ):
        raise ValueError("private review requires two distinct donor targets")
    if plan.get("post_lift"):
        _check_profiles(root, plan)
    members = {s: claims[s] for s in selectors}
    proofs = {row["source"] for row in members.values()}
    _check_map(root, plan)
    proofs.add(
        target_symbols_relative(parse_function_id(plan["selector"]).target.value)
    )
    for path, text in plan["before"].items():
        if path not in proofs and read_file(root, path) != text.encode():
            raise ValueError(f"extraction PRE changed: {path}")
    contracts = set()
    hashes = []
    for key, row in members.items():
        fn = resolve_function(root, key)
        boundary, identity = reviewed_range(root, fn, "c")
        path, data, record = _source(root, fn, boundary)
        if (
            path != row["source"]
            or record.kind != "template"
            or fn.compiled_symbol != row["symbol"]
            or (
                plan.get("post_lift")
                and (
                    boundary.file_start != row["offset"]
                    or record.status != "exact"
                    or parse_function_records(plan["before"][path])[0].metadata
                    != record.metadata
                )
            )
            or identity
            != (plan["candidate"]["operands"][key]["reviewed_sha256"], row["size"])
        ):
            raise ValueError("private wrapper identity changed")
        (definition,) = (
            d
            for d in parse_macro_definitions(data.decode())
            if d.name == record.spelling
        )
        if (
            definition.classification != "body_emitting_template"
            or definition.restrictions
            or definition.diagnostic
            or definition.conditions
        ):
            raise ValueError("unsupported private definition")
        contracts.add((definition.name, definition.parameters, definition.body))
        hashes.append(sha256(data).hexdigest())
    if len(contracts) != 1:
        raise ValueError("private contracts differ")
    gates = _measure(root, members)
    _check_map(root, plan)
    if hashes != [gates[k]["source"] for k in selectors]:
        raise ValueError("private wrappers changed during gate")
    return dict(
        passed=True,
        selector=plan["selector"],
        digest=digest,
        hashes=hashes,
        native_exact=2,
        name=definition.name,
    )


def resume_promotion(root, packet, digest, selectors, hashes):
    root = root.resolve()
    plan = _plan(root, packet, digest)
    if not plan["candidate"]["shared"] or len(hashes) != 2 or len(selectors) != 2:
        raise ValueError("expected a reviewed shared promotion pair")
    claims = _claims(plan)
    if (
        len({parse_function_id(s).target.value for s in selectors}) != 2
        or not set(selectors) <= claims.keys()
    ):
        raise ValueError("invalid promotion proof membership")
    if all(
        sha256(read_file(root, claims[key]["source"])).hexdigest() == pin
        for key, pin in zip(selectors, hashes, strict=True)
    ):
        proof = verify_private(root, packet, digest, selectors)
        if proof["hashes"] != hashes:
            raise ValueError("reviewed private hashes changed")
        return dict(proof, next_action="promote")
    anchor = plan["selector"]
    target = parse_function_id(anchor).target.value
    with closing(connect_fresh(root, opener=connect, targets=(target,))) as index:
        uses = macro_uses_payload(
            index,
            target=target,
            pattern=None,
            limit=0,
            function_ids=[anchor],
            generated=False,
        )
    ids = {
        u["definition_id"]
        for u in uses
        if u["classification"] == "body_emitting_template"
        and u["use_context"] == "expansion"
    }
    if len(ids) != 1:
        raise ValueError(
            "partial or ambiguous promotion; reconcile retained files before resuming"
        )
    return dict(verify(root, packet, digest, ids.pop()), next_action="review")


def verify(root, packet, digest, definition):
    root = root.resolve()
    plan = _plan(root, packet, digest)
    _check_map(root, plan)
    selector = plan["selector"]
    members = {**plan["donors"], selector: plan["anchor"]}
    if (
        selector in plan["donors"]
        or len(members) < (3 if plan.get("post_lift") else 4)
        or set(members) != set(plan["candidate"]["operands"])
    ):
        raise ValueError("incomplete extraction membership")
    manifests = load_target_manifests(root)
    sources = {}
    hashes = {}
    for key, expected in members.items():
        fn = resolve_function(root, key, manifests=manifests)
        boundary, identity = reviewed_range(root, fn, "c")
        path, data, record = _source(root, fn, boundary)
        if key != selector or plan.get("post_lift"):
            if path != expected["source"]:
                raise ValueError(f"donor moved: {key}")
            (old,) = parse_function_records(plan["before"][path])
            if old.metadata != record.metadata:
                raise ValueError(f"donor metadata changed: {key}")
        elif boundary.source != path or not boundary.behavior:
            raise ValueError("anchor requires explicit Splat source and behavior")
        if (
            record.kind != "template"
            or record.status != "exact"
            or fn.compiled_symbol != expected["symbol"]
            or boundary.file_start != expected["offset"]
            or identity
            != (plan["candidate"]["operands"][key]["reviewed_sha256"], expected["size"])
        ):
            raise ValueError(f"changed extraction identity: {key}")
        sources[key] = path, record
        hashes[key] = sha256(data).hexdigest()
    _check_profiles(root, plan)
    template = _installed(root, definition, sources)
    target = parse_function_id(selector).target.value
    if plan["bindings"]:
        findings = symbol_findings(root, target, manifests=manifests)
        if findings:
            raise ValueError(findings[0])
    owner = "__shared__" if plan["candidate"]["shared"] else target
    if template["owner_target"] != owner or not template["source_path"].endswith(".h"):
        raise ValueError("extracted template ownership mismatch")
    gates = _measure(root, members)
    _check_map(root, plan)
    if (
        any(gates[key]["source"] != hashes[key] for key in sources)
        or sha256(read_file(root, template["source_path"])).hexdigest()
        != template["source_sha256"]
    ):
        raise ValueError("extraction inputs changed during verification")
    return dict(
        passed=True,
        selector=selector,
        definition=definition,
        digest=digest,
        native_exact=len(gates),
        shape=plan["candidate"]["shape"],
        donor_generation=plan["candidate"]["donor_generation"],
        original_sha256=plan["candidate"]["operands"][selector]["reviewed_sha256"],
        source=sources[selector][0],
        source_sha256=hashes[selector],
        header=template["source_path"],
        header_sha256=template["source_sha256"],
        generation=sha256(json.dumps(gates, sort_keys=True).encode()).hexdigest(),
    )
