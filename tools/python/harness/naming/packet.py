"""Bounded, read-only naming evidence for selected target identities."""

from collections import defaultdict
from contextlib import closing
from hashlib import sha256
import json
from pathlib import Path
import re
from typing import Literal

from pydantic import ConfigDict, Field

from harness.common.lexicon import c_identifiers, mask_c_text
from harness.common.models import FrozenHarnessModel
from harness.context.base import _PREFILL_NOTE, render_context
from harness.domain.ids import normalize_target_id, parse_function_id
from harness.domain.tags import parse_behavior_tag
from harness.domain.symbols import resolve_address_symbol
from harness.repository import naming
from harness.analysis.refresh import connect_fresh
from .debt import classify_raw_symbol
from .inspection import _target
from .schema import name_report, token_index
from .source_identifiers import _C_KEYWORDS, identifier_example, source_implementations


class Contract(FrozenHarnessModel):
    model_config = ConfigDict(strict=True, extra="forbid")


class PacketRequest(Contract):
    target: str
    selectors: list[str] = Field(min_length=1, max_length=64)
    offset: int = Field(default=0, ge=0)
    proposals: dict[str, str | None] | None = Field(
        default=None, min_length=1, max_length=64
    )
    generation: str | None = Field(default=None, pattern=r"^[0-9a-f]{64}$")


class Consumer(Contract):
    kind: Literal["call", "data"]
    selector: str | None
    sites: int


class Member(Contract):
    selector: str
    kind: Literal["function", "symbol", "argument", "local"]
    name: str
    source: str
    line: int | None = None
    declaration: str | None = None
    lift_status: str | None = None
    behavior: str | None = None
    uses: int | None = None
    example: str | None = None
    debt: list[str]
    consumers: list[Consumer] | None = None
    consumer_count: int | None = None
    consumer_offset: int | None = None
    binding: str | None = None
    template_header: str | None = None
    target_section: str | None = None
    unit_sha256: str | None = None


class Scope(Contract):
    target: str
    selector_count: int
    offset: int
    coverage: Literal[
        "target-only; indexed calls/data, lexical identifier occurrences"
    ] = "target-only; indexed calls/data, lexical identifier occurrences"


class Followup(Contract):
    command: Literal["check", "list"]
    target: str
    selectors: list[str]


class Request(Contract):
    action: Literal["naming"] = "naming"
    args: Followup


class Packet(Contract):
    scope: Scope
    generation: str
    sources: dict[str, str]
    members: list[Member]
    requests: list[Request]
    truncated: bool
    next_offset: int | None
    prefill: str


_PLACEHOLDER = re.compile(r"(?:arg|param|local|var|temp|tmp|unk|v|a|t|s)_?\d+", re.I)


def _evidence(
    base,
    relative,
    record,
    name,
    implementation,
    identifiers,
    tokens,
    status,
    template_header=None,
):
    target = base.split("@")[0]
    raw = classify_raw_symbol(name)
    report = name_report(name, target=target, tokens_by_target=tokens, kind=raw)
    debt = ([f"raw-{raw}"] if raw else []) + list(report.violations)
    first = parse_behavior_tag(record.metadata)
    behavior = ""
    if first:
        lines = record.metadata.partition(first)[2].splitlines()
        parts = [first.removeprefix("@behavior ")]
        for line in lines[1:]:
            text = line.strip().removeprefix("*").strip()
            if text.startswith(("@", "/")):
                break
            if text:
                parts.append(text)
        behavior = " ".join(parts)
    yield (
        Member(
            selector=base,
            kind="function",
            name=name,
            source=relative,
            line=record.line,
            behavior=behavior[:640],
            lift_status=status,
            template_header=template_header,
            debt=debt,
        ),
        record.address,
    )
    body = mask_c_text(implementation).partition("{")[2]
    statements = [
        " ".join(statement.split()) + ";"
        for statement in re.split(r"[{};]", body)
        if statement.strip()
    ]
    for row in identifiers:
        local = row["name"]
        if not _PLACEHOLDER.fullmatch(local):
            continue
        declaration = row["declaration"]
        examples = [s for s in statements if s != declaration or "=" in s]
        yield (
            Member(
                selector=base,
                kind=row["kind"],
                name=local,
                source=relative,
                debt=["placeholder"],
                declaration=row["declaration"],
                uses=max(0, row["uses"] - 1),
                example=identifier_example(examples, local),
            ),
            None,
        )
    for symbol in sorted(set(re.findall(r"\b(?:func|D)_[a-fA-F0-9]{8}\b", body))):
        pattern = re.compile(rf"\b{symbol}\b")
        yield (
            Member(
                selector=base,
                kind="symbol",
                name=symbol,
                source=relative,
                debt=["raw-reference"],
                uses=len(pattern.findall(body)),
                example=next((s for s in statements if pattern.search(s)), "")[:160],
            ),
            resolve_address_symbol(symbol),
        )


def packet_report(root: Path, request: PacketRequest) -> dict:
    root = root.resolve()
    target = normalize_target_id(request.target).value
    selected = [parse_function_id(value) for value in request.selectors]
    if any(item.target.value != target for item in selected):
        raise ValueError("selector does not belong to naming target")
    addresses = {item.address for item in selected}
    if len(addresses) != len(selected):
        raise ValueError("duplicate naming selector")
    _, _, manifests = _target(root, target)
    tokens = token_index(manifests)
    paths = defaultdict(set)
    sources = {}
    unit_hashes = {}
    occupied = set()
    evidence = {}
    consumers = defaultdict(list)
    with closing(
        connect_fresh(
            root, opener=naming.open_packet_index, targets=[target], manifests=manifests
        )
    ) as index:
        generation, fingerprints = naming.input_fingerprints(index, target)
        functions = naming.functions(index, target, addresses)
        for item in selected:
            row = functions.get(item.address)
            if not row or not row["source"]:
                raise ValueError(f"no authored naming source: {item}")
            paths[Path(row["source"]).relative_to(root).as_posix()].add(item.address)
        from harness.macros.queries import macro_uses_payload

        headers = defaultdict(set)
        for use in macro_uses_payload(
            index,
            target=target,
            pattern=None,
            limit=0,
            function_ids=[str(s) for s in selected],
            generated=False,
        ):
            if (
                use["classification"] == "body_emitting_template"
                and use["use_context"] == "expansion"
            ):
                headers[use["function_id"]].add(use["definition_path"])
        for (
            relative,
            content,
            record,
            name,
            implementation,
            identifiers,
        ) in source_implementations(root, target, manifests=manifests, selected=paths):
            if request.proposals is not None:
                occupied.update(c_identifiers(implementation))
                occupied.update(c_identifiers(content.decode()))
            row = functions[record.address]
            if row["compiled_symbol"] != name:
                raise ValueError(f"source identity mismatch: {relative}")
            from harness.domain.target_units import authored_path, split_units
            from harness.common.files import read_file

            authored = authored_path(manifests[target], relative)
            if fingerprints.get(relative) != sha256(content).hexdigest():
                raise ValueError(f"source changed since indexing: {relative}")
            if authored != relative:
                from dataclasses import replace

                text = read_file(root, authored).decode()
                if split_units(text)[target] != content.decode():
                    raise ValueError("target section changed during naming")
                start = text.index(f"/* @target {target} */")
                delta = text.count(
                    "\n", 0, text.index(record.metadata, start)
                ) - content[: record.metadata_start].count(b"\n")
                line = record.line + delta
                record = replace(record, line=line)
                sources[authored] = sha256(text.encode()).hexdigest()
                unit_hashes[authored] = sha256(content).hexdigest()
            else:
                sources[authored] = sha256(content).hexdigest()
            base = f"{target}@{record.address:08x}"
            evidence[record.address] = list(
                _evidence(
                    base,
                    authored,
                    record,
                    name,
                    implementation,
                    identifiers,
                    tokens,
                    row["lift_status"],
                    next(iter(headers[base]))
                    if record.kind == "template" and len(headers[base]) == 1
                    else None,
                )
            )
        if set(evidence) != addresses:
            raise ValueError("missing selected naming source record")
        referenced = {
            address
            for rows in evidence.values()
            for _, address in rows
            if address is not None
        }
        for address, kind, selector, sites in naming.consumers(
            index, target, referenced
        ):
            consumers[address].append(
                Consumer(kind=kind, selector=selector, sites=sites)
            )
    members = []
    for item in selected:
        for member, address in evidence[item.address]:
            if member.source in unit_hashes:
                member = member.model_copy(
                    update={
                        "target_section": target,
                        "unit_sha256": unit_hashes[member.source],
                    }
                )
            if (
                member.kind == "symbol"
                and member.name.startswith("D_")
                and address is not None
            ):
                from .raw_data import raw_argument_source

                try:
                    raw_argument_source(
                        root,
                        manifests[target],
                        member.name,
                        address,
                        [root / member.source],
                        manifests,
                    )
                except (ValueError, OSError, KeyError):
                    pass
                else:
                    member = member.model_copy(
                        update={
                            "binding": "unmapped-local-data; verify semantic role then naming rename dry_run:true"
                        }
                    )
            if address is not None:
                group = consumers[address]
                member = member.model_copy(
                    update={"consumers": group, "consumer_count": len(group)}
                )
            members.append(member)
    if request.proposals is not None:
        if request.generation != generation or len(selected) != 1 or request.offset:
            raise ValueError(
                "proposals require one unchanged naming generation at offset zero"
            )
        return validate_proposals(
            target, generation, members, request.proposals, tokens, sources, occupied
        )
    if request.generation and request.generation != generation:
        raise ValueError("stale naming packet")
    members.sort(key=lambda m: not m.debt)
    return _page(root, target, generation, sources, members, request)


def validate_proposals(
    target, generation, members, proposals, tokens, sources, occupied
):
    debts = {f"{item.kind}:{item.name}": item for item in members if item.debt}
    if debts.keys() != proposals.keys():
        raise ValueError(
            "supply exactly one proposal or null for each debt key kind:name"
        )
    checked = {}
    used = occupied | {item.name for item in members}
    for key, proposed in proposals.items():
        if proposed is None:
            checked[key] = None
            continue
        item = debts[key]
        report = name_report(
            proposed,
            target=target,
            tokens_by_target=tokens,
            kind="data"
            if item.kind == "symbol" and item.name.startswith("D_")
            else None,
        )
        issues = list(report.violations)
        if (
            not re.fullmatch(r"[a-z][A-Za-z0-9]*", proposed)
            or proposed in _C_KEYWORDS
            or _PLACEHOLDER.fullmatch(proposed)
        ):
            issues.append("identifier")
        if proposed in used:
            issues.append("collision")
        used.add(proposed)
        if issues:
            raise ValueError(f"{key}: invalid proposal ({', '.join(issues)})")
        checked[key] = proposed
    return dict(
        target=target,
        generation=generation,
        sources=sources,
        proposals=checked,
        schema_valid=True,
        approval_required=True,
    )


def _page(root, target, generation, sources, members, request):
    offset = request.offset
    scope = Scope(target=target, selector_count=len(request.selectors), offset=offset)
    prefill = render_context(root, "bof3-namer").replace(_PREFILL_NOTE + "\n", "")
    total = sum(m.consumer_count or 1 for m in members)
    if offset >= total:
        raise ValueError("offset outside packet evidence")
    page = []
    requests = defaultdict(list)
    result = None
    cursor = 0
    for member in members:
        start = max(0, offset - cursor)
        cursor += member.consumer_count or 1
        if cursor <= offset:
            continue
        command = "list" if member.kind == "symbol" and not member.binding else "check"
        base = member.selector
        if command == "list":
            base = f"{target}@{resolve_address_symbol(member.name):08x}"
        if base not in requests[command]:
            requests[command].append(base)
        followups = [
            Request(args=Followup(command=cmd, target=target, selectors=ids))
            for cmd, ids in requests.items()
        ]
        for end in range(start + 1, (member.consumer_count or 1) + 1):
            part = member.model_copy(
                update={
                    "consumer_offset": start or None,
                    "consumers": member.consumers[start:end]
                    if member.consumers
                    else member.consumers,
                }
            )
            next_offset = cursor - (member.consumer_count or 1) + end
            packet = Packet(
                scope=scope,
                generation=generation,
                sources={m.source: sources[m.source] for m in [*page, part]},
                members=[*page, part],
                requests=followups,
                truncated=next_offset < total,
                next_offset=next_offset if next_offset < total else None,
                prefill=prefill,
            )
            candidate = packet.model_dump(exclude_none=True)
            candidate["next_offset"] = packet.next_offset
            if len(json.dumps(candidate)) >= 3390:
                if result is None:
                    raise ValueError("selected naming evidence exceeds packet budget")
                return result
            result = candidate
        page.append(part)
    return result
