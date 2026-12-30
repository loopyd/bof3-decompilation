"""Sandbox-side worker implementations for naming preservation captures."""

from __future__ import annotations

from harness.common.paths import COMPILER_VARIANTS_RELATIVE

from contextlib import ExitStack, closing
from concurrent.futures import ThreadPoolExecutor
from functools import partial
from itertools import batched
import json
import os
from pathlib import Path
import sys

from harness.build.compiler import CONFIGURATION_PATH
from harness.common.lease import acquire_writer
from harness.common.observation import PathWatch
from harness.common.resources import compile_jobs
from harness.domain.ids import parse_function_id
from harness.naming.assembly import (
    _assembler_dependencies,
    _assembly_worker,
    _inspect_assembly_unit,
)
from harness.naming.evidence import (
    _compiler_profile,
    _profile,
    _digest,
    _json,
    _merge_inputs,
    _observe,
    _path,
    _read,
    _resolved_profile,
)
from harness.naming.preservation import (
    _boundary_addresses,
    _coverage,
    guard_prospective_programs,
)


def _preprocess_worker(root, request):
    """Hold each batch's include snapshots through ordered parallel expansion."""
    from harness.domain.tags import count_function_metadata
    from harness.match.status_programs import StatusPrograms
    from harness.build.compiler import load_compiler_configuration
    from harness.build.dependencies import IncludeSnapshot, collect_forced_paths
    from harness.build.expansion import preprocess_source

    inputs, profiles, expanded = {}, {}, {}
    with (
        acquire_writer(root),
        closing(StatusPrograms(root)) as programs,
        closing(PathWatch({root / CONFIGURATION_PATH})) as watch,
    ):
        for name in (CONFIGURATION_PATH, COMPILER_VARIANTS_RELATIVE):
            _observe(root, name, watch, inputs)
        configuration = load_compiler_configuration(root)
        sources = request["preprocess_sources"]
        jobs = compile_jobs(len(sources))
        with ThreadPoolExecutor(max_workers=jobs) as pool:
            for batch in batched(sources, 2 * jobs):
                with ExitStack() as captures:
                    grouped, snapshots = {}, {}
                    for name in batch:
                        path = _path(root, name)
                        source_bytes = _observe(root, name, watch, inputs)
                        settings, arguments = _compiler_profile(
                            root, name, source_bytes, configuration
                        )
                        forced = collect_forced_paths(root, arguments, root)
                        snapshot = IncludeSnapshot(
                            root,
                            path,
                            watch=watch,
                            forced=tuple(root / item for item in sorted(forced)),
                        )
                        snapshots[name] = captures.enter_context(closing(snapshot))
                        _merge_inputs(
                            inputs,
                            {
                                item: None
                                if state is None
                                else {"sha256": state["sha256"]}
                                for item, state in snapshot.describe_inputs().items()
                            },
                        )
                        profiles[name] = _resolved_profile(root, settings, arguments)
                        grouped[path] = (
                            count_function_metadata(source_bytes.decode("utf-8")) > 1
                        )
                    programs.observe_sources(grouped, jobs)
                    results = pool.map(partial(preprocess_source, root), grouped)
                    for name, text in zip(batch, results, strict=True):
                        expanded[name] = text
                        snapshots[name].validate()
        programs.validate()
        watch.validate()
        tools = {
            name: {"sha256": value["sha256"]}
            for name, value in programs.helpers.items()
        }
        tool_programs = [
            description for _, _, description in programs.snapshots.values()
        ]
    Path(request["result"]).write_text(
        json.dumps(
            {
                "expanded": expanded,
                "inputs": inputs,
                "profiles": profiles,
                "programs": tool_programs,
                "tools": tools,
            }
        )
        + "\n"
    )


def _worker(request_path: Path) -> None:
    from harness.domain.manifests import load_manifest_generation

    request = _json(request_path)
    root = Path(request["root"])
    if "inspect_assembly" in request:
        _assembly_worker(root, request)
        return
    if "preprocess_sources" in request:
        _preprocess_worker(root, request)
        return
    with acquire_writer(root):
        generation = load_manifest_generation(root)
        if "views" in request:
            views = request["views"]
            if not 1 <= len(views) <= 8:
                raise ValueError("invalid preservation batch size")
            claimed = set()
            payload = {}
            for view in views:
                target = view["target"]
                manifest = generation.manifests[target]
                paths = set(manifest.sources + manifest.support_sources)
                if target in payload or claimed.intersection(paths):
                    raise ValueError("overlapping preservation batch")
                claimed.update(paths)
                payload[target] = _capture_view(root, view, generation)
        else:
            payload = _capture_view(root, request, generation)
        if load_manifest_generation(root) != generation:
            raise ValueError("preservation manifest or source claims changed")
    Path(request["result"]).write_text(json.dumps(payload, indent=2) + "\n")


def _capture_view(root, request, generation):
    from harness.decomp.metadata import _claims
    from harness.domain.registry import resolve_target_functions
    from harness.common.io import repo_layout
    from harness.match.asm_diff import AsmDiffRequest, run_asm_diff_one
    from harness.match.grouped import compare_selected_members
    from harness.match.status_programs import StatusPrograms
    from harness.domain.functions import parse_function_records
    from harness.domain.tags import MATCH_TAG_RE, RESIDUAL_TAG_RE, STATUS_TAG_RE

    environment = dict(os.environ)
    environment.pop("_", None)
    results = []
    callsites = {}
    data_consumers = {}
    retained_references = {}
    support_images = {}
    data_bindings = {}
    support_programs = []
    inspection_unavailable = []
    inspected_sources = {}
    members = []
    with closing(StatusPrograms(root)) as programs, ExitStack() as stack:
        watch = stack.enter_context(closing(PathWatch({root / CONFIGURATION_PATH})))
        manifests = generation.manifests
        manifest = manifests[request["target"]]
        authored_sources = {}
        captured_inputs, required, companions = _coverage(
            root,
            manifest,
            set(request["selectors"]),
            {root / name for name in request["headers"]},
            set(request["changed_sources"]) | set(request.get("changed_support", ())),
            watch,
            assembly=request.get("assembly"),
            authored_sources=authored_sources,
            generation=generation,
            bounded=(
                set(request["bounded_addresses"])
                if request.get("bounded_addresses")
                else _boundary_addresses(root, manifest)
            ),
        )
        watch.add_paths({root / name for name in captured_inputs})
        # Recheck the union once under the full watch before reusing coverage.
        for name in {
            key for unit in authored_sources.values() for key in unit["inputs"]
        }:
            _observe(root, name, watch, captured_inputs)
        if request.get("prospective"):
            for name in request["changed_sources"]:
                path = _path(root, name)
                if name not in authored_sources or path.suffix != ".c":
                    raise ValueError(
                        f"prospective change lacks an authored C claim: {name}"
                    )
                images, _, _ = _inspect_assembly_unit(root, name)
                _merge_inputs(
                    captured_inputs, _assembler_dependencies(root, images, name, watch)
                )
        if request.get("data_rows"):
            from harness.match.storage import (
                capture_data_binding,
                interior_dispatches,
                retained_dispatch,
            )

            def read_storage(name):
                return _observe(root, name, watch, captured_inputs)

            for row in request["data_rows"]:
                key = f"0x{row['address']:08X}"
                if key in data_bindings:
                    raise ValueError("prospective data proof repeats a storage address")
                if request.get("string_views"):
                    from harness.match.string_views import capture_string_view

                    data_bindings[key] = capture_string_view(
                        root,
                        manifest,
                        row["address"],
                        row["spelling"],
                        read_storage,
                        manifests,
                    )
                    continue
                from .raw_data import capture_raw_storage

                capture = (
                    capture_raw_storage
                    if row.get("raw_argument")
                    else capture_data_binding
                )
                data_bindings[key] = capture(
                    root,
                    manifest,
                    row["address"],
                    row["spelling"],
                    read_storage,
                    manifests=manifests,
                    **(
                        {}
                        if row.get("raw_argument")
                        else {"word": request.get("word_views", False)}
                    ),
                )
                storage = data_bindings[key]
                if storage.get("kind") == "textbin":
                    from harness.match.members import retained_string_sites

                    if sites := retained_string_sites(
                        manifest, storage, row["spelling"], read_storage
                    ):
                        storage["retained_string_sites"] = sites
                if row["address"] in request.get("retained_tables", ()):
                    storage = data_bindings[key]
                    sites = interior_dispatches(root, manifest, storage, read_storage)
                    if sites:
                        storage["interior_dispatches"] = sites
                    else:
                        storage["retained_dispatch"] = retained_dispatch(
                            root, manifest, row["address"], read_storage
                        )
        if request.get("prospective") and companions:
            from harness.build.support import compile_support
            from harness.match.support import capture_support_image

            for row in companions:
                name = row["source"]
                if name not in manifest.sources + manifest.support_sources:
                    raise ValueError(
                        f"prospective companion has no reviewed claim: {name}"
                    )
                source = _path(root, name)
                images, inspection_programs, _ = _inspect_assembly_unit(root, name)
                stack.enter_context(
                    guard_prospective_programs(
                        root, inspection_programs, watch=programs.watch
                    )
                )
                _merge_inputs(
                    captured_inputs, _assembler_dependencies(root, images, name, watch)
                )
                output = root / "out/prospective-support" / Path(name).with_suffix(".o")
                program, arguments = compile_support(root, source, output)
                stack.enter_context(
                    guard_prospective_programs(root, [program], watch=programs.watch)
                )
                for description in (*inspection_programs, program):
                    if description not in support_programs:
                        support_programs.append(description)
                image = capture_support_image(
                    repo_layout(root),
                    manifest,
                    output,
                    lambda path: _observe(root, path, watch, captured_inputs),
                    unreviewed_storage=row.get("storage") == "proposed-identity",
                    manifests=manifests,
                )
                support_images[name] = {"arguments": arguments, "image": image}
                data_consumers[name] = {
                    **image["bindings"],
                    **{key: item["address"] for key, item in image["exports"].items()},
                }
        functions = tuple(
            parse_function_id(selector) for selector in request["selectors"]
        )
        companion_sources = {row["source"] for row in companions}
        bounded_addresses = (
            set(request["bounded_addresses"])
            if request.get("bounded_addresses")
            else None
        )
        for resolved in resolve_target_functions(root, functions, manifests=manifests):
            function = resolved.id
            selector = str(function)
            if (
                bounded_addresses is not None
                and function.address not in bounded_addresses
            ):
                # A proposed identity without a reviewed boundary carries no
                # original bytes; its translation unit is proven above as a
                # companion instead of through native member capture.
                continue
            if resolved.source is None:
                raise ValueError(
                    f"preservation member has no authored source: {selector}"
                )
            source = resolved.source.relative_to(root).as_posix()
            member_inputs = authored_sources.get(source)
            if member_inputs is None:
                if source in companion_sources:
                    continue
                raise ValueError(
                    f"preservation member missing from coverage: {selector}"
                )
            if any(
                str(parse_function_id(member["selector"])) not in request["selectors"]
                for member in member_inputs["functions"]
            ):
                raise ValueError(
                    "preservation check omits a compiled translation-unit member"
                )
            if len(member_inputs["functions"]) == 1 or request.get("prospective"):
                inspected_sources[resolved.source] = len(member_inputs["functions"]) > 1
            else:
                inspection_unavailable.append(
                    {
                        "selector": str(function),
                        "source": str(resolved.source),
                        "reason": "ordinary compiler inspection does not accept grouped sources",
                    }
                )
            claims = _claims(
                root,
                [
                    {
                        "target": request["target"],
                        "address": f"0x{function.address:08X}",
                        "source": source,
                        "status": "valid",
                    }
                ],
            )
            if (
                claims[0]["claim"] is None
                or claims[0]["findings"]
                or any(
                    claims[0]["claim"].get(key) is None
                    for key in ("status", "match_percent", "residual")
                )
            ):
                raise ValueError(
                    "preservation requires complete authored progress metadata"
                )
            authored = next(
                record
                for record in parse_function_records(
                    _read(resolved.source).decode("utf-8"), validate_progress=False
                )
                if record.address == function.address
            )
            members.append(
                (function, resolved, source, member_inputs, claims, authored)
            )

        # This namespace has a fresh build tree and read-only authored inputs.
        # Watch all producers before compiling, then compare in selector order.
        from harness.build.compilation import compile_objects_parallel

        ordinary = [path for path, grouped in inspected_sources.items() if not grouped]
        jobs = compile_jobs(len(ordinary), request.get("compiler_limit"))
        programs.observe_sources(inspected_sources, jobs)
        logs = {}
        produced = {}
        if jobs > 1:
            failures = compile_objects_parallel(
                root, ordinary, jobs=jobs, logs=logs, produced=produced
            )
            if failures:
                path, reason = next(iter(failures.items()))
                raise ValueError(
                    f"preservation compilation failed for {path}: {reason}"
                )
        layout = repo_layout(root)
        grouped_requests = {}
        payloads = {}
        for function, resolved, source, member_inputs, claims, authored in members:
            grouped = len(member_inputs["functions"]) > 1
            comparison = AsmDiffRequest(
                source_path=resolved.source,
                address=function.address,
                binary_path=root / manifest.binary,
                load_address=manifest.load_address,
                output_root=root / "out/asm-diff",
                canonical_bindings=member_inputs["bindings"],
                section_placements=manifest.section_placements.get(
                    function.address, ()
                ),
                manifests={manifest.id.value: manifest},
                diagnostics=True,
                image_evidence=True,
                preserve_partial_table=bool(
                    authored.status == "partial"
                    and source not in request.get("changed_sources", ())
                    and not grouped
                ),
            )
            if grouped:
                grouped_requests.setdefault(source, []).append(comparison)
            else:
                if jobs == 1:
                    production = programs.compile_isolated(resolved.source, generation)
                    if production is not None:
                        logs[resolved.source], produced[resolved.source] = production
                payload = run_asm_diff_one(
                    comparison,
                    layout=layout,
                    produced=produced.pop(resolved.source, None),
                )
                payloads[function.address] = payload
                if resolved.source in logs:
                    log = Path(payload["outputs"]["build_log"])
                    content = logs.pop(resolved.source)
                    if not log.exists():
                        log.write_text(content, encoding="utf-8")
        for requests in grouped_requests.values():
            compared = compare_selected_members(
                requests, layout=layout, generation=generation
            )
            if set(compared) != {item.address for item in requests}:
                raise ValueError("incomplete preservation group comparison")
            payloads.update(compared)
        for function, resolved, source, member_inputs, claims, authored in members:
            payload = payloads[function.address]
            if "function_image" not in payload:
                raise ValueError("native comparison omitted complete function image")
            checks = request.get("callsites", {}).get(str(function))
            if checks or request.get("data_census"):
                from harness.match._asm_link import verified_link_input

                obj = _path(root, payload["current_object"])
                if len(member_inputs["functions"]) > 1:
                    linked = obj.with_name(obj.name + ".elf")
                else:
                    linked = obj.with_suffix(".linked.o")
                    placements = manifest.section_placements.get(function.address, ())
                    obj = verified_link_input(
                        obj, {item.section: item.address for item in placements}, _read
                    )
            if request.get("data_census"):
                from harness.match.support import capture_authored_imports

                imports, compiled = capture_authored_imports(
                    root,
                    obj,
                    linked,
                    member_inputs["bindings"],
                    function=payload["function"],
                    address=function.address,
                    current_sha256=payload["function_image"]["current_sha256"],
                    partial_table=payload["function_image"].get("partial_jump_table"),
                    data_sections={
                        name: row
                        for name, row in member_inputs["data_sections"].items()
                        if len(member_inputs["functions"]) > 1
                        or any(
                            parse_function_id(owner).address == function.address
                            for owner in row["owners"]
                        )
                    },
                )
                if request.get("word_views") or request.get("string_views"):
                    for row in request["data_rows"]:
                        view = data_bindings[f"0x{row['address']:08X}"]
                        expected = view["consumers"].get(source) == function.address
                        if expected and (
                            len(member_inputs["functions"]) != 1
                            or imports.get(row["spelling"]) != row["address"]
                        ):
                            raise ValueError(f"unverified word relocation: {function}")
                        if expected and request.get("string_views"):
                            from harness.domain.mips import data_references

                            accesses = [
                                op
                                for _, dest, _, op in data_references(compiled)
                                if dest == row["address"]
                            ]
                            if not accesses or set(accesses) != {"addiu"}:
                                raise ValueError(
                                    f"unverified linked string address: {function}"
                                )
                        if not expected and row["spelling"] in imports:
                            raise ValueError(f"unexpected word relocation: {function}")
                if imports and not payload["exact_match"]:
                    from harness.match.storage import retained_import_references

                    original = next(
                        row["original"]
                        for row in member_inputs["functions"]
                        if row["address"] == function.address
                    )
                    if refs := retained_import_references(original, compiled, imports):
                        retained_references[str(function)] = refs
                if peer := request.get("peer_imports", {}).get(str(function)):
                    name, expected = peer
                    if imports.get(name) != expected or not payload["exact_match"]:
                        raise ValueError(
                            f"unverified peer table import: {function} {name}"
                        )
                bindings = data_consumers.setdefault(source, {})
                for name, address in imports.items():
                    if bindings.setdefault(name, address) != address:
                        raise ValueError(
                            "authored data consumer bindings disagree across compared members"
                        )
            if checks:
                from dataclasses import asdict
                from harness.match.callsites import prove_callsites

                original = next(
                    row["original"]
                    for row in member_inputs["functions"]
                    if row["address"] == function.address
                )
                proven = []
                for claim in checks:
                    try:
                        proven.extend(
                            asdict(site)
                            for site in prove_callsites(
                                repo_layout(root),
                                resolved.source,
                                obj,
                                linked,
                                function=payload["function"],
                                address=function.address,
                                original=original,
                                spelling=claim["spelling"],
                                destination=claim["destination"],
                                source_lines=tuple(claim["lines"]),
                                shifted_call=claim.get("shifted_call", False),
                                exact_match=payload["exact_match"],
                                reviewed_rodata_size=next(
                                    (
                                        item.size
                                        for item in manifest.section_placements.get(
                                            function.address, ()
                                        )
                                        if item.section == ".rodata"
                                    ),
                                    0,
                                ),
                                expanded_sites=tuple(claim["sites"])
                                if claim.get("expanded_argument")
                                else (),
                            )
                        )
                    except ValueError as error:
                        raise ValueError(f"{function}: {error}") from error
                callsites[str(function)] = proven
            progress_text = []
            for pattern in (STATUS_TAG_RE, MATCH_TAG_RE, RESIDUAL_TAG_RE):
                matches = list(pattern.finditer(authored.metadata))
                if len(matches) != 1:
                    raise ValueError(
                        "preservation requires unique attached progress tags"
                    )
                progress_text.append(matches[0].group(0))
            results.append(
                {
                    "selector": str(function),
                    "profile": _profile(root, source),
                    "claim": claims[0]["claim"],
                    "progress_text": progress_text,
                    "payload": payload,
                }
            )
        watch.validate()
        programs.validate()
        tool_inputs = {
            name: {"sha256": value["sha256"]}
            for name, value in programs.helpers.items()
        }
        tool_programs = [
            programs.common,
            *support_programs,
            *sorted(
                (description for _, _, description in programs.snapshots.values()),
                key=lambda value: json.dumps(value, sort_keys=True),
            ),
        ]
    return {
        "records": results,
        **({"callsites": callsites} if request.get("callsites") else {}),
        "inputs": captured_inputs,
        "required_selectors": required,
        "companion_build_coverage": companions,
        **(
            {
                "support_images": support_images,
                "data_bindings": data_bindings,
                "data_consumers": data_consumers,
                "retained_references": retained_references,
            }
            if request.get("prospective")
            else {}
        ),
        "tools": tool_inputs,
        "programs": tool_programs,
        "inspection_unavailable": inspection_unavailable,
        "environment_sha256": _digest(json.dumps(environment, sort_keys=True).encode()),
    }


if __name__ == "__main__":
    _worker(Path(sys.argv[1]))
