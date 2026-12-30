"""Route reviewed assembly to macro reuse, extraction review or lifting."""

from contextlib import closing
from hashlib import sha256
import json
from pathlib import Path
import re
import shutil
import tempfile

from harness.build.compilation import compile_object
from harness.common.io import repo_layout
from harness.context.base import render_context
from harness.common.process import ProcessCleanupError
from harness.domain.symbols import load_target_bindings, resolve_address_symbol
from harness.match._asm_link import function_bytes_match
from harness.match._asm_resolve import extract_original_bytes

from harness.analysis.index import connect
from harness.analysis.refresh import connect_fresh
from harness.common.files import read_file
from harness.domain.c_context import _split_top_level
from harness.domain.functions import parse_function_records
from .similarity import SimilaritySearch
from harness.domain.ids import normalize_target_id, parse_function_id
from harness.domain.layout import parse_splat_layout
from harness.domain.psx import payload_for, reviewed_range_digest
from harness.domain.registry import resolve_function


def reviewed_range(root, function, kind):
    manifest = function.manifest
    layout = parse_splat_layout(root / manifest.splat, manifest.load_address)
    boundary = layout.find_boundary_at(function.id.address)
    if not boundary or boundary.kind != kind or not boundary.name:
        raise ValueError(f"expected reviewed {kind} boundary: {function.id}")
    binary = read_file(root, manifest.binary)
    payload = payload_for(binary, manifest.load_address, binary_name=manifest.binary)
    identity = reviewed_range_digest(
        payload, boundary.virtual_start, boundary.virtual_end, binary=binary
    )
    if not identity or identity[1] % 4 or boundary.virtual_start % 4:
        raise ValueError(f"invalid function range: {function.id}")
    return boundary, identity


def _verified_text(root, path, digest):
    content = read_file(root, path)
    if sha256(content).hexdigest() != digest:
        raise ValueError(f"stale macro input: {path}")
    return content.decode()


def _compare_donor(root, function, donor, identity, row, replacements=None, imports=()):
    manifest = function.manifest
    address = function.id.address
    bindings = load_target_bindings(root, manifest)
    original = extract_original_bytes(
        root / manifest.binary,
        address=address,
        size=identity[1],
        load_address=manifest.load_address,
    )
    if sha256(original).hexdigest() != identity[0]:
        raise ValueError("macro original changed")
    output = root / "out"
    if not output.is_dir() or output.is_symlink():
        raise ValueError("expected local out directory")
    work = Path(tempfile.mkdtemp(prefix="macro-compare-", dir=output))
    cleanup = True
    try:
        obj = work / "donor.o"
        source = donor.source
        text = _verified_text(root, row["source"], row["source_sha256"])
        records = parse_function_records(text)
        if replacements or len(records) > 1:
            for record in reversed(records):
                if record.address != donor.id.address:
                    text = (
                        text[: record.metadata_start]
                        + text[record.implementation_end :]
                    )
            source = work / "mapped.c"
            source.write_text(_substitute(text, replacements or {}), encoding="utf-8")
        result = compile_object(root, source, obj)
        if result.returncode:
            raise ValueError(f"donor compilation failed: {result.stderr[-500:]}")
        match, compiled = function_bytes_match(
            obj,
            function_name=donor.compiled_symbol,
            address=address,
            size=len(original),
            original_bytes=original,
            canonical_bindings={
                **bindings,
                **{i["name"]: i["address"] for i in imports},
            },
            layout=repo_layout(root),
        )
        _verified_text(root, row["source"], row["source_sha256"])
        _verified_text(root, row["header"], row["header_sha256"])
        if (
            bindings != load_target_bindings(root, manifest)
            or reviewed_range(root, function, "asm")[1] != identity
        ):
            raise ValueError("target changed during macro comparison")
        return dict(
            byte_match=match,
            size=len(compiled),
            sha256=sha256(compiled).hexdigest(),
            profile="mapped_probe" if replacements else "donor",
            gate_required=True,
        )
    except ProcessCleanupError:
        cleanup = False
        raise
    finally:
        if cleanup:
            shutil.rmtree(work)


def _family_intake(index, root, selector, identity, *, complete=False, post_lift=False):
    families = SimilaritySearch(index, root, None).search(1, selector, intake=True)
    if not families:
        return [], None
    family = families[0]
    members = {m["function"]: m for m in family["members"]}
    if members[selector]["reviewed_sha256"] != identity[0]:
        raise ValueError("family anchor differs from reviewed target")
    sources = list(
        index.exact_family_sources([k for k, m in members.items() if m["source"]])
    )
    if not sources:
        return [], None
    templates = (
        []
        if post_lift
        else index.exact_macro_donors(selector, family=[s["id"] for s in sources])
    )
    if templates:
        return templates, family
    if family["evidence"]["similarity_percent"] < 95 or len(sources) < 3:
        return [], None
    donors = {}
    generation = sha256()
    for row in sorted(sources, key=lambda s: s["id"]):
        key = row["id"]
        if root / row["source_path"] != Path(row["source"]):
            raise ValueError("macro family source path changed")
        text = _verified_text(root, row["source_path"], row["sha256"])
        address = parse_function_id(key).address
        (record,) = (r for r in parse_function_records(text) if r.address == address)
        if record.kind != "function":
            return [], None
        if record.status != "exact" or record.spelling != row["compiled_symbol"]:
            raise ValueError("macro family donor changed")
        donors.setdefault((row["source_path"], address), key)
        generation.update(
            f"{key}:{row['sha256']}:{members[key]['reviewed_sha256']}".encode()
        )
    if post_lift:
        if selector not in donors.values():
            return [], None
        donors = {k: v for k, v in donors.items() if v != selector}
    if len(donors) < (2 if post_lift else 3):
        return [], None
    exact = sorted(donors.values())
    sample = exact if complete else exact[:6]
    selected = list(members) if complete or len(members) <= 24 else [selector, *sample]
    return [], dict(
        shape=family["id"],
        donor_generation=generation.hexdigest(),
        member_count=len(members),
        exact_count=len(donors),
        shared=any(
            members[key]["target"] != members[selector]["target"] for key in exact
        ),
        members=selected,
        targets=sorted({members[k]["target"] for k in selected}),
        exact_donors=sample,
        similarity_percent=family["evidence"]["similarity_percent"],
        instructions=family["evidence"]["instruction_count"],
        varying=[d["instruction"] for d in family["immediate_deltas"]],
        **(
            {
                "operands": {
                    k: {
                        key: members[k][key]
                        for key in (
                            "reviewed_sha256",
                            "call_shape",
                            "data_reference_shape",
                        )
                    }
                    for k in [selector, *sample]
                },
                "deltas": family["immediate_deltas"],
            }
            if complete
            else {}
        ),
    )


def _substitute(text, replacements):
    return re.sub(r"\b\w+\b", lambda m: replacements.get(m[0], m[0]), text)


def _map_arguments(family, selector, row, bindings, donor_bindings):
    members = {m["function"]: m for m in family["members"]}
    donor, target = members[row["donor"]], members[selector]
    arguments = [a.strip() for a in _split_top_level(row["arguments"], ",")]
    if not arguments or arguments[0] != row["compiled_symbol"]:
        return None
    changes = {}
    for field in ("call_shape", "data_reference_shape"):
        for left, right in zip(donor[field], target[field], strict=True):
            before, after = left[-1], right[-1]
            if before != after:
                if (
                    before is None
                    or after is None
                    or changes.setdefault(before, after) != after
                ):
                    return None
    mapped = {}
    for arg in arguments[1:]:
        if re.fullmatch(r"SPAD_PTR_SLOT\(u8,\s*0x[\da-fA-F]+u?\)", arg):
            continue
        name = arg.removeprefix("&")
        if not name.isidentifier():
            return None
        old = donor_bindings.get(name, resolve_address_symbol(name))
        if old is None:
            if not arg.startswith("&") and name not in bindings:
                continue
            return None
        new = changes.get(old, old)
        if bindings.get(name, resolve_address_symbol(name)) == new:
            mapped[name] = name
        else:
            matches = [
                key
                for key, address in bindings.items()
                if address == new and key.isidentifier()
            ]
            if not matches and arg.startswith("&") and old in changes:
                mapped[name] = f"D_{new:08X}"
            elif len(matches) == 1:
                mapped[name] = matches[0]
            else:
                return None
    if (
        row["compiled_symbol"] in mapped.values()
        or len(set(mapped.values())) != len(mapped)
        or not set(changes).issubset(
            {donor_bindings.get(n, resolve_address_symbol(n)) for n in mapped}
        )
    ):
        return None
    return mapped


def bind_reuse(target, selector, generation):
    from harness.combiner.bindings import map_post
    from harness.common.lease import acquire_writer
    from harness.common.paths import target_symbols_relative
    from harness.naming.combined import CombinedEdit, publish_combined
    from .handoff import ROOT

    target = normalize_target_id(target).value
    path = target_symbols_relative(target)
    before = read_file(ROOT, path)
    result = packet_report(ROOT, target, selector, brief=True)
    if (
        not result.get("binding_request")
        or result["binding_request"]["args"]["generation"] != generation
    ):
        raise ValueError("stale or unsupported reuse binding request")
    imports = result["bindings"]
    after = map_post(before.decode(), imports).encode()
    fn = resolve_function(ROOT, selector)

    def check_pre():
        if fn.source or reviewed_range(ROOT, fn, "asm")[1] != (
            result["original_sha256"],
            result["size"],
        ):
            raise ValueError("reuse anchor changed")

    def check_post():
        bindings = load_target_bindings(ROOT, fn.manifest)
        for row in imports:
            if bindings.get(row["name"]) != row["address"]:
                raise ValueError("reuse import not installed")

    with acquire_writer(ROOT):
        publish_combined(
            ROOT,
            CombinedEdit({path: before}, {path: after}, {}, ()),
            verify_current=check_pre,
            verify_final=check_post,
        )
    return dict(
        passed=True,
        selector=selector,
        bindings=imports,
        applied=True,
        generation=generation,
    )


def packet_report(
    root: Path,
    target: str,
    selector: str,
    *,
    brief=False,
    compare=False,
    complete=False,
    post_lift=False,
):
    root = root.resolve()
    ref = parse_function_id(selector)
    target = normalize_target_id(target).value
    if ref.target.value != target:
        raise ValueError("macro packet selector outside target")
    function = resolve_function(root, ref)
    if post_lift:
        if not function.source:
            raise ValueError("post-lift macro packet requires a claimed selector")
    elif function.source is not None:
        raise ValueError("fresh macro packet requires an unclaimed selector")
    boundary, identity = reviewed_range(root, function, "c" if post_lift else "asm")
    with closing(connect_fresh(root, opener=connect, targets=(target,))) as index:
        if post_lift:
            anchor = next(iter(index.exact_family_sources([str(ref)])), None)
            if not anchor or root / anchor["source_path"] != function.source:
                raise ValueError(
                    "post-lift macro packet requires an exact source claim"
                )
            _verified_text(root, anchor["source_path"], anchor["sha256"])
        rows = [] if post_lift else index.exact_macro_donors(str(ref))
        family = None
        identical = bool(rows)
        if (
            rows
            and function.manifest.kind == "emi"
            and len({r["definition_id"] for r in rows}) == 1
        ):
            related, shape = _family_intake(
                index, root, str(ref), identity, complete=True
            )
            same = [
                r for r in related if r["definition_id"] == rows[0]["definition_id"]
            ]
            if same and any(r["donor"] == rows[0]["donor"] for r in same):
                family = shape
                rows = [rows[0], *(r for r in same if r["donor"] != rows[0]["donor"])]
        if not rows:
            rows, family = _family_intake(
                index, root, str(ref), identity, complete=complete, post_lift=post_lift
            )
    result = dict(
        passed=True,
        target=target,
        selector=str(ref),
        route="lift",
        original_sha256=identity[0],
        size=identity[1],
    )
    if post_lift:
        result.update(post_lift=True, source_sha256=anchor["sha256"])
    if not rows:
        if family:
            result.update(
                route="bof3-macro",
                mode="extraction",
                candidate=family,
                combiner={
                    "action": "combiner",
                    "args": dict(
                        command="extract",
                        target=target,
                        selector=str(ref),
                        shape=family["shape"],
                        generation=family["donor_generation"],
                        original=identity[0],
                    ),
                },
                request={
                    "action": "macros",
                    "args": {
                        "command": "packet",
                        "target": target,
                        "selector": str(ref),
                        "compare": True,
                    },
                },
            )
            if post_lift:
                result["combiner"]["args"]["post_lift"] = True
                result["request"]["args"]["post_lift"] = True
            if not brief:
                result["prefill"] = render_context(root, "bof3-macro")
        return result
    if family and not identical:
        rows.sort(
            key=lambda r: (
                r["target_id"] != target,
                "SPAD_PTR_SLOT(" not in (r["arguments"] or ""),
                r["compiled_symbol"] != function.compiled_symbol,
            )
        )
    row = rows[0]
    if len({item["definition_id"] for item in rows}) != 1:
        raise ValueError("ambiguous exact template definitions; review bindings")
    donor = resolve_function(root, row["donor"])
    donor_boundary, original = reviewed_range(root, donor, "c")
    if (
        (identical and identity != original)
        or original != (row["reviewed_sha256"], row["reviewed_size"])
        or donor.source != root / row["source"]
        or donor_boundary.source != row["source"]
        or donor.compiled_symbol != row["compiled_symbol"]
    ):
        raise ValueError("macro donor claim, symbol or original range changed")
    text = _verified_text(root, row["source"], row["source_sha256"])
    header = _verified_text(root, row["header"], row["header_sha256"])
    records = parse_function_records(text)
    (record,) = (r for r in records if r.address == donor.id.address)
    if (record.kind, record.status, record.spelling, record.line) != (
        "template",
        "exact",
        row["name"],
        row["source_line"],
    ):
        raise ValueError("macro invocation no longer agrees with index")
    replacements = {}
    imports = []
    if family:
        from harness.combiner.bindings import missing_bindings
        from harness.domain.manifests import load_target_manifests
        from harness.macros.facts import parse_macro_definitions

        (template,) = (
            d for d in parse_macro_definitions(header) if d.name == row["name"]
        )
        plan = dict(
            selector=str(ref),
            anchor=dict(size=identity[1]),
            template_body=template.body,
            donors={
                r["donor"]: dict(size=r["reviewed_size"], source=r["source"])
                for r in rows
            },
            before={
                r["source"]: _verified_text(root, r["source"], r["source_sha256"])
                for r in rows
            },
            candidate=dict(operands={m["function"]: m for m in family["members"]}),
        )
        imports, unresolved = missing_bindings(root, load_target_manifests(root), plan)
        if unresolved and not identical:
            return result
    if family and (not identical or imports):
        if not row["arguments"] or len(json.loads(row["parameters"])) != len(
            _split_top_level(row["arguments"], ",")
        ):
            return result
        replacements = _map_arguments(
            family,
            str(ref),
            row,
            {
                **load_target_bindings(root, function.manifest),
                **{i["name"]: i["address"] for i in imports},
            },
            load_target_bindings(root, donor.manifest),
        )
        if not replacements:
            return result
        comparison = _compare_donor(
            root, function, donor, identity, row, replacements, imports
        )
        if not comparison["byte_match"]:
            return result
        result.update(comparison=comparison, replacements=replacements)
        if imports:
            from harness.common.paths import target_symbols_relative

            pin = sha256(
                read_file(root, target_symbols_relative(target))
                + json.dumps(
                    [
                        imports,
                        identity,
                        row["definition_id"],
                        row["source_sha256"],
                        row["header_sha256"],
                    ],
                    sort_keys=True,
                ).encode()
            ).hexdigest()
            result.update(
                bindings=imports,
                binding_request=dict(
                    action="macros",
                    args=dict(
                        command="bind", target=target, selector=str(ref), generation=pin
                    ),
                ),
            )
    result.update(
        route="bof3-macro",
        mode="parameterized" if replacements else "reuse",
        definition=row["definition_id"],
        donor=row["donor"],
        request={
            "action": "macros",
            "args": {"command": "packet", "target": target, "selector": str(ref)},
        },
    )
    if brief:
        return result
    del result["request"]
    result["prefill"] = render_context(root, "bof3-macro")
    if compare and not replacements:
        result["comparison"] = _compare_donor(root, function, donor, identity, row)
    symbol = function.compiled_symbol or boundary.name
    bindings = load_target_bindings(root, function.manifest)
    donor_bindings = load_target_bindings(root, donor.manifest)
    bindings.update({i["name"]: i["address"] for i in imports})
    names = replacements or re.findall(r"\b[A-Za-z_]\w*\b", row["arguments"] or "")
    result["argument_bindings"] = {
        name: {
            "target": bindings.get(
                replacements.get(name, name),
                resolve_address_symbol(replacements.get(name, name)),
            ),
            "donor": donor_bindings.get(name, resolve_address_symbol(name)),
        }
        for name in names
        if name != donor.compiled_symbol
    }
    invocation = text[record.implementation_start : record.implementation_end]
    if replacements:
        invocation = _substitute(invocation, replacements)
    invocation, count = re.subn(
        rf"^(\w+\s*\(\s*){re.escape(donor.compiled_symbol)}(?=\s*[,\)])",
        lambda m: m[1] + symbol,
        invocation,
    )
    result.update(
        source=row["source"],
        header=row["header"],
        header_sha256=row["header_sha256"],
        source_sha256=row["source_sha256"],
        symbol=symbol,
        offset=boundary.file_start,
        parameters=json.loads(row["parameters"]),
        invocation=invocation if count == 1 else None,
        definition_text=header if len(header) <= 3500 else None,
    )
    if compare:
        if len(json.dumps(result)) > 3700:
            result["definition_text"] = None
        return result
    result.update(
        metadata=f"/* @source 0x{ref.address:08X}\n * @behavior <verify target behavior>\n * @status partial\n * @match unavailable\n * @residual pending native gate\n */",
        target_files=[
            function.manifest.splat,
            f"config/targets/{target}/target.toml",
            f"config/targets/{target}/symbols.txt",
        ],
        check={
            "action": "macros",
            "args": {
                "command": "check",
                "target": target,
                "selectors": [str(ref)],
                "compact": True,
            },
        },
        gate={
            "action": "lift gate",
            "args": {"target_id": target, "selectors": [str(ref)], "generation": True},
        },
        combiner={
            "action": "combiner",
            "args": {
                "command": "merge",
                "target": target,
                "selector": str(ref),
                "definition": row["definition_id"],
            },
        },
    )
    if len(json.dumps(result)) > 3700:
        result["definition_text"] = None
    return result
