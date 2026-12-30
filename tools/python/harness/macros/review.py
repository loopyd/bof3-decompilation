from contextlib import closing

from harness.analysis.index import connect
from harness.analysis.refresh import connect_fresh
from harness.commands.gate import _map_is_sorted
from harness.common.io import file_sha256
from harness.context.base import render_context
from harness.domain.c_context import _split_top_level
from harness.domain.functions import parse_function_records
from harness.domain.ids import normalize_target_id, parse_function_id
from harness.domain.registry import resolve_function
from harness.domain.symbols import (
    load_target_bindings,
    map_path,
    resolve_address_symbol,
)

from .handoff import ROOT, decode_envelopes, run_harness
from .inspection import check_report
from .packet import _verified_text, reviewed_range
from .queries import macro_uses_payload


def _installed_use(target, selector, definition, source, record):
    with closing(connect_fresh(ROOT, opener=connect, targets=(target,))) as index:
        uses = macro_uses_payload(
            index,
            target=target,
            pattern=None,
            limit=0,
            function_ids=[selector],
            generated=False,
        )
    matches = [
        row
        for row in uses
        if row["classification"] == "body_emitting_template"
        and row["use_context"] == "expansion"
        and row["source_path"] == source
        and row["source_line"] == record.line
        and row["name"] == record.spelling
    ]
    if len(matches) != 1 or matches[0]["definition_id"] != definition:
        raise ValueError(
            "installed template does not uniquely bind the requested definition"
        )
    return matches[0]


def _exact(member):
    evidence = member["evidence"]
    metadata = evidence["metadata"]
    return (
        member["exit_code"] == 0
        and member["bytes"] == "MATCH"
        and member["score"] == 100
        and evidence["original_size"] == evidence["current_size"] > 0
        and metadata["status"] == "agrees"
        and metadata["declared_status"] == "exact"
        and metadata["declared_match"] == 100
    )


def _gate(target, consumers):
    if not _map_is_sorted(map_path(ROOT, target)):
        raise ValueError("review cannot normalize the target symbol map")
    request = {"target_id": target, "selectors": consumers, "generation": True}
    stdout, stderr, rc = run_harness([{"lift gate": request}])
    ((ok, gate, detail),) = decode_envelopes(stdout, stderr, 1)
    if rc or not ok or not gate or not gate["passed"] or gate["target"] != target:
        failed = [row for row in (gate or {}).get("stages", []) if row.get("exit_code")]
        failed.extend(
            row for row in (gate or {}).get("members", []) if row.get("exit_code")
        )
        raise ValueError(
            f"native consumer gate failed: {target}: {str(failed or detail)[:1200]}"
        )
    members = gate["members"]
    if sorted(row["selector"] for row in members) != consumers:
        raise ValueError("native gate did not cover the installed consumers")
    return gate


def review_report(target: str, selector: str, definition: str) -> dict:
    target = normalize_target_id(target).value
    ref = parse_function_id(selector)
    selector = str(ref)
    if ref.target.value != target:
        raise ValueError("macro review selector outside target")
    function = resolve_function(ROOT, ref)
    boundary, (original_sha256, size) = reviewed_range(ROOT, function, "c")
    source = boundary.source
    symbol = function.compiled_symbol
    if not source or function.source != ROOT / source or symbol != boundary.name:
        raise ValueError("installed source claim, placement or symbol disagrees")
    digest = file_sha256(function.source)
    text = _verified_text(ROOT, source, digest)
    (record,) = (r for r in parse_function_records(text) if r.address == ref.address)
    if record.kind != "template" or record.status != "exact":
        raise ValueError("review requires an installed exact template")
    use = _installed_use(target, selector, definition, source, record)
    check = check_report(ROOT, target, (selector,))
    consumers = check["consumers"]
    if (
        not check["passed"]
        or selector not in consumers
        or any(f["code"] == "shared_consumers" for f in check["findings"])
    ):
        raise ValueError("unresolved or cross-target macro consumer coverage")
    (template,) = (row for row in check["definitions"] if row["id"] == definition)
    arguments = [arg.strip() for arg in _split_top_level(use["arguments"], ",")]
    if not arguments or arguments[0] != symbol:
        raise ValueError("template function argument disagrees with the claimed symbol")
    mapping = dict(zip(template["parameters"], arguments, strict=True))
    bindings = load_target_bindings(ROOT, function.manifest)
    addresses = {
        name: bindings.get(name, resolve_address_symbol(name))
        for name in arguments
        if name.isidentifier()
    }
    if addresses.get(symbol) != ref.address:
        raise ValueError("target binding disagrees with the claimed symbol")
    gate = _gate(target, consumers)
    members = gate["members"]
    member = next(row for row in members if row["selector"] == selector)
    _verified_text(ROOT, template["source_path"], template["source_sha256"])
    if member["input_generation"]["source"] != digest:
        raise ValueError("installed source changed during review")
    exact = [row["selector"] for row in members if _exact(row)]
    return dict(
        passed=len(exact) == len(consumers)
        and member["evidence"]["original_size"] == size,
        target=target,
        selector=selector,
        definition=definition,
        prefill=render_context(ROOT, "bof3-reviewer"),
        source=source,
        source_sha256=digest,
        header=template["source_path"],
        header_sha256=template["source_sha256"],
        symbol=symbol,
        line=record.line,
        placement=dict(kind=boundary.kind, offset=boundary.file_start, claim=source),
        original_sha256=original_sha256,
        size=size,
        mapping=mapping,
        bindings=addresses,
        metadata=record.metadata[:1000],
        consumers=dict(
            total=len(consumers),
            covered=len(members),
            exact=len(exact),
            sample=consumers[:3],
        ),
        gate=dict(
            passed=gate["passed"],
            stages=gate["stages"],
            diff_check=gate["diff_check"],
            **member,
        ),
    )
