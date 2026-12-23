"""Project reviewed symbol, claim and declaration facts as relationship edges."""

from __future__ import annotations

from contextlib import closing
from dataclasses import asdict
from time import sleep
from pathlib import Path

from harness.build.dependencies import IncludeSnapshot
from harness.common.paths import format_relative_path
from harness.domain.claims import (
    collect_manifest_source_addresses,
    manifest_header_paths,
)
from harness.domain.ids import FunctionId, TargetId, parse_function_id
from harness.domain.tags import parse_declaration_source_tag

from .consumers import SourceScan
from .model import Endpoint, Relationship
from .resolution import Facts, read_facts


def _consumer_scan(facts: Facts) -> SourceScan:
    return SourceScan(
        facts.root,
        manifests=facts.manifests,
        read_source=lambda path: facts.file(
            format_relative_path(facts.root, path), "lexical-consumer-input"
        )[0].decode(),
    )


def _symbol_facts(
    facts: Facts, identity: FunctionId, scan: SourceScan | None = None
) -> tuple[Relationship, ...]:
    target = identity.target.value
    manifest, claim = facts.manifest(target)
    rows, mapping = facts.map(target)
    rows = [row for row in rows if row.address == identity.address]
    entity = Endpoint.function(
        FunctionId(TargetId(target, manifest.disc_id), identity.address)
    )
    node = {
        row.name: Endpoint(target, "symbol", row.name, row.address, manifest.disc_id)
        for row in rows
    }
    result = []
    image = facts.image(target)
    boundary = image.layout.find_boundary_at(identity.address)
    owners = [row for row in rows if not row.is_alias]
    if (
        boundary is not None
        and image.body(identity.address) is not None
        and len(owners) == 1
        and owners[0].canonical_name == boundary.name
    ):
        result.append(
            Relationship(
                "supplier",
                node[owners[0].name],
                entity,
                "confirmed",
                (*image.evidence, mapping),
            )
        )
    for row in rows:
        if row.is_alias:
            result.append(
                Relationship(
                    "alias", node[row.name], node[row.alias_of], "confirmed", (mapping,)
                )
            )
    paths = collect_manifest_source_addresses(
        facts.root,
        manifest,
        read_source=lambda path: facts.file(
            format_relative_path(facts.root, path), "authored-source"
        )[0].decode(),
    )
    headers = set(manifest_header_paths(facts.root, manifest))
    for path, address in paths:
        if address != identity.address:
            continue
        name = format_relative_path(facts.root, path)
        _, proof = facts.file(name, "authored-source")
        source = Endpoint(target, "source", name, shipped_target=manifest.disc_id)
        result.append(
            Relationship("claim", entity, source, "confirmed", (claim, proof))
        )
        with closing(IncludeSnapshot(facts.root, path)) as includes:
            for header in sorted(includes.content.keys() - {path}):
                relative = format_relative_path(facts.root, header)
                content, include_proof = facts.file(relative, "literal-include")
                if content != includes.content[header]:
                    raise ValueError(
                        f"include changed while reading symbol tree: {relative}"
                    )
                headers.add(header)
                result.append(
                    Relationship(
                        "depends-on",
                        source,
                        Endpoint(
                            target, "header", relative, shipped_target=manifest.disc_id
                        ),
                        "unresolved",
                        (proof, include_proof),
                        "literal include; active compiler selection not established",
                    )
                )
    for path in sorted(headers):
        name = format_relative_path(facts.root, path)
        content, proof = facts.file(name, "source-declaration")
        for spelling, symbol in node.items():
            if (
                parse_declaration_source_tag(content.decode(), spelling)
                == identity.address
            ):
                result.append(
                    Relationship(
                        "declaration",
                        Endpoint(
                            target, "header", name, shipped_target=manifest.disc_id
                        ),
                        symbol,
                        "confirmed",
                        (proof, mapping),
                    )
                )
    if node:
        if scan is None:
            scan = _consumer_scan(facts)
        consumers, findings = scan.consumers(target, set(node))
        members = {
            address: format_relative_path(facts.root, path) for path, address in paths
        }
        for selector in sorted(consumers):
            member = parse_function_id(selector)
            if member.address != identity.address:
                _, proof = facts.file(members[member.address], "lexical-consumer-input")
                result.append(
                    Relationship(
                        "depends-on",
                        Endpoint.function(
                            FunctionId(
                                TargetId(target, manifest.disc_id), member.address
                            )
                        ),
                        entity,
                        "unresolved",
                        (claim, proof, mapping),
                        "lexical symbol reference; call or binding not established",
                    )
                )
        for finding in findings:
            source = finding.get("source")
            owner = finding.get("target", target)
            if source is not None:
                _, proof = facts.file(source, "lexical-consumer-input")
                endpoint = Endpoint(
                    owner,
                    "source",
                    source,
                    shipped_target=facts.manifests[owner].disc_id,
                )
                result.append(
                    Relationship(
                        "depends-on",
                        endpoint,
                        entity,
                        "unresolved",
                        (facts.manifest(owner)[1], proof, mapping),
                        finding["message"],
                    )
                )
    if not result:
        result.append(
            Relationship(
                "claim",
                entity,
                None,
                "unresolved",
                (claim, mapping),
                "no authored claim or tagged declaration",
            )
        )
    return tuple(result)


def symbol_batch(
    root: Path,
    selectors: list[str],
    *,
    limit: int,
    offset: int,
    target: str | None = None,
) -> dict:
    if not 1 <= len(selectors) <= 64 or not 1 <= limit <= 256 or offset < 0:
        raise ValueError("require 1-64 selectors, 1-256 rows and nonnegative offset")
    identities = [parse_function_id(value) for value in selectors]
    if target is not None and any(item.target.value != target for item in identities):
        raise ValueError("selector does not belong to naming target")
    for attempt in range(3):
        try:
            return _symbol_snapshot(root, identities, limit, offset)
        except ValueError as error:
            if not str(error).startswith("watched input entry or ancestor changed:"):
                raise
            if attempt == 2:
                raise ValueError(
                    f"symbol inputs changed during three consecutive reads: {error}"
                ) from error
            sleep(0.05 * (attempt + 1))
    raise AssertionError("unreachable symbol retry state")


def _symbol_snapshot(
    root: Path, identities: list[FunctionId], limit: int, offset: int
) -> dict:
    results = {}
    with read_facts(root) as facts:
        scan = None
        for identity in identities:
            if identity.value in results:
                continue
            owner = identity.target.value
            if owner not in facts.manifests:
                results[identity.value] = {
                    "selector": identity.value,
                    "error": "unknown target",
                }
                continue
            symbols, mapping = facts.map(owner)
            matches = [row for row in symbols if row.address == identity.address]
            if matches and scan is None:
                scan = _consumer_scan(facts)
            edges = _symbol_facts(facts, identity, scan)
            total = max(len(edges), len(matches))
            end = offset + limit
            results[identity.value] = {
                "selector": identity.value,
                "scope": owner,
                "map": asdict(mapping),
                "binding": "missing"
                if not matches
                else "unique"
                if len(matches) == 1
                else "multiple",
                "symbols": [asdict(row) for row in matches[offset:end]],
                "symbol_count": len(matches),
                "relationship_count": len(edges),
                "relationships": [
                    {**asdict(edge), "group": edge.group} for edge in edges[offset:end]
                ],
                "truncated": end < total,
                "next_offset": end if end < total else None,
            }
    return {
        "schema": "harness.symbol-batch/v1",
        "members": [results[item.value] for item in identities],
    }


def symbol_tree(root: Path, selector: str) -> tuple[Relationship, ...]:
    """Return relation edges with shared endpoints rather than copied declarations."""
    identity = parse_function_id(selector)
    with read_facts(root) as facts:
        return _symbol_facts(facts, identity)
