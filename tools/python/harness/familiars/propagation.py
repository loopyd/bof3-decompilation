"""Require proven supplier edges before a foreign spelling may be propagated."""

from __future__ import annotations

from collections.abc import Iterable, Mapping
from pathlib import Path
import re

from harness.common.lexicon import mask_c_text
from harness.domain.functions import parse_function_records
from harness.domain.ids import FunctionId

from .calls import _original_calls
from .resolution import Facts, read_facts


def caller_spellings(root, manifests, supplier, address):
    """Find candidate caller names only for explicitly reviewed all-load edges."""
    from harness.domain.symbols import load_map, map_path

    for owner, manifest in manifests.items():
        if not any(
            row.context == "all-loads"
            and row.supplier.disc_id == manifests[supplier].disc_id
            and row.supplier_address == address
            for row in manifest.game_residency
        ):
            continue
        rows = [
            row for row in load_map(map_path(root, owner)) if row.address == address
        ]
        if len(rows) > 1 or (rows and rows[0].is_alias):
            raise ValueError(f"ambiguous caller binding at {owner}@{address:08x}")
        yield owner, rows[0].name if rows else f"func_{address:08X}"


_NO_RESIDENCY = "foreign game-code residency is not established for all loads"


def _residency_contexts(manifest, address):
    return {
        row.context
        for row in manifest.game_residency
        if row.supplier_address == address
    }


def foreign_supplier_errors(
    root: Path,
    manifests,
    supplier: str,
    address: int,
    consumers: Mapping[str, Iterable[str]],
    spellings: Mapping[str, str],
) -> dict[str, str | None]:
    """Require a guarded manifest generation before accepting any caller."""
    # The planning inventory can only reject a complete set. Recheck every
    # consumer together if even one may have an all-load supplier.
    if not any(
        "all-loads" in _residency_contexts(manifests[owner], address)
        for owner in consumers
    ):
        return dict.fromkeys(consumers, _NO_RESIDENCY)
    with read_facts(root) as facts:
        return {
            owner: _supplier_error(
                facts, supplier, owner, address, sources, spellings[owner]
            )
            for owner, sources in consumers.items()
        }


def weak_import_span(content: bytes, spelling: str, address: int) -> tuple[int, int]:
    """Locate the sole literal import in a caller's binding-only support file."""
    from harness.domain.symbols import parse_weak_symbol_bindings

    text = mask_c_text(content.decode())
    token = re.escape(spelling.encode())
    match = re.search(
        rb"(?m)^[ \t]*WEAK_SYMBOL_AT\(("
        + token
        + rb"),[ \t]*0x"
        + f"{address:08X}".encode()
        + rb"\);[ \t]*$",
        content,
    )
    if (
        not match
        or len(re.findall(rb"\b" + token + rb"\b", content)) != 1
        or parse_weak_symbol_bindings(text).get(spelling) != address
    ):
        raise ValueError(f"expected one literal weak binding for {spelling}")
    return match.span(1)


def _supplier_error(
    facts: Facts,
    supplier: str,
    owner: str,
    address: int,
    sources: Iterable[str],
    spelling: str,
) -> str | None:
    """Require residency in every declared context and each edited source.

    An edit is not scoped to a particular game load. Only a declaration that
    explicitly covers all loads may authorize a source-wide rewrite.
    """
    manifest, _ = facts.manifest(owner)
    contexts = _residency_contexts(manifest, address)
    if "all-loads" not in contexts:
        return _NO_RESIDENCY
    token = re.compile(r"\b" + re.escape(spelling) + r"\b")
    sources = tuple(sources)
    if not any(
        source in manifest.sources or source in manifest.support_sources
        for source in sources
    ):
        return "foreign binding lacks an authored caller"
    for source in sources:
        if source.endswith(".h"):
            # Headers declare the symbol; the .c sources are the callers this
            # binding check verifies, so a declaration-only header is not a caller.
            continue
        content, _ = facts.file(source, "foreign-rename-consumer")
        if source in manifest.support_sources and source.endswith("_symbols.c"):
            weak_import_span(content, spelling, address)
            continue
        text = content.decode()
        members = list(parse_function_records(text, validate_progress=False))
        records = [
            member
            for member in members
            if token.search(
                mask_c_text(
                    text[member.implementation_start : member.implementation_end]
                )
            )
        ]
        if not records:
            # A macro-expanded caller hides the symbol call in the macro body
            # (for example WORKAREA_RESET), not in the implementation text.
            # Identify such callers from the reviewed binary call graph.
            for member in members:
                try:
                    edges = _original_calls(
                        facts, FunctionId(manifest.id, member.address), "all-loads"
                    )
                except (OSError, ValueError, RuntimeError):
                    continue
                if any(edge.destination_address == address for edge in edges):
                    records.append(member)
        if not records:
            return f"{source}: foreign reference has no authored caller identity"
        for record in records:
            identity = FunctionId(manifest.id, record.address)
            matching = [
                edge
                for edge in _original_calls(facts, identity, "all-loads")
                if edge.destination_address == address
            ]
            if any(
                edge.destination_address == address
                and (
                    edge.status != "confirmed"
                    or edge.destination is None
                    or edge.destination.target != supplier
                )
                for context in contexts - {"all-loads"}
                for edge in _original_calls(facts, identity, context)
            ):
                return f"{source}: a scoped residency claim conflicts with all loads"
            if not matching or any(
                edge.status != "confirmed"
                or edge.destination is None
                or edge.destination.target != supplier
                for edge in matching
            ):
                return f"{source}: foreign supplier is not confirmed for all loads"
    return None
