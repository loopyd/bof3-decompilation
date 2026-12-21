"""Prepare foreign source edits without granting authority to write them."""

from __future__ import annotations

import re
import time
from collections import defaultdict
from concurrent.futures import ThreadPoolExecutor
from contextlib import closing
from contextvars import copy_context
from harness.common.models import HarnessRecord, dataclass
from functools import lru_cache
from pathlib import Path

from harness.common.inputs import InputBatch, relative
from harness.common.lease import require_writer
from harness.common.lexicon import mask_c_text
from harness.common.stages import stage as _stage
from harness.common.observation import PathWatch
from harness.common.resources import target_compile_limits
from harness.domain.cache import collect_manifest_inventory
from harness.domain.tags import parse_declaration_kind_tag, parse_declaration_source_tag
from harness.familiars.calls import unused_header_site, unresolved_transfer_blockers
from harness.familiars.occurrences import (
    bind_direct_occurrences,
    retained_callsites,
    rewrite_occurrences,
)
from harness.familiars.resolution import read_facts

from .assembly import extern_declaration_address
from .combined import CombinedEdit, Replacement, load_planned_manifests
from .mounts import shared_mounts
from .preservation import (
    UnresolvedCapture,
    discover_prospective_headers,
    guard_prospective_programs,
    preprocess_prospective_sources,
    verify_prospective_view,
    prospective_view,
    verify_prospective_batch,
)


def verify_census_current(root: Path, census: dict) -> None:
    """Recheck shared census files, negative lookups, catalog and programs."""
    require_writer(root)
    paths, directories = census["inventory"]
    with (
        guard_prospective_programs(root, census["programs"]),
        closing(
            PathWatch(
                {root / name for name in paths},
                directories={root / name for name in directories},
                namespace_only=True,
            )
        ) as watch,
        InputBatch(root) as batch,
    ):
        if _inventory(root) != census["inventory"]:
            raise ValueError("transaction census manifest membership changed")
        for name, expected in census["inputs"].items():
            state, _ = batch.read(root / name, max_bytes=64 << 20, single_link=True)
            if (None if state is None else {"sha256": state["sha256"]}) != expected:
                raise ValueError(f"transaction census input changed: {name}")
        watch.validate()


@dataclass(frozen=True)
class ProspectiveForeignEdit(HarnessRecord):
    before: dict[str, bytes | None]
    after: dict[str, bytes | None]
    proofs: dict[str, dict]
    relationship_inputs: dict[str, str | None]
    manifest_inventory: tuple[tuple[str, ...], tuple[str, ...]]
    census_inputs: dict
    requests: dict
    spans: tuple[Replacement, ...]
    sources: dict[str, list[str]]

    def verify_current(self, root: Path, *, published: bool = False) -> None:
        """Refuse drift in proposed edit bytes, dependency inputs or residency evidence."""
        require_writer(root)
        paths, directories = self.manifest_inventory
        proof_views = (*self.proofs.values(), self.census_inputs)
        programs = (
            description for view in proof_views for description in view["programs"]
        )
        with (
            guard_prospective_programs(root, programs),
            closing(
                PathWatch(
                    {root / name for name in paths},
                    directories={root / name for name in directories},
                    namespace_only=True,
                )
            ) as watch,
            InputBatch(root) as inputs,
        ):
            if _inventory(root) != self.manifest_inventory:
                raise ValueError("foreign rename manifest membership changed")

            def read(name):
                return inputs.read(root / name, max_bytes=64 << 20, single_link=True)

            planned = self.after if published else self.before
            for name, content in planned.items():
                if read(name)[1] != content:
                    raise ValueError(f"foreign rename planned input changed: {name}")
            for view in proof_views:
                for name, expected in view["inputs"].items():
                    if published and name in planned:
                        continue
                    state, _ = read(name)
                    current = None if state is None else {"sha256": state["sha256"]}
                    if current != expected:
                        raise ValueError(f"foreign native input changed: {name}")
            for name, expected in self.relationship_inputs.items():
                if published and name in planned:
                    continue
                state, _ = read(name)
                if (None if state is None else state["sha256"]) != expected:
                    raise ValueError(f"foreign relationship input changed: {name}")
            watch.validate()
            if _inventory(root) != self.manifest_inventory:
                raise ValueError("foreign rename manifest membership changed")


def _inventory(root):
    paths, directories = collect_manifest_inventory(root)
    return tuple(paths), tuple(directories)


def _header_binding_address(
    content: bytes, line: int, name: str, *, word=False
) -> int | None:
    """Require a unique, tagged declaration at the attributed header line."""
    text = content.decode()
    if word:
        from harness.match.word_views import word_declaration

        return word_declaration(text, name, line=line)
    lexical = mask_c_text(text)
    lines = lexical.splitlines()
    symbol = re.escape(name)
    from harness.match.members import resident_declaration, scratch_pointer_declaration

    if address := scratch_pointer_declaration(text, name, line=line):
        return address
    if not 1 <= line <= len(lines) or len(re.findall(rf"\b{symbol}\b", lexical)) != 1:
        return None
    from harness.match.storage import tagged_object

    obj = tagged_object(text, lexical, name)
    if obj and obj[2] == line:
        return obj[0]
    declaration = lines[line - 1]
    if address := resident_declaration(text, declaration, name):
        return address
    if parse_declaration_kind_tag(text, name) == "unknown":
        if re.fullmatch(
            rf"\s*extern\s+volatile\s+u8\s*\*\s*{symbol}\s*;\s*", declaration
        ):
            return parse_declaration_source_tag(text, name)
        record = re.fullmatch(
            rf"\s*extern\s+volatile\s+(\w+)\s+{symbol}\[\];\s*", declaration
        )
        if record and re.search(
            rf"\btypedef\s+struct\s+{record[1]}\s*\{{[^{{}}]+\}}\s*{record[1]}\s*;",
            lexical,
        ):
            return parse_declaration_source_tag(text, name)
    # A handler typedef may declare one pointer or a volatile array of pointers.
    handler = re.fullmatch(
        rf"\s*extern\s+(?:const\s+volatile\s+)?(\w+)\s+{symbol}(?:\[\])?;\s*",
        declaration,
    )
    if (
        handler
        and re.search(rf"(?m)^[ \t]*typedef void \(\*{handler[1]}\)\(void\);", lexical)
        and parse_declaration_kind_tag(text, name)
        in {"unknown", "table", "rodata", "data"}
    ):
        return parse_declaration_source_tag(text, name)
    if re.fullmatch(
        rf"\s*extern\s+(?:const\s+)?(?:volatile\s+)?[us](?:8|16|32)\s+{symbol}\[\](?:\[[1-9]\d*\])?;\s*",
        declaration,
    ) and parse_declaration_kind_tag(text, name) in {
        "unknown",
        "table",
        "rodata",
        "data",
    }:
        return parse_declaration_source_tag(text, name)
    from harness.match.members import string_declaration

    if address := string_declaration(text, declaration, name):
        return address
    table = re.fullmatch(rf"\s*extern\s+(\w+)\s+{symbol}\s*;\s*", declaration)
    if table is None:
        return extern_declaration_address(text, declaration, name)
    tag = re.escape(table[1])
    if (
        re.search(rf"\btypedef\s+struct\s+{tag}\s*\{{[^{{}}]+\}}\s*{tag}\s*;", lexical)
        and parse_declaration_kind_tag(text, name) == "table"
    ):
        return parse_declaration_source_tag(text, name)
    return None


def unused_header_declarations(
    census, manifest, planned, old, new, *, data, manifests=None
):
    """Identify foreign units whose only occurrence is the edited declaration."""
    from harness.familiars.calls import has_local_prototype

    header_binding = lru_cache(maxsize=128)(_header_binding_address)
    # A source can include another target's internal header, so the
    # declaration is verified against the manifest owning that header.
    header_owner = {}
    if manifests:
        for candidate in manifests.values():
            for owned in candidate.headers:
                header_owner.setdefault(owned, candidate)
    sites = {}
    for source, unit in census["units"].items():
        owner = unit["target"]
        if (
            owner == manifest.id.value
            or source in planned.before
            or not source.endswith(".c")
            or set(unit["expanded_mentions"]) != {old}
            or unit["mentions"]
            or unit["assembly_mentions"]
            or unit["dependency_mentions"]
        ):
            continue
        site = unused_header_site(unit, old)
        if not site or site[0] not in planned.before:
            continue
        header, line = site
        if data:
            if any(
                header_binding(
                    inputs[header], line, name, word=census.get("word_views", False)
                )
                != census["scope"][1]
                for inputs, name in ((planned.before, old), (planned.after, new))
            ):
                continue
        # Verify the declaration against the manifest owning its header,
        # which may differ from the source's own target.
        elif not has_local_prototype(
            unit,
            old,
            (header_owner.get(header) or manifests.get(owner) or manifest)
            if manifests
            else manifest,
            planned.before.__getitem__,
            unused_address=census["scope"][1],
        ):
            continue
        before = planned.before[header].splitlines()[line - 1]
        after = planned.after[header].splitlines()[line - 1]
        if before.replace(old.encode(), new.encode()) == after:
            sites[source] = (owner, header, line, old, new)
    return sites


def foreign_census_requirements(
    census, supplier, spelling, *, data=False, edited_data=(), prove_local_aliases=False
):
    """Separate editable candidates from evidence that cannot authorize a write."""
    candidates = defaultdict(list)
    excluded = set()
    blockers = []
    for source, unit in sorted(census["units"].items()):
        target = unit["target"]
        if target == supplier or source in census.get("unused_prototypes", {}):
            continue
        authored = set(unit["mentions"])
        assembly = set(unit["assembly_mentions"])
        expanded = set(unit["expanded_mentions"])
        dependencies = set(unit["dependency_mentions"])
        if not (authored or assembly or expanded or dependencies):
            continue
        if (data or prove_local_aliases) and not dependencies:
            verified = census.get("local_aliases", {}).get(source, {}).keys()
            authored -= verified
            assembly -= verified
            expanded -= verified
            if not (authored or assembly or expanded):
                continue
        if (
            data
            and target in census.get("local_data", {})
            and not dependencies
            and (
                (authored == {spelling} and (assembly | expanded) <= authored)
                or (
                    (
                        prove_local_aliases
                        or (target, census["local_data"][target], spelling)
                        in edited_data
                    )
                    and expanded == {spelling}
                    and not authored
                    and not assembly
                    and unused_header_site(unit, spelling)
                )
            )
        ):
            # The combined proof must check the target's own data binding.
            continue
        caller_spellings = census.get("caller_spellings", {})
        # An undetected target whose source never spells the old name uses its
        # own symbol for the address; it is not part of this rename's consumers.
        if target not in caller_spellings and spelling not in (
            authored | assembly | expanded | dependencies
        ):
            excluded.add(target)
            continue
        caller_name = caller_spellings.get(target, spelling)
        if dependencies or (assembly | expanded) - authored or authored - {caller_name}:
            blockers.append(
                (target, source, "unsupported alias, expansion or assembler dependency")
            )
        elif (
            source.endswith(".c")
            and caller_name in authored
            and caller_name in assembly
        ):
            candidates[target].append(source)
        else:
            blockers.append(
                (target, source, "foreign spelling has no proven direct authored call")
            )
    original_sites = {
        owner: {row["site"] for row in sites}
        for owner, sites in census["original_sites"].items()
        if owner != supplier
    }
    blockers.extend(unresolved_transfer_blockers(census["unresolved_sites"]))
    # Owners in `excluded` were skipped above: their sources name the address
    # under their own reviewed symbol, outside this rename's consumer set.
    for owner in sorted(original_sites.keys() - candidates.keys() - excluded):
        sites = census["original_sites"][owner]
        # A numeric JAL in a retained assembly section pins its bytes: there
        # is no literal for this rename to rewrite, so the transfer stays in
        # the receipt without an attributed caller.
        if sites and all(
            site["kind"] == "jal"
            and site["source"] is None
            and site.get("retained_sha256")
            for site in sites
        ):
            continue
        # A numeric JAL in unchanged ASM has no literal to rewrite. Keep the
        # transfer in the receipt without attributing it to a loaded overlay.
        if (
            prove_local_aliases
            and (
                (
                    census.get("retained_label")
                    and spelling == f"func_{census['scope'][1]:08X}"
                )
                or (
                    data
                    and spelling == f"D_{census['scope'][1]:08X}"
                    and all(
                        "requested_slot" in site and site.get("unresolved_supplier")
                        for site in census["original_sites"][owner]
                    )
                )
            )
            and not any(unit["target"] == owner for unit in census["units"].values())
            and original_sites[owner]
            and all(
                site.get("unmapped_jal") == census["scope"][1]
                and site["kind"] == "jal"
                and site["source"] is None
                and site.get("retained_sha256")
                for site in census["original_sites"][owner]
            )
        ):
            continue
        if prove_local_aliases and len(census["original_sites"][owner]) == 1:
            site = census["original_sites"][owner][0]
            if (
                site.get("unresolved_supplier")
                and site.get("retained_sha256")
                and site["source"] is None
                and site["kind"] == "jal"
                and owner != census["scope"][0]
            ):
                continue
        if prove_local_aliases:
            sites = census["original_sites"][owner]
            authored = [s for s in sites if s["source"]]
            raw = f"func_{census['scope'][1]:08X}"
            if authored:
                source = authored[0]["source"]
                claim = census.get("local_aliases", {}).get(source, {}).get(raw, {})
                if (
                    claim.get("unresolved_supplier")
                    and claim["owner"] == owner
                    and claim["sites"] == [s["site"] for s in authored]
                    and all(s["source"] == source for s in authored)
                    and all(
                        s.get("retained_sha256") and s.get("unresolved_supplier")
                        for s in sites
                        if not s["source"]
                    )
                    and claim["address"] == census["scope"][1]
                ):
                    continue
        blockers.append(
            (owner, "", "original foreign calls have no authored candidate")
        )
    return dict(candidates), original_sites, blockers


def prepare_foreign_edit(
    root: Path,
    supplier: str,
    address: int,
    old: str,
    new: str,
    sources: dict[str, list[str]],
    binding_before: dict[str, bytes],
    binding_after: dict[str, bytes],
    *,
    census: dict,
    verify=True,
) -> ProspectiveForeignEdit:
    """Build only proven source spans and compare all dispatched group members.

    The caller supplies the exact planned binding views under a writer lease.
    This routine neither applies the source plan nor publishes any binding.
    """
    require_writer(root)
    if not sources or any(not paths for paths in sources.values()):
        raise ValueError("foreign proof requires an explicit affected target roster")
    if binding_before.keys() != binding_after.keys():
        raise ValueError("foreign proof requires paired binding inputs")
    from harness.familiars.propagation import weak_import_span

    source_names = [name for paths in sources.values() for name in paths]
    for name in (*source_names, *binding_before):
        if relative(name) != name:
            raise ValueError(
                "foreign input paths must use canonical repository-relative names"
            )
    if (
        len(set(source_names)) != len(source_names)
        or set(source_names) & binding_before.keys()
    ):
        raise ValueError("foreign proof has duplicate source or binding paths")
    if census["scope"] != (supplier, address, old):
        raise ValueError(
            "foreign census does not bind the planned supplier, address and spelling"
        )
    candidates, original_sites, blockers = foreign_census_requirements(
        census, supplier, old
    )
    if blockers:
        target, source, reason = blockers[0]
        raise ValueError(
            f"foreign census is unresolved: {target} {source}: {reason} ({len(blockers)} findings)"
        )
    # The census roster covers proven .c call sites. Internal headers and
    # assembly files are declaration artifacts rewritten through the combined
    # view; the census never produces candidates for them.
    if candidates != {
        owner: sorted(name for name in names if name.endswith(".c"))
        for owner, names in sources.items()
        if any(name.endswith(".c") for name in names)
    }:
        raise ValueError("foreign source roster differs from guarded census")
    with closing(
        PathWatch({root / name for name in [*source_names, *binding_before]})
    ) as watch:
        before, after = dict(binding_before), dict(binding_after)
        requests = {}
        spans = []
        with read_facts(root) as facts:
            for paths in sources.values():
                for name in paths:
                    before[name], _ = facts.file(name, "foreign-rename-source")
            authored = {}
            retained = {}
            work = []
            for owner, paths in sorted(sources.items()):
                retained[owner] = retained_callsites(
                    facts,
                    owner,
                    supplier,
                    address,
                    census["original_sites"].get(owner, ()),
                )
                spelling = census.get("caller_spellings", {}).get(owner, old)
                manifest, _ = facts.manifest(owner)
                imports = {
                    name
                    for name in paths
                    if name in manifest.support_sources and name.endswith("_symbols.c")
                }
                paths = authored[owner] = sorted(set(paths) - imports)
                if imports and (verify or not paths):
                    raise ValueError("weak imports need a combined native caller proof")
                for name in sorted(imports):
                    unit = census["units"][name]
                    if (
                        not name.endswith("_symbols.c")
                        or unit["expanded_mentions"]
                        or unit["dependency_mentions"]
                    ):
                        raise ValueError(f"unsupported foreign support use: {name}")
                    first, last = weak_import_span(before[name], spelling, address)
                    spans.append(
                        Replacement(name, first, last, spelling.encode(), new.encode())
                    )
                    after[name] = (
                        before[name][:first] + new.encode() + before[name][last:]
                    )
                # The census roster covers .c call sites; internal headers are
                # declaration artifacts rewritten through the combined view, so
                # they stay out of the foreign proof. Their captured PRE bytes
                # remain the after view unchanged.
                call_units = sorted(name for name in paths if name.endswith(".c"))
                for name in paths:
                    if not name.endswith(".c"):
                        after[name] = before[name]
                work.append((owner, spelling, call_units))

            def prepare_owner(item):
                """Preprocess, bind and rewrite one owner's call units."""
                owner, spelling, call_units = item
                preprocessing = preprocess_prospective_sources(root, call_units)
                expanded = preprocessing["expanded"]
                selectors, calls = set(), {}
                owner_spans, owner_after = [], {}
                for name in call_units:
                    plan = bind_direct_occurrences(
                        facts,
                        owner,
                        name,
                        supplier,
                        address,
                        spelling,
                        expanded=expanded[name],
                    )
                    if selectors.intersection(plan.selectors):
                        raise ValueError("foreign proof repeats an authored selector")
                    selectors.update(plan.selectors)
                    calls.update(
                        {
                            selector: [
                                {
                                    "spelling": spelling,
                                    "new_spelling": new,
                                    "destination": address,
                                    "lines": list(lines),
                                    "sites": list(sites),
                                    "shifted_call": len(sites) == 1,
                                }
                            ]
                            for selector, lines, sites in plan.callsites
                        }
                    )
                    owner_after[name] = rewrite_occurrences(
                        before[name], plan, spelling, new
                    )
                    text = before[name].decode("utf-8")
                    owner_spans.extend(
                        Replacement(
                            name,
                            len(text[:first].encode()),
                            len(text[:last].encode()),
                            spelling.encode(),
                            new.encode(),
                        )
                        for first, last in plan.spans
                    )
                return (
                    owner,
                    (sorted(selectors), calls, preprocessing),
                    owner_spans,
                    owner_after,
                )

            # Owner preparation is independent: each owner preprocesses its own
            # call units and binds them without touching another owner's state.
            # Each worker rechecks the caller's writer lease through a copied
            # context, the same pattern _verify_views uses.
            with ThreadPoolExecutor(max_workers=min(8, max(1, len(work)))) as pool:
                pending = [
                    pool.submit(copy_context().run, prepare_owner, item)
                    for item in work
                ]
                for future in pending:
                    owner, entry, owner_spans, owner_after = future.result()
                    after.update(owner_after)
                    spans.extend(owner_spans)
                    requests[owner] = entry
            relationship_inputs = facts.digests()
            inventory = facts.manifest_inventory
        if census["inventory"] != inventory:
            raise ValueError("foreign census and relationship inventories differ")
        planned_sites = {
            owner: retained[owner]
            | {
                site
                for checks in calls.values()
                for row in checks
                for site in row["sites"]
            }
            for owner, (_, calls, _) in requests.items()
        }
        # The occurrence proof covers the dispatched foreign owners in
        # `requests`. Census owners outside that roster are receipt-only: their
        # transfers are retained assembly JALs, excluded overlays or local-alias
        # claims that pin their bytes without an authored caller, so they are
        # reviewed but not part of this rename's proof.
        reviewed_sites = {
            owner: sites for owner, sites in original_sites.items() if owner in requests
        }
        if planned_sites != reviewed_sites:
            _only_orig = sorted(reviewed_sites.keys() - planned_sites.keys())
            _only_plan = sorted(planned_sites.keys() - reviewed_sites.keys())
            _site_diff = {
                o: (
                    sorted(reviewed_sites[o] - planned_sites[o]),
                    sorted(planned_sites[o] - reviewed_sites[o]),
                )
                for o in sorted(reviewed_sites.keys() & planned_sites.keys())
                if reviewed_sites[o] != planned_sites[o]
            }
            raise ValueError(
                "foreign occurrence proof omits or adds reviewed original callsites; "
                f"only_original_owners={_only_orig!r} only_planned_owners={_only_plan!r} "
                f"site_diff(owner=(omitted,added))={_site_diff!r}"
            )
        proofs = {}
        for owner, (selectors, calls, preprocessing) in (
            requests.items() if verify else ()
        ):
            names = set(sources[owner]) | binding_before.keys()
            proofs[owner] = verify_prospective_view(
                root,
                owner,
                selectors,
                {name: before[name] for name in names},
                {name: after[name] for name in names},
                callsites=calls,
                authored_sources=sources[owner],
                preprocessing=preprocessing,
            )
        watch.validate()
        if _inventory(root) != inventory:
            raise ValueError(
                "foreign rename manifest membership changed during preparation"
            )
    edit = ProspectiveForeignEdit(
        before,
        after,
        proofs,
        relationship_inputs,
        inventory,
        {key: census[key] for key in ("inputs", "programs")},
        requests,
        tuple(spans),
        authored,
    )
    edit.verify_current(root)
    return edit


def _verify_views(owners, verify, manifests, separate):
    """Keep each sandbox pair together and report results in target order."""
    jobs, limits = target_compile_limits(owners)

    batches = []
    current = []
    claimed = set()
    for owner, count in owners.items():
        manifest = manifests[owner]
        paths = set(manifest.sources + manifest.support_sources)
        if count > 3 or owner in separate:
            batches.append([owner])
            continue
        if len(current) == 6 or claimed.intersection(paths):
            batches.append(current)
            current = []
            claimed.clear()
        current.append(owner)
        claimed.update(paths)
    if current:
        batches.append(current)

    def inspect(batch):
        return verify_prospective_batch(
            [verify(owner, limits[owner]) for owner in batch]
        )

    results = {}
    failures = []
    pool = ThreadPoolExecutor(max_workers=jobs)
    try:
        pending = [pool.submit(copy_context().run, inspect, batch) for batch in batches]
        for batch, future in zip(batches, pending, strict=True):
            try:
                results.update(zip(batch, future.result(), strict=True))
            except UnresolvedCapture as error:
                scope = (
                    batch[0]
                    if len(batch) == 1
                    else f"unresolved batch [{', '.join(batch)}]"
                )
                failures.append(f"{scope}: {error}")
    finally:
        pool.shutdown(wait=True, cancel_futures=True)
    if failures:
        raise UnresolvedCapture("; ".join(failures))
    return {owner: results[owner] for owner in owners}


def _moved_table_reader(planned, source, claim, renames):
    """Allow only the reader's own function spelling to change across a move."""
    from harness.domain.functions import parse_function_records

    if source not in planned.moves or claim["kind"] != "data" or "copy" not in claim:
        return False
    before = planned.before[source]
    after = planned.after[planned.moves[source]]
    records = parse_function_records(before.decode(), validate_progress=False)
    if len(records) != 1 or records[0].address != claim["caller"]:
        return False
    reader = records[0]
    return any(
        reader.kind == "function"
        and reader.spelling == old
        and old != new
        and before.count(old.encode()) == 1
        and after == before.replace(old.encode(), new.encode())
        for old, new in renames
    )


def verify_data_expansion(path, pre, post, old, new):
    """Pair aliases and repeated macro arguments at each source line."""
    if Path(path).suffix == ".s":
        # Assembly has no C expansion. Only an unchanged, unrelated unit
        # can pass without per-line counts.
        if (
            pre != post
            or not pre["assembly_sha256"]
            or any(
                {old, new}.intersection(pre[key])
                for key in ("mentions", "assembly_mentions", "dependency_mentions")
            )
        ):
            raise ValueError(f"data rename affects assembly: {path}")
        return

    def uses(unit, name):
        return (
            {
                line: counts[name]
                for line, counts in unit["expanded_counts"].items()
                if name in counts
            },
            {
                (header, line): counts[name]
                for header, lines in unit["expanded_headers"].items()
                for line, counts in lines.items()
                if name in counts
            },
            name in unit["assembly_mentions"],
        )

    if uses(pre, old) != uses(post, new) or any(uses(post, old)) or any(uses(pre, new)):
        raise ValueError(f"data expansion changed: {path}")


def binding_group(plans):
    """Shared labels require one definition and explicit import maps."""
    return bool(plans) and all(
        p.address is not None
        and len(p.group) > 1
        and p.group
        == {q.target for q in plans if q.address == p.address and q.new == p.new}
        and sum(bool(q.source) for q in plans if q.address == p.address) == 1
        for p in plans
    )


def combined_calls(views):
    """Keep every destination even when several groups share a caller."""
    bindings = {}
    for view in views:
        for owner, claims in view.get("binding_calls", {}).items():
            for selector, claim in claims.items():
                key = owner, selector, claim["destination"]
                if bindings.setdefault(key, claim) != claim:
                    raise ValueError(f"conflicting static call claims: {selector}")
    return bindings


def _grouped_pointer_debt(rows, names, groups, *, word_views=False):
    from .schema import ADDRESS_RE

    if len(rows) < 2 or any(len(entries) != 1 for entries in rows.values()):
        return False
    first = next(
        (
            entries[0]
            for entries in rows.values()
            if not entries[0]["old"].startswith("D_")
        ),
        None,
    )
    if first is None:
        return False
    old, new = first["old"], first["new"]
    accepted = [first]
    if word_views:
        accepted.append({**first, "old": f"D_{first['address']:08X}"})
    suffix = ADDRESS_RE.search(old)
    return (
        suffix is not None
        and suffix.start() > 0
        and suffix.group() == f"{first['address']:08X}"
        and suffix.end() == len(old)
        and all(
            groups.get(owner) == rows.keys()
            and entries[0] in accepted
            and names.get(owner) == [(entries[0]["old"], new)]
            for owner, entries in rows.items()
        )
    )


def verify_combined_edit(
    root: Path,
    planned: CombinedEdit,
    edits: list[ProspectiveForeignEdit],
    authored: dict[str, set[str]],
    members: dict[str, set[str]],
    names: dict[str, list[tuple[str, str]]],
    *,
    census: dict,
    local_data: dict,
    local_aliases: dict,
    groups: dict[str, frozenset[str]],
    weak_origins: dict[str, list[tuple[str, str, int]]] | None = None,
    support_sources: dict[str, set[str]] | None = None,
    data_rows: dict[str, list[dict]] | None = None,
    retained_references: dict | None = None,
    prototypes=(),
) -> ProspectiveForeignEdit:
    """Verify every affected target with the same composed PRE/POST inputs."""
    require_writer(root)
    stage_start = time.monotonic()
    inventory = census["inventory"]
    if any(edit.manifest_inventory != inventory for edit in edits):
        raise ValueError("combined proof requires one manifest inventory")
    sources = {owner: set(paths) for owner, paths in authored.items()}
    support_sources = support_sources or {}
    data_rows = data_rows or {}
    # A batch can rename the same spelling in several independently loaded
    # images. Resolve each phase through its own target's reviewed row.

    edited = {}
    for owner, rows in data_rows.items():
        for row in rows:
            for phase, key in (("pre", "old"), ("post", "new")):
                identity = phase, owner, row[key]
                if edited.setdefault(identity, row["address"]) != row["address"]:
                    raise ValueError("ambiguous target data spelling in combined edit")
    from harness.familiars.calls import sibling_hook

    retained_references = retained_references or {}
    independent = {}
    aliases = {}
    peer_labels = set()
    for (supplier, destination, spelling), claims in local_aliases.items():
        data_address = edited.get(("pre", supplier, spelling))
        if data_address is None:
            if not any(
                old == spelling and old != new for old, new in names.get(supplier, ())
            ):
                raise ValueError("alias proof requires an edited function supplier")
            peer_labels.update(
                name for bindings in claims.values() for name in bindings
            )
        elif data_address != destination:
            raise ValueError("alias proof differs from the edited data supplier")
        for source, bindings in claims.items():
            for binding, claim in bindings.items():
                owner = claim["owner"]
                if consumer := claim.get("declared_consumer"):
                    use = claims.get(consumer, {}).get(binding, {})
                    if (
                        use.get("owner") != claim.get("declaration_owner", owner)
                        or use.get("kind") != "data"
                        or use.get("address") != destination
                        or "address_site" not in use
                    ):
                        raise ValueError(
                            f"missing data consumer for {source} {binding}"
                        )
                if source in planned.before:
                    if source in planned.moves:
                        allowed = source in sources.get(
                            owner, ()
                        ) and _moved_table_reader(
                            planned, source, claim, names.get(owner, ())
                        )
                    else:
                        allowed = (
                            (
                                claim["kind"] in {"function", "declaration"}
                                or owner == supplier
                                and sibling_hook(
                                    claim,
                                    retained_references.get(
                                        (owner, source, spelling), (None, {})
                                    )[1],
                                )
                            )
                            and source in sources.get(owner, ())
                            or claim["kind"] == "export"
                            and source in support_sources.get(owner, ())
                        )
                    if not allowed or any(
                        span.path == source
                        and binding.encode() in (span.original, span.replacement)
                        for span in planned.replacements
                    ):
                        raise ValueError(f"local alias source also edited: {source}")
                key = owner, source, binding
                if aliases.setdefault(key, claim) != claim:
                    raise ValueError("conflicting local alias claims")
    overlay_imports = {}
    for (supplier, destination, spelling), peers in local_data.items():
        if not any(
            row["address"] == destination and row["old"] == spelling
            for row in data_rows.get(supplier, ())
        ):
            raise ValueError("independent storage requires an edited data supplier")
        for owner, address in peers.items():
            if edited.get(("pre", owner, spelling)) == address:
                continue
            if address == destination:
                overlay_imports.setdefault((owner, spelling), set()).add(supplier)
            if (
                owner in names
                or independent.setdefault((owner, spelling), address) != address
            ):
                raise ValueError("inconsistent peer data binding")
    selectors = {owner: set(rows) for owner, rows in members.items()}
    callsites = defaultdict(lambda: defaultdict(list))
    for (owner, selector, _), claim in census.get("binding_calls", {}).items():
        if selector not in selectors.get(owner, ()):
            raise ValueError(f"static call lacks a selected native member: {selector}")
        callsites[owner][selector].append(claim)
    pointer_owners = {
        owner
        for (owner, _, _), (_, claim) in retained_references.items()
        if claim["kind"] == "pointer"
    }
    references = {key: (key[2], claim) for key, claim in aliases.items()}
    if references.keys() & retained_references.keys():
        raise ValueError("retained reference overlaps a local alias")
    references.update(retained_references)

    for (owner, source, name), (replacement, claim) in references.items():
        if claim["kind"] == "call":
            sites = claim["sites"]
            shifted = name == replacement and len(sites) == 1
            selector = f"{owner}@{claim['caller']:08x}"
            callsites[owner][selector].append(
                {
                    "spelling": name,
                    "new_spelling": replacement,
                    "destination": claim["address"],
                    "lines": claim["lines"],
                    "sites": sites,
                    "shifted_call": shifted,
                    "expanded_argument": len(sites) > 1
                    and (name == replacement or claim.get("template_argument", False)),
                }
            )
    preprocessed = {}
    relationship = {}
    census_files = dict(census["inputs"])
    census_programs = list(census["programs"])

    def merge(destination, extra):
        for key, value in extra.items():
            if key in destination and destination[key] != value:
                raise ValueError(
                    f"combined PRE uses different input generations: {key}"
                )
            destination[key] = value

    for edit in edits:
        merge(relationship, edit.relationship_inputs)
        merge(census_files, edit.census_inputs["inputs"])
        for program in edit.census_inputs["programs"]:
            if program not in census_programs:
                census_programs.append(program)
        for owner, (rows, calls, preprocessing) in edit.requests.items():
            sources.setdefault(owner, set()).update(edit.sources[owner])
            selectors.setdefault(owner, set()).update(rows)
            for selector, checks in calls.items():
                callsites[owner][selector].extend(checks)
            binding = preprocessed.setdefault(
                owner, {"inputs": {}, "profiles": {}, "tools": {}, "programs": []}
            )
            for key in ("inputs", "profiles", "tools"):
                merge(binding[key], preprocessing[key])
            for program in preprocessing["programs"]:
                if program not in binding["programs"]:
                    binding["programs"].append(program)
    headers = None
    data_intents = [row for rows in data_rows.values() for row in rows]
    from harness.domain.psx import scratchpad_word

    string_anchor = census.get("string_anchor")
    if string_anchor:
        anchor_owner, anchor_source, anchor_address, anchor_name = string_anchor
        if (
            edits
            or aliases
            or planned.moves
            or anchor_source in planned.before
            or anchor_owner in data_rows
            or set(names) != set(data_rows)
        ):
            raise ValueError("independent strings require a standalone group")
    word_views = census.get("word_views", False)
    scratch = any(scratchpad_word(row["address"]) for row in data_intents)
    grouped_debt = scratch and any(
        row["old"] != f"D_{row['address']:08X}" for row in data_intents
    )
    if (scratch or word_views) and (
        len({row["address"] for row in data_intents}) != 1
        or len({row["new"] for row in data_intents}) != 1
        or (
            (grouped_debt or word_views)
            and not _grouped_pointer_debt(
                data_rows, names, groups, word_views=word_views
            )
        )
        or edits
        or planned.moves
        or aliases
        or peer_labels
        or set(names) != set(data_rows)
    ):
        raise ValueError(
            "scratchpad edits require one raw pointer or a complete address-suffixed pointer group"
        )
    isolated_fields = census.get("isolated_fields")
    local_spellings = defaultdict(set)
    if isolated_fields:
        for _, owner, spelling in edited:
            local_spellings[owner].add(spelling)
    if isolated_fields and (
        edits
        or planned.moves
        or len({(r["address"], r["new"]) for r in data_intents})
        != len({r["address"] for r in data_intents})
        or len({r["new"] for r in data_intents})
        != len({r["address"] for r in data_intents})
        or set(names) != set(data_rows)
        or any(row["old"] != f"D_{row['address']:08X}" for row in data_intents)
    ):
        raise ValueError("external fields require target-local raw data edits")
    by_address = defaultdict(set)
    for row in data_intents:
        address = row["address"]
        by_address[address].update(
            (
                row["old"],
                row["new"],
                f"D_{address:08X}",
                f"D_{address:08x}",
                f"DAT_{address:08X}",
                f"DAT_{address:08x}",
            )
        )
    explicit_spellings = set().union(*by_address.values())
    spellings = peer_labels | explicit_spellings
    if spellings:
        from harness.domain.symbols import load_target_bindings
        from harness.match.members import unchanged_resident_binding
        from harness.match.storage import (
            capture_data_binding,
            capture_peer_storage,
            independent_data_address,
        )

        addresses = {row["address"] for rows in data_rows.values() for row in rows}
        with read_facts(root) as facts:
            if facts.manifest_inventory != inventory:
                raise ValueError(
                    "data aliases were resolved against a different manifest inventory"
                )
            post_manifests, post = load_planned_manifests(root, planned, facts.read)
            for (owner, _, name), claim in aliases.items():
                if "storage" not in claim:
                    continue
                storage = claim["storage"]
                for manifests, read in (
                    (facts.manifests, facts.read),
                    (post_manifests, post),
                ):
                    if storage != capture_peer_storage(
                        root,
                        manifests[owner],
                        storage["address"],
                        claim["label"],
                        read,
                        manifests=manifests,
                    ):
                        raise ValueError(f"peer storage changed: {owner} {name}")
            destinations = {row["new"]: row["address"] for row in data_intents}
            owner_bindings = {}
            for owner, manifest in facts.manifests.items():
                bindings = load_target_bindings(
                    root,
                    manifest,
                    read_file=lambda path: facts.read(
                        path.relative_to(root).as_posix()
                    ),
                    manifests=facts.manifests,
                )
                if (
                    (grouped_debt or word_views)
                    and owner not in data_rows
                    and any(row["old"] in bindings for row in data_intents)
                ):
                    raise ValueError(f"unreviewed pointer owner: {owner}")
                planned_bindings = load_target_bindings(
                    root,
                    post_manifests[owner],
                    read_file=lambda path: post(path.relative_to(root).as_posix()),
                    manifests=post_manifests,
                )
                owner_bindings[owner] = {
                    name: address
                    for name, address in bindings.items()
                    if planned_bindings.get(name) == address
                }
                # An existing destination name can label a different local table.
                # Keep both native phases accountable to that owner's address.
                for name, supplier_address in destinations.items():
                    if name not in bindings:
                        continue
                    if (owner, name) in independent or ("post", owner, name) in edited:
                        continue
                    address = bindings[name]
                    # The complete map comparison below preserves each
                    # existing resident name, including other edits in its map.
                    if (
                        isolated_fields
                        and address == supplier_address
                        and planned_bindings.get(name) == address
                        and unchanged_resident_binding(
                            manifest, name, address, bindings, facts.read
                        )
                    ):
                        continue
                    if (
                        scratch
                        and address == supplier_address
                        and owner not in data_rows
                    ):
                        continue
                    if (
                        address == supplier_address
                        and manifest.kind == "emi"
                        and owner not in data_rows
                        and planned_bindings.get(name) == address
                        and any(
                            target == owner
                            and label == name
                            and claim["kind"] == "export"
                            and claim["address"] == address
                            for (target, _, label), claim in aliases.items()
                        )
                    ):
                        # An unchanged weak export can name its own overlay table
                        # at the same address. Both phases must retain the binding.
                        table = capture_data_binding(
                            root,
                            manifest,
                            address,
                            name,
                            facts.read,
                            manifests=facts.manifests,
                        )
                        if (
                            table["kind"] == "textbin"
                            and table["original_sha256"]
                            and not table["type"]
                            and not table["aliases"]
                        ):
                            independent[owner, name] = address
                            continue
                    if address in addresses or planned_bindings.get(name) != address:
                        raise ValueError(
                            f"ambiguous destination binding: {owner} {name}"
                        )
                    local = independent_data_address(
                        root,
                        manifest,
                        name,
                        supplier_address,
                        facts.read,
                        manifests=facts.manifests,
                    )
                    if local != address:
                        raise ValueError(
                            f"unverified destination storage: {owner} {name}"
                        )
                    independent[owner, name] = address
                if scratch or isolated_fields or word_views or string_anchor:
                    expected = dict(bindings)
                    for row in data_rows.get(owner, ()):
                        if (
                            expected.pop(row["old"], None) != row["address"]
                            or row["new"] in expected
                        ):
                            raise ValueError(f"data binding conflict: {owner}")
                        expected[row["new"]] = row["address"]
                    if expected != planned_bindings:
                        raise ValueError(f"unrelated binding changed in {owner}")
                    continue
                for table in (bindings, planned_bindings):
                    for name, address in table.items():
                        if address in addresses:
                            by_address[address].add(name)
                            spellings.add(name)
            from harness.match.members import (
                independent_overlay_import,
                overlay_peer_storage,
            )

            for (owner, spelling), address in independent.items():
                if suppliers := overlay_imports.get((owner, spelling)):
                    before = overlay_peer_storage(
                        root, facts.manifests[owner], address, spelling, facts.read
                    )
                    after = overlay_peer_storage(
                        root, post_manifests[owner], address, spelling, post
                    )
                    if (
                        not before
                        or before != after
                        or not all(
                            independent_overlay_import(
                                root,
                                facts.manifests[supplier],
                                facts.manifests[owner],
                                address,
                                spelling,
                                facts.read,
                            )
                            for supplier in suppliers
                        )
                    ):
                        raise ValueError(
                            f"unverified local overlay import: {owner} {spelling}"
                        )
                    continue
                original = capture_data_binding(
                    root,
                    facts.manifests[owner],
                    address,
                    spelling,
                    facts.read,
                    manifests=facts.manifests,
                )
                if original != capture_data_binding(
                    root,
                    post_manifests[owner],
                    address,
                    spelling,
                    post,
                    manifests=post_manifests,
                ):
                    raise ValueError(f"independent storage changed: {owner} {spelling}")
            merge(relationship, facts.digests())
    pointer_peers = set()
    prototype_names = {
        name for _, _, _, _, old, new in prototypes for name in (old, new)
    }
    _stage("verify_setup", stage_start)
    if isolated_fields:
        spellings = {row[key] for row in data_intents for key in ("old", "new")}
    if (
        spellings
        or prototype_names
        or any(
            Path(name).suffix == ".h" and data != planned.before[name]
            for name, data in planned.after.items()
        )
    ):
        stage_start = time.monotonic()
        headers = discover_prospective_headers(
            root,
            planned.before,
            planned.after,
            data_spellings=spellings | prototype_names,
            data_addresses=addresses if word_views or string_anchor else (),
            inspection=census["inspection"],
        )
        _stage("header_discovery", stage_start)
        if headers["inventory"] != inventory:
            raise ValueError("header discovery and foreign census inventories differ")
        if scratch or isolated_fields or word_views or string_anchor:
            pre, post = (headers["census"][phase] for phase in ("pre", "post"))
            if pre.keys() != post.keys():
                raise ValueError("data consumer inventory changed")
            changes = {row["old"]: row for row in data_intents}
            prototypes = list(prototypes)
            for path, unit in pre.items():
                owner = unit["target"]
                if owner not in data_rows:
                    changed = unit["inputs"].keys() & planned.before.keys()
                    if not changed and unit == post[path]:
                        continue
                    # A shared header may expose an unused extern. Require
                    # the same tagged site and build every affected member.
                    names_seen = changes.keys() & set(unit["expanded_mentions"])
                    if len(names_seen) != 1:
                        raise ValueError(f"data peer input changed: {path}")
                    (old,) = names_seen
                    row = changes[old]
                    new = row["new"]
                    site = unused_header_site(unit, old)
                    if not site or site != unused_header_site(post[path], new):
                        raise ValueError(f"data peer use changed: {path}")
                    header, line = site
                    if (
                        changed - {header}
                        or (scratch and changed)
                        or unit["assembly_sha256"] != post[path]["assembly_sha256"]
                        or header not in headers["headers"]
                        or any(
                            _header_binding_address(
                                view[header], line, name, word=word_views
                            )
                            != row["address"]
                            for view, name in (
                                (planned.before, old),
                                (planned.after, new),
                            )
                        )
                    ):
                        raise ValueError(f"unverified data peer: {header}:{line}")
                    prototypes.append((path, owner, header, line, old, new))
                    pointer_peers.add(owner)
                    verify_data_expansion(path, unit, post[path], old, new)
                else:
                    for row in data_rows[owner]:
                        verify_data_expansion(
                            path, unit, post[path], row["old"], row["new"]
                        )
        merge(census_files, headers["inputs"])
        for program in headers["programs"]:
            if program not in census_programs:
                census_programs.append(program)
        original_paths = {
            destination: source for source, destination in planned.moves.items()
        }
        for phase_name, phase in headers["phases"].items():
            for owner, coverage in phase.items():
                if (
                    (scratch or isolated_fields or word_views)
                    and owner not in data_rows
                    and owner not in pointer_peers
                ):
                    continue
                sources.setdefault(owner, set())
                for companion in coverage["companion_build_coverage"]:
                    source = companion["source"]
                    if phase_name == "post":
                        source = original_paths.get(source, source)
                    support_sources.setdefault(owner, set()).add(source)
                selectors.setdefault(owner, set()).update(
                    coverage["required_selectors"]
                )
    prototype_owners = set()
    unused = set()
    for source, owner, header, line, old, new in prototypes:
        for phase, name, other in (("pre", old, new), ("post", new, old)):
            unit = headers["census"][phase].get(source)
            coverage = headers["phases"][phase].get(owner, {})
            _reasons = []
            if not unit:
                _reasons.append(
                    f"no-census-unit; census-keys={sorted(headers['census'][phase])!r}"
                )
            else:
                if unit["target"] != owner:
                    _reasons.append(f"target={unit['target']!r}!=owner={owner!r}")
                _authored = set(coverage.get("authored_sources", ()))
                _companions = {
                    row["source"]
                    for row in coverage.get("companion_build_coverage", ())
                }
                if source not in _authored and source not in _companions:
                    _reasons.append(
                        "source-not-in-owner-sources="
                        f"coverage-keys={sorted(coverage)!r} "
                        f"authored={sorted(_authored)!r} "
                        f"companions={sorted(_companions)!r}"
                    )
                _uhs = unused_header_site(unit, name)
                if _uhs != (header, line):
                    _reasons.append(
                        f"unused_header_site={_uhs!r}!=({header!r},{line!r})"
                    )
                _other_hits = [
                    key
                    for key in (
                        "mentions",
                        "expanded_mentions",
                        "assembly_mentions",
                        "dependency_mentions",
                    )
                    if other in unit[key]
                ]
                if _other_hits:
                    _reasons.append(f"other-{other!r}-in={_other_hits}")
            if _reasons:
                raise ValueError(
                    f"{phase} unverified shared prototype: {source} {name}; "
                    f"owner={owner!r} header={header!r} line={line!r} "
                    f"reasons={_reasons!r}"
                )
            unused.add((phase, owner, source, name))
        prototype_owners.add(owner)
    for owner in support_sources.keys() | data_rows.keys():
        selectors.setdefault(owner, set())
        sources.setdefault(owner, set())
    if not selectors or selectors.keys() != sources.keys():
        raise ValueError("combined foreign proof lacks a complete target/member roster")
    obligations = []
    checked = set()
    declarations = defaultdict(set)
    header_declarations = defaultdict(dict)
    incidental_headers = set()
    # Repeated header expansions revisit all names in a batch for each source.
    header_binding = lru_cache(maxsize=128)(_header_binding_address)
    verified_aliases = set()
    peer_only = peer_labels.difference(*by_address.values())
    # A new weak label may already name a local function in a peer image.
    # Pair only the planned origin and its individually verified caller imports.
    local_exports = {
        (owner, path, name): address
        for owner, entries in (weak_origins or {}).items()
        for path, name, address in entries
    }
    for (owner, source, _), (name, claim) in retained_references.items():
        if claim["kind"] == "call":
            local_exports[owner, source, name] = claim["address"]
    if spellings:
        previous = {dest: src for src, dest in planned.moves.items()}
        for phase, units in headers["census"].items():
            for source, unit in units.items():
                direct = (
                    set(unit["mentions"])
                    | set(unit["assembly_mentions"])
                    | set(unit["dependency_mentions"])
                )
                expanded = set(unit["expanded_mentions"])
                if word_views or string_anchor:
                    from harness.domain.symbols import resolve_address_symbol

                    for label in (direct | expanded) - spellings:
                        raw = "D_" + label[4:] if label.startswith("DAT_") else label
                        if resolve_address_symbol(raw) in addresses:
                            raise ValueError(f"unreviewed word alias: {source} {label}")
                if not (direct | expanded) & spellings:
                    continue
                owner = unit["target"]
                if string_anchor and owner not in data_rows:
                    if (
                        owner != anchor_owner
                        or source != anchor_source
                        or pre[source] != post[source]
                        or (direct | expanded) & spellings != {anchor_name}
                        or unit["dependency_mentions"]
                        or anchor_name not in unit["assembly_mentions"]
                        or owner_bindings[owner].get(anchor_name) != anchor_address
                    ):
                        raise ValueError(
                            f"unverified string anchor reference: {source}"
                        )
                    continue
                if word_views and owner not in data_rows:
                    raise ValueError(f"unreviewed word reference: {owner} {source}")
                if (scratch or isolated_fields) and owner not in data_rows:
                    continue
                if isolated_fields and not (direct | expanded) & local_spellings[owner]:
                    # A co-edited owner can also have untouched imports of a
                    # different target's field. Require identical inputs and output.
                    if (
                        unit["inputs"].keys() & planned.before.keys()
                        or pre[source] != post[source]
                    ):
                        raise ValueError(f"unplanned field use changed: {source}")
                    continue
                if unit["dependency_mentions"]:
                    raise ValueError(
                        f"{phase} data census has an unsupported assembler dependency: {owner} {source}"
                    )
                covered = sources.get(owner, set()) | support_sources.get(owner, set())
                if phase == "post":
                    covered = {planned.moves.get(name, name) for name in covered}
                # The proof may refuse unknown consumers, never assume an output
                # mention belongs to a different binding without proof.
                discovery = headers["phases"][phase].get(owner, {})
                covered.update(discovery.get("authored_sources", ()))
                covered.update(
                    row["source"]
                    for row in discovery.get("companion_build_coverage", ())
                )
                if source not in covered:
                    raise ValueError(
                        f"{phase} data census has an unverified native consumer: {owner} {source}"
                    )
                original = previous.get(source, source) if phase == "post" else source
                for binding in sorted((direct | expanded) & spellings):
                    if (phase, owner, source, binding) in unused:
                        continue
                    alias = aliases.get((owner, original, binding))
                    if phase == "post" and not alias and binding in peer_only:
                        address = local_exports.get((owner, original, binding))
                        if address is not None:
                            obligations.append((phase, owner, source, binding, address))
                            continue
                    if alias:
                        if (
                            alias["kind"] == "export"
                            and independent.get((owner, binding)) == alias["address"]
                            and binding in unit["assembly_mentions"]
                        ):
                            checked.add((phase, owner, binding))
                        verified_aliases.add((phase, owner, original, binding))
                        if alias["kind"] == "pointer" and "slot" in alias:
                            obligations.append(
                                (
                                    phase,
                                    owner,
                                    source,
                                    alias["slot"],
                                    alias["slot_address"],
                                )
                            )
                        if alias["kind"] in {"data", "call", "export", "pointer"}:
                            obligations.append(
                                (phase, owner, source, binding, alias["address"])
                            )
                        continue
                    address = edited.get((phase, owner, binding))
                    site = unused_header_site(unit, binding)
                    peer = independent.get((owner, binding))
                    if (
                        site
                        and address is None
                        and peer is None
                        and binding not in explicit_spellings
                        and owner_bindings.get(owner, {}).get(binding) in addresses
                    ):
                        own = owner_bindings[owner][binding]
                        if [
                            a for a, labels in by_address.items() if binding in labels
                        ] == [own]:
                            peer = own
                            incidental_headers.add((owner, own, original, *site))
                    if site and (address is not None or peer is not None):
                        header, line = site
                        if address is None:
                            # A different overlay can declare its own unchanged table.
                            address = peer
                            if header in planned.before:
                                raise ValueError(f"edited peer declaration: {header}")
                            with InputBatch(root) as batch:
                                state, content = batch.read(
                                    root / header, max_bytes=64 << 20, single_link=True
                                )
                            if not content or state != headers["inputs"].get(header):
                                raise ValueError(f"unverified peer header: {header}")
                            if (owner, binding) in independent:
                                checked.add((phase, owner, binding))
                        else:
                            inputs = planned.before if phase == "pre" else planned.after
                            if header not in headers["headers"] or not inputs.get(
                                header
                            ):
                                raise ValueError(
                                    f"unplanned data declaration: {header}"
                                )
                            content = inputs[header]
                        if (
                            header_binding(content, line, binding, word=word_views)
                            != address
                        ):
                            raise ValueError(
                                f"unverified data declaration: {header}:{line}"
                            )
                        key = owner, address, original, header, line
                        if phase in header_declarations[key]:
                            raise ValueError(
                                f"duplicate header declaration: {source} {header}:{line}"
                            )
                        header_declarations[key][phase] = binding
                        continue
                    if (
                        address is not None
                        and unit.get("unused_declarations", {}).get(binding) == address
                    ):
                        declarations[owner, address, source].add(phase)
                        continue
                    if (owner, binding) in independent:
                        address = independent[owner, binding]
                        checked.add((phase, owner, binding))
                        if binding not in unit["assembly_mentions"]:
                            if (
                                unit.get("unused_declarations", {}).get(binding)
                                != address
                            ):
                                raise ValueError(
                                    f"{phase} data mention has no verified declaration: {source} {binding}"
                                )
                            continue
                    # An unchanged overlay may share the old hook spelling.
                    # Its peer label has no data row in the edited image.
                    if address is None and phase == "pre" and binding in peer_labels:
                        retained = retained_references.get((owner, original, binding))
                        if retained and "slot_address" in retained[1]:
                            address = retained[1]["address"]
                    # A peer label that survives only as an expanded header
                    # prototype in a target that neither defines nor calls it
                    # is a spelling collision with another image's binding,
                    # not a consumer of the edited address. Verify the
                    # declaring header is unchanged, then drop the obligation.
                    if (
                        address is None
                        and site is not None
                        and binding in peer_labels
                        and binding in expanded
                        and binding not in direct
                        and (owner, binding) not in independent
                        and site[0] not in planned.before
                    ):
                        header, line = site
                        with InputBatch(root) as batch:
                            state, content = batch.read(
                                root / header, max_bytes=64 << 20, single_link=True
                            )
                        if not content or state != headers["inputs"].get(header):
                            raise ValueError(f"unverified peer header: {header}")
                        continue
                    if address is None:
                        candidates = [
                            a for a, labels in by_address.items() if binding in labels
                        ]
                        own = owner_bindings.get(owner, {}).get(binding)
                        if (
                            len(candidates) == 1
                            and own is not None
                            and own not in addresses
                            and binding not in explicit_spellings
                        ):
                            address = own
                        elif len(candidates) == 1:
                            address = candidates[0]
                        elif not candidates and own is not None:
                            address = own
                        else:
                            raise ValueError(
                                f"ambiguous data consumer: {owner} {source} {binding}"
                            )
                    obligations.append((phase, owner, source, binding, address))
    if verified_aliases != {
        (phase, *key) for phase in ("pre", "post") for key in aliases
    }:
        raise ValueError("local alias missing from a data census phase")
    expected_consumers = {
        (phase, owner, name) for phase in ("pre", "post") for owner, name in independent
    }
    if checked != expected_consumers:
        raise ValueError(
            "independent data consumer missing from a census phase: "
            f"{sorted(expected_consumers ^ checked)[:3]}"
        )
    retained_tables = defaultdict(set)
    required = {
        (phase, owner, name, addr) for phase, owner, _, name, addr in obligations
    }
    declaration_only = defaultdict(set)
    for (owner, address, source, header, line), phases in header_declarations.items():
        if phases.keys() != {"pre", "post"}:
            raise ValueError(f"unpaired header declaration: {source} {header}:{line}")
        if (owner, address, source, header, line) in incidental_headers and (
            phases["pre"] != phases["post"]
            or any(
                (phase, owner, name, address) not in required
                for phase, name in phases.items()
            )
        ):
            raise ValueError(
                f"unverified incidental declaration: {owner} {header}:{line}"
            )
        if all(
            (phase, owner, name, address) not in required
            for phase, name in phases.items()
        ):
            # Both spellings need a real consumer in the same co-edited peer.
            if not any(
                other != owner
                and all(
                    edited.get((phase, owner, name)) == address
                    and edited.get((phase, other, name)) == address
                    and (phase, other, name, address) in required
                    for phase, name in phases.items()
                )
                for other in data_rows
            ):
                raise ValueError(f"unverified declaration-only peer: {header}:{line}")
            declaration_only[owner].add(address)
        elif any(
            (phase, owner, name, address) not in required
            for phase, name in phases.items()
        ):
            raise ValueError(f"unpaired header declaration: {source} {header}:{line}")
    for (owner, address, source), phases in declarations.items():
        if (
            phases != {"pre", "post"}
            or source not in planned.before
            or source in planned.moves
        ):
            raise ValueError(f"unpaired unused declaration: {source}")
        if not any(o == owner and a == address for _, o, _, _, a in obligations):
            retained_tables[owner].add(address)
    if retained_tables:
        from harness.match.storage import interior_dispatches

        with read_facts(root) as facts:
            if facts.manifest_inventory != inventory:
                raise ValueError("table consumers have a different manifest inventory")
            for owner, addresses in retained_tables.items():
                manifest = facts.manifests[owner]
                for row in data_rows[owner]:
                    if row["address"] in addresses:
                        storage = capture_data_binding(
                            root,
                            manifest,
                            row["address"],
                            row["old"],
                            facts.read,
                            manifests=facts.manifests,
                        )
                        selectors[owner].update(
                            site["selector"]
                            for site in interior_dispatches(
                                root, manifest, storage, facts.read
                            )
                        )
            merge(relationship, facts.digests())

    from harness.domain.manifests import load_manifest_generation

    generation = load_manifest_generation(root)

    def verify_owner(owner, compiler_limit):
        owner_moves = {
            source: dest
            for source, dest in planned.moves.items()
            if source in sources[owner] or source in support_sources.get(owner, ())
        }
        peer_imports = {}
        for (target, source, binding), claim in aliases.items():
            if target != owner:
                continue
            storage = claim.get("storage", {})
            for selector in storage.get("readers", ()):
                if (
                    binding != f"D_{storage['address']:08X}"
                    or storage["source"] != source
                    or selector not in selectors[owner]
                ):
                    raise ValueError(f"unverified peer reader: {selector}")
                peer_imports[selector] = (binding, storage["address"])
        return prospective_view(
            root,
            owner,
            sorted(selectors[owner]),
            planned.before,
            planned.after,
            callsites=callsites.get(owner),
            authored_sources=sources[owner],
            preprocessing=preprocessed.get(owner),
            symbol_renames=tuple(names.get(owner, ())),
            moves=owner_moves,
            header_discovery=headers,
            support_sources=support_sources.get(owner, ()),
            data_rows=data_rows.get(owner, ()),
            word_views=word_views,
            string_views=bool(string_anchor and owner in data_rows),
            data_census=bool(spellings)
            or owner in pointer_owners
            or owner in prototype_owners,
            peer_imports=peer_imports,
            declaration_only=declaration_only.get(owner, ()),
            retained_tables=retained_tables.get(owner, ()),
            weak_origins=(weak_origins or {}).get(owner, ()),
            compiler_limit=compiler_limit,
            generation=generation,
        )

    # Check source-line relocations before unrelated native comparisons.
    priority = sorted(
        selectors,
        key=lambda owner: (
            not callsites.get(owner),
            owner not in names,
            -len(selectors[owner]),
            owner,
        ),
    )
    with shared_mounts(root, planned.after):
        stage_start = time.monotonic()
        verified = _verify_views(
            {key: len(selectors[key]) for key in priority},
            verify_owner,
            generation.manifests,
            set(names)
            | set(data_rows)
            | set(callsites)
            | set(preprocessed)
            | {owner for owner, paths in sources.items() if paths},
        )
        if load_manifest_generation(root) != generation:
            raise ValueError("manifest generation changed during native verification")
        _stage("verify_views", stage_start)
    stage_start = time.monotonic()
    proofs = {owner: verified[owner] for owner in sorted(verified)}
    if string_anchor and not any(
        row["selector"] == f"{anchor_owner}@{anchor_address:08x}"
        and row["outcome"] == "exact"
        and row["metadata_equal"]
        for row in proofs.get(anchor_owner, {}).get("records", ())
    ):
        raise ValueError("missing exact native string anchor proof")
    for source, owner, _, _, old, new in prototypes:
        for phase, imports in proofs[owner]["data_consumers"].items():
            if source not in imports or {old, new}.intersection(imports[source]):
                raise ValueError(f"{phase} unverified prototype imports: {source}")
    for (owner, _, original, _, _), phases in header_declarations.items():
        for phase, name in phases.items():
            source = (
                planned.moves.get(original, original) if phase == "post" else original
            )
            consumers = proofs[owner]["data_consumers"][phase]
            if source not in consumers or name in consumers[source]:
                raise ValueError(f"{phase} unverified header-only use: {source} {name}")
    for key, (replacement, claim) in references.items():
        owner, source, binding = key
        if key in retained_references and claim["kind"] == "pointer":
            for phase, expected, stale in (
                ("pre", binding, replacement),
                ("post", replacement, binding),
            ):
                imports = proofs[owner]["data_consumers"][phase].get(source, {})
                if imports.get(expected) != claim["address"] or stale in imports:
                    raise ValueError(
                        f"unverified retained pointer: {source} {expected}"
                    )
        if (
            key in retained_references
            or claim.get("unresolved_supplier")
            or claim["kind"] == "pointer"
            or "copy" in claim
            or "scalar_width" in claim
            or "format_string" in claim
            or "address_site" in claim
        ):
            selector = f"{owner}@{claim['caller']:08x}"
            retained = proofs[owner]["retained_references"].get(selector, {})
            if not any(
                row["selector"] == selector
                and row["metadata_equal"]
                and row["function_images"]["pre"] == row["function_images"]["post"]
                and (
                    row["outcome"] == "exact"
                    or (
                        # Both native phases verified every line, JAL and relocation.
                        row["outcome"] == "preserved-partial"
                        and key in retained_references
                        and claim["kind"] == "call"
                        and any(
                            site["spelling"] == binding
                            and site["new_spelling"] == replacement
                            and site["destination"] == claim["address"]
                            and site["lines"] == claim["lines"]
                            and site["sites"] == claim["sites"]
                            and site["sites"]
                            for site in callsites[owner][selector]
                        )
                    )
                    or (
                        source not in planned.before
                        and row["outcome"] == "preserved-partial"
                        and (
                            (
                                claim.get("peer_accesses")
                                and retained.get(binding, {}).get("peer_accesses")
                                == claim["peer_accesses"]
                            )
                            or (
                                binding == f"D_{claim['address']:08X}"
                                and claim.get("scalar_width")
                                and binding in retained
                            )
                            or (
                                claim.get("indexed_halfword")
                                and retained.get(binding, {}).get("original_lhu")
                                == claim["address_site"] - claim["caller"]
                            )
                        )
                    )
                )
                for row in proofs[owner]["records"]
            ):
                raise ValueError(f"unverified local data consumer: {source} {binding}")
        if claim["kind"] in {"prototype", "declaration"}:
            for consumers in proofs[owner]["data_consumers"].values():
                if source not in consumers or binding in consumers[source]:
                    raise ValueError(f"unexpected native alias: {source} {binding}")
        if claim["kind"] == "function":
            selector = f"{owner}@{claim['address']:08x}"
            if not any(
                row["selector"] == selector
                and (
                    row["outcome"] == "exact"
                    or (
                        source not in planned.before
                        and row["outcome"] == "preserved-partial"
                        and row["metadata_equal"]
                        and row["function_images"]["pre"]
                        == row["function_images"]["post"]
                    )
                )
                for row in proofs[owner]["records"]
            ):
                raise ValueError(
                    f"local function alias lacks native proof: {source} {binding}"
                )
    missing_bindings = []
    for phase, owner, source, spelling, address in obligations:
        bindings = (
            proofs.get(owner, {})
            .get("data_consumers", {})
            .get(phase, {})
            .get(source, {})
        )
        if bindings.get(spelling) != address:
            if (
                spelling not in bindings
                and spelling not in explicit_spellings
                and source not in planned.before
                and owner_bindings.get(owner, {}).get(spelling) == address
                and (source, spelling, address) in proofs[owner]["exact_definitions"]
            ):
                continue
            missing_bindings.append(
                f"{phase} data consumer has no verified runtime or export binding: {owner} {source} {spelling} at 0x{address:08X}"
            )
    if missing_bindings:
        raise ValueError(
            "; ".join(sorted(set(missing_bindings))[:12])
            + f" ({len(missing_bindings)} findings)"
        )
    _stage("verify_post", stage_start)
    proof = ProspectiveForeignEdit(
        planned.before,
        planned.after,
        proofs,
        relationship,
        inventory,
        {"inputs": census_files, "programs": census_programs},
        {},
        (),
        {owner: sorted(paths) for owner, paths in sources.items()},
    )
    proof.verify_current(root)
    return proof
