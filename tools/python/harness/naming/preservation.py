"""Verify captured naming PRE/POST code; retain isolated outputs on success or failure."""

from __future__ import annotations

from contextlib import ExitStack, closing, contextmanager
from concurrent.futures import ThreadPoolExecutor
from functools import lru_cache, partial
from itertools import batched, chain
import json
import os
from pathlib import Path
import re
import shutil
import sys
import tempfile

from harness.build.compiler import CONFIGURATION_PATH
from harness.common.lease import acquire_writer, require_writer
from harness.common.lexicon import mask_c_text
from harness.common.observation import PathWatch
from harness.common.process import run_bounded
from harness.common.resources import compile_jobs
from harness.domain.ids import normalize_target_id, parse_function_id
from harness.naming.mounts import override_mounts
from harness.naming.assembly import (
    _assembler_dependencies,
    _assembly_worker,
    _inspect_assembly_unit,
)
from harness.naming.evidence import (
    _compiler_profile,
    _profile,
    _resolved_profile,
    _DISCOVERY_SAMPLE_LIMIT,
    _LIMIT,
    _baseline,
    _digest,
    _json,
    _selectors,
    _rewrite,
    _merge_inputs,
    _observe,
    _path,
    _read,
    planned_paths,
)

from harness.naming.comparison import (
    companion_coverage,
    compare_baseline,
    compare_prospective_support,
    verify_field_consumers,
    compare_view,
    program_facts,
)

_CHECKER_INPUTS = (
    "tools/python/harness/naming/preservation.py",
    "tools/python/harness/naming/assembly.py",
    "tools/python/harness/naming/mounts.py",
    "tools/python/harness/match/members.py",
    "tools/python/harness/naming/comparison.py",
    "tools/python/harness/naming/evidence.py",
    "tools/python/harness/naming/cli.py",
    "tools/python/harness/macros/definitions.py",
    "tools/python/harness/common/lexicon.py",
    "tools/python/harness/domain/functions.py",
    "tools/python/harness/domain/claims.py",
    "tools/python/harness/domain/sources.py",
    "tools/python/harness/match/storage.py",
    "tools/python/harness/familiars/calls.py",
    "tools/python/harness/domain/psx.py",
    "tools/python/harness/macros/facts.py",
    "include/memory/scratchpad.h",
    "tools/python/harness/naming/rename.py",
    "tools/python/harness/naming/foreign.py",
    "tools/python/harness/match/callsites.py",
    "tools/python/harness/build/dependencies.py",
    "tools/python/harness/build/driver.py",
    "tools/python/harness/build/expansion.py",
    "tools/python/harness/build/dispatch.py",
    "tools/python/harness/build/invocation.py",
    "tools/python/harness/build/programs.py",
    "tools/python/harness/build/runtime.py",
    "tools/python/harness/build/compiler.py",
    "tools/python/harness/build/assembler_inputs.py",
    "tools/python/harness/common/lookups.py",
    "tools/python/harness/common/resources.py",
    "tools/python/harness/domain/cache.py",
)


def _transactions(root: Path, plan: dict, target: str):
    initial = {}
    state = {}
    inputs = set()
    names = []
    for entry in plan["transactions"]:
        receipt_path = _path(root, entry["rename"], evidence=True)
        receipt = _json(receipt_path)
        inputs.add(receipt_path)
        if (
            receipt.get("operation") != "naming"
            or receipt.get("action") != "rename"
            or receipt.get("passed") is not True
            or receipt.get("applied") is not True
            or receipt.get("scope", {}).get("target") != target
        ):
            raise ValueError(
                "preservation transaction is refused or belongs to another target"
            )
        scope = receipt["scope"]
        if not all(
            isinstance(scope.get(key), str)
            and re.fullmatch(r"[A-Za-z_]\w*", scope[key])
            for key in ("old", "new")
        ):
            raise ValueError("preservation transaction requires identifier spellings")
        if any(
            receipt.get(key)
            for key in (
                "foreign",
                "refused_foreign",
                "refusals",
                "inserts",
                "owned_aliases",
                "alias_consumers",
            )
        ):
            raise ValueError(
                "preservation requires target-local spelling-only transactions"
            )
        capture = receipt["pre_capture"]["files"]
        if len(capture) != len({row["path"] for row in capture}) or {
            row["path"] for row in capture
        } != planned_paths(receipt):
            raise ValueError("preservation PRE does not cover the complete transaction")
        for row in capture:
            name = row["path"]
            _path(root, name)
            if not (
                name.startswith(("src/bof3/", "include/", f"config/targets/{target}/"))
                or name == "config/compiler/object-flags.cmake"
            ):
                raise ValueError(
                    "preservation transaction path is outside source/config scope"
                )
            content = None
            if row["exists"]:
                copied = _path(root, row["copy"], evidence=True)
                content = _read(copied)
                inputs.add(copied)
                if len(content) != row["bytes"] or _digest(content) != row["sha256"]:
                    raise ValueError("preservation PRE copy is damaged")
            if name in state and state[name] != content:
                raise ValueError(
                    "preservation transaction order or PRE content changed"
                )
            initial.setdefault(name, content)
            state[name] = content
        for row in receipt["edits"]:
            name = row["file"]
            if state[name] is None:
                raise ValueError("preservation edit has no PRE content")
            state[name] = _rewrite(state[name], receipt, name)
        for move in receipt.get("renames", ()):
            if state[move["to"]] is not None:
                raise ValueError("preservation rename destination was not absent")
            state[move["to"]] = state[move["from"]]
            state[move["from"]] = None
        closure = receipt.get("owned_spelling_check", {})
        expected = {row["file"] for row in receipt["edits"]}
        for move in receipt.get("renames", ()):
            expected.discard(move["from"])
            expected.add(move["to"])
        if (
            closure.get("checked") is not True
            or closure.get("unreadable")
            or closure.get("old_spelling_remaining")
            or {row["file"] for row in closure.get("files", ())} != expected
            or any(
                row.get("checked") is not True or row.get("old_spelling_remaining")
                for row in closure["files"]
            )
        ):
            raise ValueError(
                "preservation transaction has incomplete spelling coverage"
            )
        names.append((receipt["scope"]["old"], receipt["scope"]["new"]))
    for name, content in state.items():
        path = _path(root, name)
        inputs.add(path)
        actual = _read(path) if path.exists() else None
        if actual != content:
            raise ValueError(
                f"preservation POST differs from captured transaction: {name}"
            )
    return initial, inputs, names


def _reviewed_boundary_addresses(root, target):
    """Return target-layout addresses that carry a reviewed splat boundary.

    Proposed-identity members (suggested lifts in padding regions) have no
    concrete boundary, so native capture cannot compare their original bytes.
    """
    from harness.domain.layout import parse_splat_text
    from harness.domain.manifests import load_manifest_generation

    manifest = load_manifest_generation(root).manifests[target]
    splat = root / manifest.splat
    layout = parse_splat_text(
        _read(splat).decode("utf-8"), manifest.load_address, origin=splat
    )
    return {
        boundary.virtual_start
        for boundary in layout.boundaries
        if boundary.virtual_start is not None
    }


def _coverage(
    root,
    manifest,
    selectors,
    headers,
    changed_sources,
    watch,
    *,
    overrides=None,
    sample=None,
    assembly=None,
    prepare=None,
    prepared=None,
    authored_sources=None,
    generation=None,
    bounded=None,
):
    """Find affected members and support units in one guarded input view."""
    from harness.build.compiler import parse_compiler_configuration
    from harness.build.dependencies import IncludeSnapshot, collect_forced_paths
    from harness.domain.functions import parse_function_records
    from harness.match.members import capture_target_members

    if not manifest.has_explicit_sources:
        raise ValueError("preservation requires explicit manifest source coverage")
    discovery = overrides is not None
    overrides = overrides or {}
    inputs, required, companions = {}, set(), []
    selected = {}
    if bounded is None:
        bounded = _reviewed_boundary_addresses(root, manifest.id.value)
    current = _observe(root, CONFIGURATION_PATH, watch, inputs)
    flags = overrides.get(root / CONFIGURATION_PATH, current)
    configuration = parse_compiler_configuration((flags or b"").decode("utf-8"))
    _observe(root, "config/compiler/variants.json", watch, inputs)
    _observe(root, f"config/targets/{manifest.id.value}/target.toml", watch, inputs)
    for source in sorted(manifest.sources + manifest.support_sources):
        path = _path(root, source)
        current = _observe(root, source, watch, inputs)
        content = overrides.get(path, current)
        if content is None:
            raise ValueError(f"preservation manifest source is missing: {source}")
        assembly_consumer = assembly is not None and not headers.isdisjoint(
            root / name for name in assembly[source]
        )
        if path.suffix in {".s", ".S"}:
            if prepare is not None:
                prepare[source] = {source: _digest(content)}
                continue
            if assembly_consumer or source in changed_sources:
                companions.append(
                    {
                        "target": manifest.id.value,
                        "source": source,
                        "required_check": "target build with a fresh assembly object",
                    }
                )
            continue
        if path.suffix != ".c":
            raise ValueError(f"unsupported preservation translation unit: {source}")
        if prepared is not None:
            header_consumer = assembly_consumer or any(
                prepared[source].get(name) is not None and root / name in headers
                for name in prepared[source]
            )
        else:
            _, arguments = _compiler_profile(root, source, content, configuration)
            forced = collect_forced_paths(root, arguments, root)
            with closing(
                IncludeSnapshot(
                    root,
                    path,
                    forced=tuple(root / name for name in sorted(forced)),
                    overrides=overrides,
                    watch=watch,
                    sample=sample,
                )
            ) as includes:
                included = includes.describe_digests()
                _merge_inputs(
                    inputs,
                    {
                        name: None if digest is None else {"sha256": digest}
                        for name, digest in included.items()
                    },
                )
                header_consumer = assembly_consumer or not headers.isdisjoint(
                    includes.content
                )
                if prepare is not None:
                    prepare[source] = included
                    for item in includes.paths & overrides.keys():
                        value = overrides[item]
                        prepare[source][item.relative_to(root).as_posix()] = (
                            _digest(value) if value is not None else None
                        )
        if (
            prepare is not None
            or discovery
            and not (header_consumer or source in changed_sources)
        ):
            continue
        records = parse_function_records(
            content.decode("utf-8"), validate_progress=False
        )
        all_members = {
            f"{manifest.id.value}@{record.address:08x}" for record in records
        }
        # Proposed-identity members without a reviewed boundary carry no
        # original bytes, so only bounded members join the native roster.
        members = {
            f"{manifest.id.value}@{record.address:08x}"
            for record in records
            if record.address in bounded
        }
        if not (
            all_members & selectors or header_consumer or source in changed_sources
        ):
            continue
        if not records or not members:
            # A unit without function records, or whose members are all
            # proposed identities, is proven through the target build.
            companion = {
                "target": manifest.id.value,
                "source": source,
                "required_check": "target build",
            }
            if records and not members:
                # Every member is a proposed identity in unreviewed storage;
                # prove the unit without a native byte comparison.
                companion["storage"] = "proposed-identity"
            if not discovery:
                companion["profile"] = _profile(root, source)
            companions.append(companion)
            continue
        required.update(members)
        if discovery:
            if authored_sources is not None:
                authored_sources[source] = None
        else:
            selected[source] = members
    for source, captured in capture_target_members(
        root, selected, generation=generation
    ).items():
        _merge_inputs(inputs, captured["inputs"])
        if selected[source] != {
            str(parse_function_id(member["selector"]))
            for member in captured["functions"]
        }:
            raise ValueError(f"preservation translation-unit members changed: {source}")
        if authored_sources is not None:
            authored_sources[source] = captured
    if not discovery and not required.issubset(selectors):
        raise ValueError(
            "preservation omits affected translation-unit members: "
            + ", ".join(sorted(required - selectors))
        )
    return inputs, sorted(required), companions


def _verify_manifest_inventory(root, inventory):
    from harness.domain.cache import collect_manifest_inventory

    if collect_manifest_inventory(root) != inventory:
        raise ValueError("preservation manifest inventory changed")


def _affected_targets(
    root,
    manifests,
    headers,
    changed_sources,
    watch,
    inputs,
    overrides,
    sample,
    *,
    assembly=None,
    prepare=None,
    prepared=None,
):
    affected = {}
    for target, manifest in sorted(manifests.items()):
        authored = {}
        observed, required, companions = _coverage(
            root,
            manifest,
            set(),
            headers,
            changed_sources,
            watch,
            overrides=overrides,
            sample=sample,
            assembly=assembly,
            prepare=prepare,
            prepared=prepared,
            authored_sources=authored,
        )
        _merge_inputs(inputs, observed)
        if required or companions:
            affected[target] = {
                "required_selectors": required,
                "companion_build_coverage": companions,
                "authored_sources": sorted(authored),
            }
    return affected


def _discover_header_targets(root, initial, headers, views, stack, directory, launcher):
    """Pin the complete manifest inventory and scan captured PRE and current POST."""
    return _discover_header_views(
        root, initial, {}, headers, views, stack, directory, launcher
    )


def _discover_header_views(
    root,
    pre_bytes,
    post_bytes,
    headers,
    views,
    stack,
    directory,
    launcher,
    *,
    census_spellings=(),
    previous=None,
):
    """Discover the complete affected union in two explicit isolated views."""
    from harness.common.inputs import InputBatch, read_input
    from harness.domain.cache import collect_manifest_inventory
    from harness.domain.manifests import load_target_manifests

    inventory = collect_manifest_inventory(root)
    paths, directories = inventory
    watch = stack.enter_context(
        closing(
            PathWatch(
                {root / name for name in paths},
                directories={root / name for name in directories},
            )
        )
    )
    _verify_manifest_inventory(root, inventory)
    if any(
        name.endswith(".toml") and (name not in paths or overrides[name] is None)
        for overrides in (pre_bytes, post_bytes)
        for name in overrides
    ):
        raise ValueError("preservation cannot replay a changed manifest inventory")
    from harness.build.compiler import COMPILER_INPUTS

    inputs = {}
    for name in sorted(set(_CHECKER_INPUTS) | set(COMPILER_INPUTS)):
        if name in pre_bytes or name in post_bytes:
            raise ValueError(f"preservation cannot override discovery code: {name}")
        _observe(root, name, watch, inputs)
    manifest_contents = {name: _observe(root, name, watch, inputs) for name in paths}

    def phase_manifests(overrides):
        def read_claim(name):
            if name in overrides:
                _observe(root, name, watch, inputs)
                return overrides[name]
            return read_input(root / name)[1]

        return load_target_manifests(
            root,
            read_manifest=lambda name: overrides.get(name, manifest_contents[name]),
            read_claim=read_claim if overrides else None,
        )

    phase_bytes = {"pre": pre_bytes, "post": post_bytes}
    changed_sources = pre_bytes.keys() | post_bytes.keys()
    # A single guarded sample for shared headers and negative lookups avoids
    # reopening the same paths for every translation unit in both phases.
    with InputBatch(root) as batch:
        sample_bytes = 0

        @lru_cache(maxsize=None)
        def sample(path):
            nonlocal sample_bytes
            state, content = batch.read(path, max_bytes=_LIMIT, single_link=True)
            sample_bytes += len(content) if content is not None else 0
            if sample_bytes > _DISCOVERY_SAMPLE_LIMIT:
                raise ValueError("preservation discovery exceeds its byte bound")
            return state, content

        phases, assembly, phase_programs, census = {}, {}, [], {}
        for phase, proposed in phase_bytes.items():
            manifests = phase_manifests(proposed)
            changes = {root / name: content for name, content in proposed.items()}
            expected = {}
            _affected_targets(
                root,
                manifests,
                headers,
                changed_sources,
                watch,
                inputs,
                changes,
                sample,
                prepare=expected,
            )
            assembly[phase], programs, previous = _inspect_phase(
                root,
                expected,
                proposed,
                directory,
                launcher,
                phase,
                watch,
                inputs,
                previous=previous,
                census_spellings=census_spellings,
            )
            if census_spellings:
                owners = {
                    source: owner
                    for owner, manifest in manifests.items()
                    for source in manifest.sources + manifest.support_sources
                }
                census[phase] = {
                    source: {**row, "target": owners[source]}
                    for source, row in previous["units"].items()
                }
            for program in programs:
                if program not in phase_programs:
                    phase_programs.append(program)
            data_sources = {
                name
                for name, unit in census.get(phase, {}).items()
                if any(
                    set(unit[key]).intersection(census_spellings)
                    for key in (
                        "mentions",
                        "expanded_mentions",
                        "assembly_mentions",
                        "dependency_mentions",
                    )
                )
            }
            phases[phase] = _affected_targets(
                root,
                manifests,
                headers,
                changed_sources | data_sources,
                watch,
                inputs,
                changes,
                sample,
                assembly=assembly[phase],
                prepared=expected,
            )
            if views is None:
                # A native worker visits its own manifest only. Partition after
                # discovery so each request still covers every claimed source.
                assembly[phase] = {
                    owner: {
                        source: assembly[phase][source]
                        for source in manifest.sources + manifest.support_sources
                    }
                    for owner, manifest in manifests.items()
                }
        sample.cache_clear()
    if views is None:
        watch.validate()
        return inputs, phases, watch, inventory, assembly, phase_programs, census
    missing = (phases["pre"].keys() | phases["post"].keys()) - views.keys()
    if missing:
        raise ValueError(
            "preservation omits shared-header consumer targets: "
            + ", ".join(sorted(missing))
        )
    for target, view in views.items():
        required, has_companions = set(), False
        for roster in phases.values():
            if target in roster:
                required.update(roster[target]["required_selectors"])
                has_companions |= bool(roster[target]["companion_build_coverage"])
        if required - set(view["selectors"]):
            raise ValueError(
                "preservation omits affected translation-unit members: "
                + ", ".join(sorted(required - set(view["selectors"])))
            )
        if not view["selectors"] and not has_companions:
            raise ValueError(
                "empty consumer selectors require a support-only affected closure"
            )
    watch.validate()
    return inputs, phases, watch, inventory, assembly


def _inspect_phase(
    root,
    expected,
    overrides,
    directory,
    launcher,
    phase,
    watch,
    inputs,
    *,
    census_spellings=(),
    census_addresses=(),
    previous=None,
):
    configuration = {}
    for name in (CONFIGURATION_PATH, "config/compiler/variants.json"):
        content = overrides.get(name, _observe(root, name, watch, inputs))
        configuration[name] = _digest(content) if content is not None else None
    reused = {}
    if (
        previous is not None
        and previous["configuration"] == configuration
        and previous["launcher"] == launcher
        and set(census_spellings) <= previous["spellings"]
        and set(census_addresses) <= previous["addresses"]
    ):
        watch.validate()
        if _digest(_read(Path(launcher["path"]))) != launcher["sha256"]:
            raise ValueError(
                "preservation sandbox launcher changed before reusing inspection"
            )
        # A sandbox overlay on a program lookup path changes the generation even
        # when the corresponding host lookup is unchanged. Treat either overlay
        # as a reason to inspect that unit again.
        overlay_paths = {
            str(root / name) for name in previous["override_paths"] | overrides.keys()
        }
        prior_expected, prior_units = previous["expected"], previous["units"]
        for source, current in expected.items():
            if current != prior_expected.get(source):
                continue
            unit = prior_units[source]
            if any(
                overlay_paths & previous["programs"][key]["nodes"].keys()
                for key in unit["programs"]
            ):
                continue
            for name, state in unit["inputs"].items():
                if name in overrides:
                    content = overrides[name]
                    visible = None if content is None else {"sha256": _digest(content)}
                else:
                    if name not in inputs:
                        _observe(root, name, watch, inputs)
                    visible = inputs[name]
                if visible != state:
                    break
            else:
                reused[source] = unit
    pending = {
        source: current for source, current in expected.items() if source not in reused
    }
    result = (
        _namespace(
            root,
            directory,
            overrides,
            {
                "inspect_assembly": pending,
                "configuration": configuration,
                "census_spellings": list(census_spellings),
                "census_addresses": list(census_addresses),
            },
            f"assembly-{phase}",
            launcher,
        )
        if pending
        else {"units": {}, "programs": {}}
    )
    if result["units"].keys() != pending.keys():
        raise ValueError(
            f"preservation {phase} assembler inspection omitted translation units"
        )
    if reused:
        needed = {key for unit in reused.values() for key in unit["programs"]}
        for key in needed:
            result["programs"].setdefault(key, previous["programs"][key])
    result["units"].update(reused)
    from harness.build.programs import ProgramSnapshot

    units = result["units"]
    if units.keys() != expected.keys():
        raise ValueError(
            f"preservation {phase} assembler inspection omitted translation units"
        )
    for description in result["programs"].values():
        # External nodes are declared lookups only; their ancestor chains would
        # pull volatile directories outside the repository into the event watch.
        watch.add_paths(
            {
                Path(name)
                for name, node in description["nodes"].items()
                if name != "/" and node.get("root") == "repository"
            }
        )
        requests = [
            {key: value for key, value in row.items() if key != "lookups"}
            for row in description["requests"]
            if row["command"] is not None or row["role"] in {"executable", "script"}
        ]
        with closing(
            ProgramSnapshot.from_inputs(
                root,
                {"requests": requests, "runtime_seeds": description["runtime_seeds"]},
            )
        ) as programs:
            if program_facts([description], root, mapped_owners=True) != program_facts(
                [programs.describe()], root, mapped_owners=True
            ):
                raise ValueError(
                    f"preservation {phase} assembler inspection programs changed"
                )
    roster = {}
    # Shared assembler reads can occur in many units; check each input once per phase.
    sampled = {}
    for source, unit in units.items():
        for name, expected_state in unit["inputs"].items():
            if name not in sampled:
                content = _observe(root, name, watch, inputs)
                visible = overrides.get(name, content)
                sampled[name] = (
                    None if visible is None else {"sha256": _digest(visible)}
                )
            if expected_state != sampled[name]:
                raise ValueError(f"preservation assembler dependency changed: {name}")
        roster[source] = sorted(unit["inputs"])
    watch.validate()
    if reused:
        (directory / f"assembly-{phase}-reuse.json").write_text(
            json.dumps(
                {
                    "inspected": sorted(pending),
                    "reused_from_previous_phase": sorted(reused),
                },
                sort_keys=True,
            )
            + "\n"
        )
    return (
        roster,
        tuple(result["programs"].values()),
        {
            **result,
            "expected": expected,
            "configuration": configuration,
            "override_paths": set(overrides),
            "launcher": launcher,
            "spellings": set(census_spellings),
            "addresses": set(census_addresses),
        },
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
        for name in (CONFIGURATION_PATH, "config/compiler/variants.json"):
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
    from harness.decomp.metadata import _claims
    from harness.domain.manifests import load_manifest_generation
    from harness.domain.registry import resolve_target_functions
    from harness.match.asm_diff import match_target_source
    from harness.match.status_programs import StatusPrograms
    from harness.domain.functions import parse_function_records
    from harness.domain.tags import MATCH_TAG_RE, RESIDUAL_TAG_RE, STATUS_TAG_RE

    request = _json(request_path)
    environment = dict(os.environ)
    environment.pop("_", None)
    root = Path(request["root"])
    if "inspect_assembly" in request:
        _assembly_worker(root, request)
        return
    if "preprocess_sources" in request:
        _preprocess_worker(root, request)
        return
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
    with (
        acquire_writer(root),
        ExitStack() as stack,
        closing(StatusPrograms(root)) as programs,
    ):
        watch = stack.enter_context(closing(PathWatch({root / CONFIGURATION_PATH})))
        # The sandbox mounts a single read-only source view. Revalidate the
        # full claim sample once at the end instead of once per member.
        generation = load_manifest_generation(root)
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
                else None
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
                data_bindings[key] = capture_data_binding(
                    root,
                    manifest,
                    row["address"],
                    row["spelling"],
                    read_storage,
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
            from harness.io import repo_layout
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
                    guard_prospective_programs(root, inspection_programs)
                )
                _merge_inputs(
                    captured_inputs, _assembler_dependencies(root, images, name, watch)
                )
                output = root / "out/prospective-support" / Path(name).with_suffix(".o")
                program, arguments = compile_support(root, source, output)
                stack.enter_context(guard_prospective_programs(root, [program]))
                for description in (*inspection_programs, program):
                    if description not in support_programs:
                        support_programs.append(description)
                image = capture_support_image(
                    repo_layout(root),
                    manifest,
                    output,
                    lambda path: _observe(root, path, watch, captured_inputs),
                    unreviewed_storage=row.get("storage") == "proposed-identity",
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
        if jobs > 1:
            failures = compile_objects_parallel(root, ordinary, jobs=jobs, logs=logs)
            if failures:
                path, reason = next(iter(failures.items()))
                raise ValueError(
                    f"preservation compilation failed for {path}: {reason}"
                )
        for function, resolved, source, member_inputs, claims, authored in members:
            payload = match_target_source(
                root,
                manifest,
                function.address,
                resolved.source,
                image_evidence=True,
                preserve_partial_table=bool(
                    request.get("data_census")
                    and authored.status == "partial"
                    and source not in request.get("changed_sources", ())
                    and len(member_inputs["functions"]) == 1
                ),
            )
            if resolved.source in logs:
                log = Path(payload["outputs"]["build_log"])
                if not log.exists():
                    log.write_text(logs.pop(resolved.source), encoding="utf-8")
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
                from harness.io import repo_layout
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
        if load_manifest_generation(root) != generation:
            raise ValueError("preservation manifest or source claims changed")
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
    Path(request["result"]).write_text(
        json.dumps(
            {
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
                "environment_sha256": _digest(
                    json.dumps(environment, sort_keys=True).encode()
                ),
            },
            indent=2,
        )
        + "\n"
    )


def _sandbox(root, stack):
    executable = shutil.which("bwrap")
    if executable is None:
        raise ValueError("naming preservation requires the installed native sandbox")
    executable = Path(executable).resolve(strict=True)
    watch = stack.enter_context(closing(PathWatch({executable})))
    version = run_bounded(root, [str(executable), "--version"], output_limit=4096)
    if version["failure"] or version["exit_code"]:
        raise ValueError("preservation sandbox version query failed")
    return (
        {
            "path": str(executable),
            "sha256": _digest(_read(executable)),
            "version": version["stdout"].strip(),
        },
        watch,
    )


def _namespace(root, directory, overrides, view_scope, label, launcher):
    executable = launcher["path"]
    if _digest(_read(Path(executable))) != launcher["sha256"]:
        raise ValueError("preservation sandbox launcher changed")
    view = directory / label
    view.mkdir()
    workspace = view / "workspace"
    workspace.mkdir()
    (workspace / "build").mkdir()
    (workspace / "out").mkdir()
    command = [
        executable,
        "--unshare-all",
        "--die-with-parent",
        "--new-session",
        "--cap-drop",
        "ALL",
        "--ro-bind",
        "/",
        "/",
        "--proc",
        "/proc",
        "--dev",
        "/dev",
        "--tmpfs",
        "/tmp",
        "--tmpfs",
        "/run",
        "--chdir",
        str(root),
        "--setenv",
        "PYTHONDONTWRITEBYTECODE",
        "1",
        "--bind",
        str(workspace),
        str(root),
    ]
    # Keep build outputs and receipt quarantine on one mount so atomic retention
    # can rename between them. Other repository roots remain read-only bindings.
    for child in sorted(root.iterdir()):
        if child.name not in ("build", "out"):
            command.extend(("--ro-bind", str(child), str(child)))
    for name in ("binaries", "catalog", "index"):
        child = root / "out" / name
        if child.is_symlink():
            raise ValueError("preservation output view contains a symlink")
        if child.exists():
            command.extend(("--ro-bind", str(child), str(child)))
    request = {
        "root": str(root),
        **view_scope,
        "result": str(root / "out/preservation-result.json"),
    }
    request_path = view / "request.json"
    request_path.write_text(json.dumps(request) + "\n")
    command.extend(("--ro-bind", str(request_path), "/tmp/preservation-request.json"))
    # Large source directories exceed exec argv limits. bwrap's existing FD input
    # keeps the bounded mount list out of argv without a shell or a new runner.
    with (
        override_mounts(root, view, overrides) as mounts,
        tempfile.TemporaryFile() as arguments,
    ):
        command.extend(mounts)
        arguments.write(b"\0".join(os.fsencode(value) for value in command[1:]) + b"\0")
        arguments.flush()
        arguments.seek(0)
        outcome = run_bounded(
            root,
            [
                executable,
                "--args",
                str(arguments.fileno()),
                "--",
                sys.executable,
                "-m",
                __name__,
                "/tmp/preservation-request.json",
            ],
            pass_fds=(arguments.fileno(),),
            output_limit=_LIMIT,
        )
    (view / "stdout.log").write_text(outcome["stdout"])
    (view / "stderr.log").write_text(outcome["stderr"])
    if outcome["failure"] or outcome["exit_code"] != 0:
        raise ValueError(
            f"preservation {label} native capture failed; see {view / 'stderr.log'}"
        )
    if _digest(_read(Path(executable))) != launcher["sha256"]:
        raise ValueError("preservation sandbox launcher changed during capture")
    return _json(workspace / "out/preservation-result.json")


def scan_prospective_consumers(root, supplier, destination, spelling):
    """Return one supplier's view of the transaction census."""
    return scan_rename_transaction(root, [(supplier, destination, spelling)])[
        supplier, destination, spelling
    ]


def scan_rename_transaction(
    root,
    requests,
    *,
    destination_spellings=None,
    anchors=(),
    groups=None,
    coordinated=False,
):
    """Scan every claimed unit once for all target-qualified rename identities."""
    from harness.build.compiler import COMPILER_INPUTS
    from harness.common.inputs import InputBatch
    from harness.domain.cache import collect_manifest_inventory
    from harness.domain.claims import collect_manifest_source_addresses
    from harness.domain.manifests import load_target_manifests
    from harness.domain.mips import (
        framed_branch_return as frame,
        loop_leaf_return as leaf_exit,
        static_direct_transfers,
        switch_return_jumps,
    )
    from harness.domain.layout import parse_splat_text
    from harness.domain.psx import is_psx_exe, payload_for, validate_psx_header
    from harness.emi.catalog_verify import resolve_shipped_entry

    require_writer(root)
    scopes = tuple(sorted(set(requests)))
    if not scopes or any(
        type(address) is not int
        or not 0 <= address < 2**32
        or not re.fullmatch(r"[A-Za-z_]\w*", spelling)
        for _, address, spelling in scopes
    ):
        raise ValueError(
            "rename census requires a finite address and exact identifier spelling"
        )
    inventory = collect_manifest_inventory(root)
    paths, directories = inventory
    with ExitStack() as stack:
        watch = stack.enter_context(
            closing(
                PathWatch(
                    {root / name for name in paths},
                    directories={root / name for name in directories},
                )
            )
        )
        if collect_manifest_inventory(root) != inventory:
            raise ValueError(
                "foreign census manifest inventory changed during admission"
            )
        inputs = {}
        captured = {name: _observe(root, name, watch, inputs) for name in paths}
        manifests = load_target_manifests(root, read_manifest=captured.__getitem__)
        if any(supplier not in manifests for supplier, _, _ in scopes):
            raise ValueError("foreign census has no supplier manifest")
        for name in sorted(
            {
                *_CHECKER_INPUTS,
                *COMPILER_INPUTS,
                "tools/python/harness/domain/mips.py",
                "tools/python/harness/emi/catalog_verify.py",
                "tools/python/harness/match/status_programs.py",
            }
        ):
            _observe(root, name, watch, inputs)
        from harness.domain.symbols import (
            load_target_bindings,
            map_path,
            parse_map,
            resolve_address_symbol,
        )

        by_scope = {}
        maps = {}
        for supplier, destination, spelling in scopes:
            if supplier not in maps:
                map_name = map_path(root, supplier).relative_to(root).as_posix()
                map_text = _observe(root, map_name, watch, inputs)
                if map_text is None:
                    raise ValueError("foreign census has no supplier map")
                maps[supplier] = parse_map(map_text.decode(), source=map_name)
            rows = maps[supplier]
            if not any(
                row.address == destination and row.name == spelling for row in rows
            ):
                raise ValueError(
                    "foreign census supplier and spelling do not match the reviewed map"
                )
            aliases = {spelling}
            for prefix in ("func_", "D_", "DAT_"):
                aliases.update(
                    (f"{prefix}{destination:08X}", f"{prefix}{destination:08x}")
                )
            aliases.update(row.name for row in rows if row.address == destination)
            by_scope[supplier, destination, spelling] = aliases
        destinations = {address for _, address, _ in scopes}
        requested = {name for _, _, name in scopes}
        local_bindings = {}
        bound_names = {}
        occupied = {}
        aliases_by_address = {address: set() for address in destinations}
        for manifest in manifests.values():
            bindings = load_target_bindings(
                root,
                manifest,
                read_file=lambda path: _observe(
                    root, path.relative_to(root).as_posix(), watch, inputs
                ),
            )
            # Do not retain a copy of every shared/SDK map for every image.
            owner = manifest.id.value
            path = map_path(root, owner).relative_to(root).as_posix()
            if owner not in maps:
                raw = _observe(root, path, watch, inputs)
                maps[owner] = parse_map(raw.decode(), source=path) if raw else []
            bound_names[owner] = {
                row.name: row.address
                for row in maps[owner]
                if bindings.get(row.name) == row.address
            }
            occupied[owner] = destinations.intersection(bindings.values())
            for spelling, address in bindings.items():
                if spelling in requested:
                    local_bindings[manifest.id.value, spelling] = address
                if address in aliases_by_address:
                    aliases_by_address[address].add(spelling)
        supplier_names = {scope: set(names) for scope, names in by_scope.items()}
        destination_spellings = destination_spellings or {}
        from harness.domain.psx import scratchpad_word

        for scope, aliases in by_scope.items():
            if not scratchpad_word(scope[1]):
                aliases.update(aliases_by_address[scope[1]])
        # Destination names are searched, but are not aliases of the old binding.
        new_names = set().union(*destination_spellings.values())
        spellings = new_names.union(*by_scope.values())
        owners = {}
        for owner, manifest in sorted(manifests.items()):
            for source in manifest.sources + manifest.support_sources:
                if source in owners:
                    raise ValueError(
                        f"foreign census encountered ambiguous source ownership: {source}"
                    )
                owners[source] = owner
        from harness.familiars.calls import (
            region_claimed,
            retained_bin_return,
            retained_function_exports,
            unmapped_assembly_pair,
            mapped_assembly_call,
            unresolved_transfer_blockers,
            independent_functions,
            peer_bin_entry,
            executable_imports,
            isolated_weak_export,
            retained_loader_call,
            retained_numeric_call,
            has_local_prototype,
            support_call_owner,
            local_function_use,
            tagged_local_calls,
        )

        local_functions = {}
        data_peer_functions = {}
        retained_exports = {}
        executable_calls = []
        executable_sites = {}
        imports = {}
        collateral_names = (
            set().union(*(by_scope[k] - supplier_names[k] for k in scopes))
            - requested
            - new_names
        )
        internal_jumps = {}
        original_sites = {address: {} for address in destinations}
        local_bin_sites = {address: {} for address in destinations}
        binary_data = {}
        from harness.match.storage import capture_data_binding, is_external_field

        external_widths = {}
        data_scopes = set()
        from harness.match.members import resident_scalar

        def read_field(path):
            return _observe(root, path, watch, inputs)

        isolated_fields = all(
            name == f"D_{address:08X}"
            and resident_scalar(manifests[target], address, read_field)
            for target, address, name in scopes
        )
        retained_scopes = set()
        confirmed_anchors = set()
        unresolved_sites = {address: {} for address in destinations}
        for owner, manifest in sorted(manifests.items()):
            layout_text = _observe(root, manifest.splat, watch, inputs)
            binary = _observe(root, manifest.binary, watch, inputs)
            if layout_text is None or binary is None:
                raise ValueError(
                    f"foreign census lacks original payload or layout for {owner}"
                )
            if is_psx_exe(binary):
                validate_psx_header(
                    binary, manifest.load_address, binary_name=manifest.binary
                )
            payload = payload_for(
                binary, manifest.load_address, binary_name=manifest.binary
            )
            if (
                normalize_target_id(manifest.disc_id).value != owner
                or manifest.kind != manifest.id.kind
            ):
                raise ValueError(f"foreign census target identity differs: {owner}")
            normalized = binary[payload.binary_offset :]
            if manifest.kind == "emi":
                shipped = resolve_shipped_entry(
                    root,
                    manifest.disc_id,
                    read_input=lambda name: _observe(root, name, watch, inputs),
                )
                if (
                    shipped["load_address"] != manifest.load_address
                    or shipped["size"] != len(normalized)
                    or shipped["sha256"] != _digest(normalized)
                ):
                    raise ValueError(
                        f"foreign census normalized image differs from its shipped EMI entry: {owner}"
                    )
            else:
                shipped_name = f"out/extracted/{manifest.disc_id}"
                shipped = _observe(root, shipped_name, watch, inputs)
                if shipped is None or not is_psx_exe(shipped):
                    raise ValueError(
                        f"foreign census lacks shipped executable header: {owner}"
                    )
                validate_psx_header(
                    shipped, manifest.load_address, binary_name=shipped_name
                )
                if (
                    shipped[
                        payload_for(
                            shipped, manifest.load_address, binary_name=shipped_name
                        ).binary_offset :
                    ]
                    != normalized
                ):
                    raise ValueError(
                        f"foreign census normalized image differs from its shipped executable: {owner}"
                    )
            layout = parse_splat_text(
                layout_text.decode(), manifest.load_address, origin=manifest.splat
            )
            for scope in scopes:
                if scope[0] == owner:
                    span = layout.find_containing_boundary(scope[1])
                    if (
                        span
                        and span.kind == "bin"
                        and resident_scalar(manifest, scope[1], read_field)
                        or (
                            span is None
                            and is_external_field(manifest, scope[1], read_field)
                        )
                    ):
                        field = capture_data_binding(
                            root,
                            manifest,
                            scope[1],
                            scope[2],
                            lambda name: _observe(root, name, watch, inputs),
                        )
                        if isolated_fields:
                            by_scope[scope] = supplier_names[scope]
                        if field["kind"] == "resident-scalar":
                            external_widths[scope] = field["size"]
                        data_scopes.add(scope)
                    elif span is not None and not span.is_function:
                        data_scopes.add(scope)
                    elif (
                        span is not None
                        and span.kind == "asm"
                        and span.virtual_start == scope[1]
                        and span.name == scope[2]
                        and scope not in anchors
                    ):
                        retained_scopes.add(scope)
            for anchor in anchors:
                if anchor[0] != owner:
                    continue
                _, address, spelling = anchor
                if any(
                    row.supplier_address == address for row in manifest.game_residency
                ) or any(
                    call.target_address == address
                    for companion in manifest.companions
                    for call in companion.static_calls
                ):
                    raise ValueError(
                        f"read-only anchor has a conflicting cross-image transfer at {owner}@0x{address:08X}"
                    )
                boundary = layout.find_boundary_at(address)
                if (
                    boundary is None
                    or not boundary.is_function
                    or boundary.name != spelling
                    or boundary.virtual_end is None
                    or not manifest.load_address
                    <= address
                    < boundary.virtual_end
                    <= payload.payload_end
                    or not any(
                        row.name == spelling
                        and row.address == address
                        and not row.is_alias
                        for row in maps[owner]
                    )
                ):
                    raise ValueError(
                        f"read-only anchor has no reviewed function identity: {owner}@0x{address:08X} {spelling}"
                    )
                confirmed_anchors.add(anchor)
            bindings = bound_names.pop(owner)
            for address in destinations.intersection(bindings.values()):
                name = f"D_{address:08X}"
                if bindings.get(name) != address or [
                    row.name for row in maps[owner] if row.address == address
                ] != [name]:
                    continue
                boundary = layout.find_containing_boundary(address)
                if (
                    not boundary
                    or boundary.kind != "bin"
                    or not boundary.virtual_end
                    or boundary.virtual_end > payload.payload_end
                ):
                    continue
                start = address - manifest.load_address
                if (
                    manifest.kind == "emi"
                    and boundary.name == "header"
                    and address + 4 == boundary.virtual_end
                    and normalized[start : start + 4] == b"%2d\0"
                ):
                    binary_data[owner, address] = "format"
                elif (
                    manifest.kind == "executable"
                    and boundary.name == "post_work_lookup"
                ):
                    binary_data[owner, address] = "export"
            local_functions[owner] = {}
            data_peer_functions[owner] = {}
            if bindings.keys() & spellings:
                local_functions[owner] = independent_functions(
                    manifest, layout, payload, maps[owner], bindings
                )
                data_peer_functions[owner] = independent_functions(
                    manifest, layout, payload, maps[owner], bindings, raw_entries=True
                )
            if manifest.kind == "executable":
                imports.update(
                    executable_imports(
                        manifest,
                        maps[owner],
                        bindings,
                        collateral_names
                        & bindings.keys() - local_functions[owner].keys(),
                        lambda path: _observe(root, path, watch, inputs),
                    )
                )
            functions = {addr: name for name, addr in local_functions[owner].items()}
            external = {r.supplier_address for r in manifest.game_residency}
            external.update(
                c.target_address
                for group in manifest.companions
                for c in group.static_calls
            )
            classified = set()
            local = {address for target, address, _ in scopes if target == owner}
            # Unrelated C and data edits leave retained ASM-to-ASM calls local.
            retained_unchanged = not any(s[0] == owner for s in retained_scopes)
            claims = None

            @lru_cache(maxsize=1)
            def authored_claims():
                return {
                    address: path.relative_to(root).as_posix()
                    for path, address in collect_manifest_source_addresses(
                        root,
                        manifest,
                        read_source=lambda path: _observe(
                            root, path.relative_to(root).as_posix(), watch, inputs
                        ).decode(),
                    )
                }

            # A local map and absolute weak export may name a retained
            # function whose Splat boundary still carries its raw address.
            exports = retained_exports[owner] = {}
            if not local and manifest.kind == "emi":
                if addresses := occupied[owner] - external:
                    exports = retained_exports[owner] = retained_function_exports(
                        manifest,
                        layout,
                        payload,
                        addresses,
                        maps[owner],
                        bindings,
                        requested | new_names,
                        lambda path: _observe(root, path, watch, inputs),
                    )
            for boundary in layout.boundaries:
                if not boundary.is_function:
                    continue
                if not (
                    boundary.virtual_end is not None
                    and manifest.load_address
                    <= boundary.virtual_start
                    < boundary.virtual_end
                    <= payload.payload_end
                    and not (boundary.virtual_start | boundary.virtual_end) & 3
                ):
                    raise ValueError(
                        f"foreign census cannot verify an incomplete original function range in {owner}"
                    )
                first = (
                    payload.binary_offset
                    + boundary.virtual_start
                    - payload.load_address
                )
                last = (
                    payload.binary_offset + boundary.virtual_end - payload.load_address
                )
                transfers = static_direct_transfers(
                    binary[first:last], boundary.virtual_start
                )
                if (
                    manifest.kind == "executable"
                    and boundary.virtual_start in functions
                ):
                    calls = [
                        (functions.get(a), a)
                        for _, a, kind in transfers
                        if kind == "jal"
                    ]
                    if any(
                        a in destinations or name in collateral_names
                        for name, a in calls
                    ):
                        executable_calls.append((owner, boundary.virtual_start, calls))
                        for pc, callee, kind in transfers:
                            if (
                                kind == "jal"
                                and functions.get(callee) in collateral_names
                                and boundary.kind == "c"
                                and boundary.source
                            ):
                                executable_sites.setdefault((owner, callee), []).append(
                                    {
                                        "source": boundary.source,
                                        "function": boundary.virtual_start,
                                        "site": pc,
                                        "kind": kind,
                                    }
                                )
                for pc, target, kind in transfers:
                    if target not in destinations:
                        continue
                    classified.add(pc)
                    site = {
                        "function": boundary.virtual_start,
                        "site": pc,
                        "kind": kind,
                        "source": boundary.source,
                    }
                    # C callers also require native callsite proof below.
                    raw = f"func_{target:08X}"
                    local_name = exports[target][0] if target in exports else raw
                    peer = (
                        layout.find_boundary_at(target)
                        if (
                            not local
                            or (
                                retained_unchanged
                                and boundary.kind == "asm"
                                and boundary.name not in requested | new_names
                                and target not in local
                                and boundary.virtual_start not in local
                            )
                        )
                        and manifest.kind == "emi"
                        and kind == "jal"
                        and boundary.kind in {"asm", "c"}
                        and (
                            boundary.virtual_start in functions
                            or (
                                boundary.kind == "asm"
                                and boundary.function_address == boundary.virtual_start
                                and data_peer_functions[owner].get(boundary.name)
                                == boundary.virtual_start
                                and boundary.name not in requested | new_names
                            )
                        )
                        and raw not in new_names
                        and (
                            raw not in requested
                            or (
                                not local
                                and target not in external
                                and target not in exports
                                and raw != boundary.name
                            )
                        )
                        and (
                            target in exports
                            or data_peer_functions[owner].get(raw) == target
                        )
                        else None
                    )
                    if (owner, target, raw) in retained_scopes and mapped_assembly_call(
                        manifest,
                        boundary,
                        kind,
                        target,
                        data_peer_functions[owner],
                        requested | new_names,
                    ):
                        peer = layout.find_boundary_at(target)
                    if (
                        peer is None
                        and not local
                        and manifest.kind == "emi"
                        and kind == "jal"
                        and boundary.kind == "asm"
                        and raw in requested
                        and raw not in new_names
                        and target not in exports
                        and raw not in bindings
                        and boundary.name not in requested | new_names
                    ):
                        peer = unmapped_assembly_pair(
                            layout,
                            payload,
                            normalized,
                            boundary,
                            target,
                            authored_claims(),
                            external,
                            maps[owner],
                            bindings,
                        )
                    numeric_asm = (
                        not local
                        and target not in occupied[owner] | external
                        and not any(row.address == target for row in maps[owner])
                        and kind == "jal"
                        and boundary.kind == "asm"
                        and boundary.source is None
                    )
                    unmapped = (
                        numeric_asm
                        and manifest.kind == "emi"
                        and target not in bindings.values()
                        and not payload.load_address <= target < payload.payload_end
                    )
                    if (
                        peer is not None
                        or coordinated
                        or unmapped
                        or numeric_asm
                        or (
                            boundary.source is None
                            and (
                                target in local
                                or (
                                    target in external
                                    and kind == "jal"
                                    and boundary.kind in {"asm", "c"}
                                )
                                or (
                                    target in functions
                                    and boundary.kind == "c"
                                    and kind == "jal"
                                )
                            )
                        )
                    ):
                        if claims is None:
                            claims = authored_claims()
                        if boundary.kind == "c":
                            if boundary.source is None:
                                site["source"] = claims.get(boundary.virtual_start)
                            if site["source"] != claims.get(boundary.virtual_start):
                                peer = None
                        elif (
                            boundary.kind == "asm"
                            and boundary.source is None
                            and (
                                boundary.function_address == boundary.virtual_start
                                or peer is not None
                                or coordinated
                                or (numeric_asm or target in external)
                                and kind == "jal"
                                and bindings.get(boundary.name)
                                == boundary.virtual_start
                                or (
                                    kind == "jal"
                                    and target in local
                                    and local_functions[owner].get(boundary.name)
                                    == boundary.virtual_start
                                    and boundary.name not in requested | new_names
                                )
                            )
                            and not any(
                                boundary.virtual_start <= a < boundary.virtual_end
                                for a in claims
                            )
                            and all(
                                name.endswith(".c")
                                for name in manifest.sources + manifest.support_sources
                            )
                        ):
                            site["retained_sha256"] = _digest(binary[first:last])
                            if unmapped:
                                site["unmapped_jal"] = target
                            if numeric_asm:
                                site["unresolved_supplier"] = True
                        if (
                            peer is not None
                            and peer.kind == "asm"
                            and peer.source is None
                            and peer.function_address == target
                            and (
                                "retained_sha256" in site
                                or boundary.kind == "c"
                                and site["source"]
                            )
                            and not any(target <= a < peer.virtual_end for a in claims)
                        ):
                            site["local_entry"] = local_name
                            site["entry_sha256"] = _digest(
                                normalized[peer.file_start : peer.file_end]
                            )
                    if (
                        kind == "j"
                        and boundary.virtual_start < target < boundary.virtual_end
                        and target not in occupied[owner]
                        and target not in external
                        and target not in local
                    ):
                        internal_jumps.setdefault(target, {}).setdefault(
                            owner, []
                        ).append(site)
                    else:
                        original_sites[target].setdefault(owner, []).append(site)
            switch_returns = {}
            for pc, target, kind in static_direct_transfers(
                normalized, manifest.load_address
            ):
                if target in destinations and pc not in classified:
                    # A word in an untouched EMI's BIN range cannot identify
                    # a caller. Its destination may still be a proven local
                    # entry in that same shipped image.
                    raw = f"func_{target:08X}"
                    region = layout.find_containing_boundary(pc)
                    entry = layout.find_boundary_at(target)
                    # A local JAL in a retained BIN identifies a site, not a
                    # caller function. Keep the entire unclaimed range pinned.
                    if (
                        target in local
                        and target not in external
                        and kind == "jal"
                        and region
                        and region.kind == "bin"
                        and region.source is None
                        and region.virtual_end is not None
                        and payload.load_address
                        <= region.virtual_start
                        <= pc
                        < pc + 8
                        <= region.virtual_end
                        <= payload.payload_end
                        and entry
                        and entry.kind == "c"
                        and entry.source
                        and entry.virtual_end is not None
                        and local_functions[owner].get(entry.name) == target
                        and (owner, target, entry.name) in destination_spellings
                        and all(
                            path.endswith(".c")
                            or (
                                path in manifest.support_sources
                                and path.endswith(".s")
                                and not any(
                                    name.encode() in _observe(root, path, watch, inputs)
                                    for name in requested | new_names
                                )
                            )
                            for path in manifest.sources + manifest.support_sources
                        )
                    ):
                        if claims is None:
                            claims = authored_claims()
                        if claims.get(target) == entry.source and not any(
                            region.virtual_start <= address < region.virtual_end
                            for address in claims
                        ):
                            original_sites[target].setdefault(owner, []).append(
                                {
                                    "bin_start": region.virtual_start,
                                    "site": pc,
                                    "kind": kind,
                                    "source": None,
                                    "retained_sha256": _digest(
                                        normalized[region.file_start : region.file_end]
                                    ),
                                    "entry_sha256": _digest(
                                        normalized[entry.file_start : entry.file_end]
                                    ),
                                }
                            )
                            continue
                    if (
                        not local
                        and kind == "jal"
                        and payload.load_address <= target < pc
                        and region
                        and region.kind == "bin"
                        and region.source is None
                        and region.file_start == 0
                        and region.file_end == len(normalized)
                        and not manifest.sources
                        and manifest.support_sources == (manifest.psyq_source,)
                        and target not in occupied[owner] | external
                        and all(row.address != target for row in maps[owner])
                        and not bindings.keys() & (requested | new_names)
                        and normalized[
                            target - manifest.load_address + 2 : target
                            - manifest.load_address
                            + 4
                        ]
                        == b"\xbd\x27"
                    ):
                        local_bin_sites[target].setdefault(owner, []).append(
                            {
                                "site": pc,
                                "kind": kind,
                                "local_entry": target,
                                "entry_sha256": _digest(
                                    normalized[
                                        target - manifest.load_address : pc
                                        - manifest.load_address
                                    ]
                                ),
                                "bin_sha256": shipped["sha256"],
                            }
                        )
                        continue
                    # An unrelated overlay may use the same address for
                    # an internal return. Require the complete shipped image.
                    if (
                        kind == "j"
                        and target not in local
                        and manifest.kind == "emi"
                        and region
                        and region.kind == "bin"
                        and region.source is None
                        and region.virtual_end is not None
                        and region.virtual_start <= target
                        and target + 8 <= region.virtual_end
                        and target not in occupied[owner] | external
                        and all(row.address != target for row in maps[owner])
                        and all(
                            (owner, bindings[name], name) in retained_scopes
                            and bindings[name] >= region.virtual_end
                            for name in bindings.keys() & (requested | new_names)
                        )
                    ):
                        exit_site = None
                        if (
                            not manifest.sources
                            and manifest.support_sources == (manifest.psyq_source,)
                            and region.file_start == 0
                            and region.file_end == len(normalized)
                        ):
                            if target not in switch_returns:
                                switch_returns[target] = switch_return_jumps(
                                    normalized, manifest.load_address, target
                                )
                            args = normalized, manifest.load_address, pc, target
                            exit_site = switch_returns[target].get(pc)
                            if not exit_site:
                                exit_site = frame(*args) or leaf_exit(*args)
                        elif all(
                            path.endswith(".c")
                            for path in manifest.sources + manifest.support_sources
                        ):
                            if claims is None:
                                claims = authored_claims()
                            exit_site = retained_bin_return(
                                normalized,
                                manifest.load_address,
                                pc,
                                target,
                                region,
                                layout,
                                claims,
                                external,
                                maps[owner],
                            )
                        if exit_site:
                            internal_jumps.setdefault(target, {}).setdefault(
                                owner, []
                            ).append({**exit_site, "bin_sha256": shipped["sha256"]})
                            continue
                    if (
                        not local
                        and manifest.kind == "emi"
                        and kind == "jal"
                        and region
                        and region.source is None
                        and region.virtual_end is not None
                        and manifest.load_address <= region.virtual_start <= pc
                        and pc + 4 <= region.virtual_end <= payload.payload_end
                        and entry
                        and peer_bin_entry(
                            region,
                            entry,
                            local_functions[owner],
                            data_peer_functions[owner],
                            requested,
                            new_names,
                            authored_claims,
                        )
                    ):
                        local_bin_sites[target].setdefault(owner, []).append(
                            {
                                "site": pc,
                                "kind": kind,
                                "local_entry": entry.name,
                                "entry_sha256": _digest(
                                    normalized[entry.file_start : entry.file_end]
                                ),
                                "bin_sha256": _digest(
                                    normalized[region.file_start : region.file_end]
                                ),
                            }
                        )
                        continue
                    if (
                        manifest.kind == "executable"
                        and not local
                        and kind == "jal"
                        and region
                        and target not in occupied[owner] | external
                        and not bindings.keys() & (requested | new_names)
                        and (
                            loader := retained_loader_call(
                                normalized,
                                manifest.load_address,
                                region,
                                bindings,
                                pc,
                                target,
                                layout.find_containing_boundary(target),
                            )
                        )
                        and not region_claimed(
                            region, authored_claims(), external, maps[owner]
                        )
                    ):
                        original_sites[target].setdefault(owner, []).append(loader)
                        continue
                    if (
                        manifest.kind == "executable"
                        and not local
                        and kind == "jal"
                        and target not in external
                        and binary_data.get((owner, target)) == "export"
                        and not bindings.keys() & (requested | new_names)
                        and region
                        and region.kind == "bin"
                        and region.source is None
                        and region.virtual_start <= pc < region.virtual_end
                    ):
                        if claims is None:
                            claims = authored_claims()
                        retained = _digest(
                            normalized[region.file_start : region.file_end]
                        )
                        if not any(
                            region.virtual_start <= a < region.virtual_end
                            for a in claims
                        ):
                            original_sites[target].setdefault(owner, []).append(
                                {
                                    "site": pc,
                                    "kind": kind,
                                    "bin_start": region.virtual_start,
                                    "source": None,
                                    "retained_sha256": retained,
                                    "unresolved_supplier": True,
                                }
                            )
                            continue
                    # A direct JAL in a fully retained bin region names no
                    # caller and carries no spelling. Pin the region digest so
                    # the transfer is accounted for without authoring it; the
                    # claims guard keeps partially authored ranges out.
                    if (
                        kind == "jal"
                        and region
                        and region.kind in {"bin", "textbin"}
                        and not region.source
                        and region.virtual_end
                    ):
                        if claims is None:
                            claims = authored_claims()
                        if not any(
                            region.virtual_start <= a < region.virtual_end
                            for a in claims
                        ):
                            original_sites[target].setdefault(owner, []).append(
                                dict(
                                    function=region.virtual_start,
                                    site=pc,
                                    kind=kind,
                                    source=None,
                                    retained_sha256=_digest(
                                        normalized[region.file_start : region.file_end]
                                    ),
                                )
                            )
                            continue
                    unresolved_sites[target].setdefault(owner, []).append(pc)
        # Compiling source cannot classify an original transfer outside every
        # reviewed range. Keep diagnostic scans and read-only anchors complete.
        for scope in scopes:
            if scope not in destination_spellings or scope in confirmed_anchors:
                continue
            owner_sites = unresolved_sites[scope[1]]
            if owner_sites:
                watch.validate()
                owner, site, reason = next(unresolved_transfer_blockers(owner_sites))
                raise ValueError(
                    f"guarded rename closure unresolved: {owner} {site}: {reason} "
                    f"({scope[0]}@0x{scope[1]:08X} {scope[2]})"
                )
        with InputBatch(root) as batch:
            sampled = 0

            @lru_cache(maxsize=None)
            def sample(path):
                nonlocal sampled
                state, content = batch.read(path, max_bytes=_LIMIT, single_link=True)
                sampled += len(content) if content is not None else 0
                if sampled > _DISCOVERY_SAMPLE_LIMIT:
                    raise ValueError("foreign census input sampling exceeded its bound")
                return state, content

            expected = {}
            _affected_targets(
                root,
                manifests,
                set(),
                set(),
                watch,
                inputs,
                {},
                sample,
                prepare=expected,
            )
            if expected.keys() != owners.keys():
                raise ValueError(
                    "foreign census did not cover the complete source inventory"
                )
        # Capture the adjacent call names too, so the support helper cannot
        # qualify on a disabled or expanded-away call to a companion routine.
        for _, _, calls in executable_calls:
            spellings.update(name for name, _ in calls if name)
        launcher, launcher_watch = _sandbox(root, stack)
        directory = Path(
            tempfile.mkdtemp(prefix="naming-foreign-census-", dir=root / "out")
        )
        _, programs, inspection = _inspect_phase(
            root,
            expected,
            {},
            directory,
            launcher,
            "census",
            watch,
            inputs,
            census_spellings=sorted(spellings),
            census_addresses=sorted(destinations),
        )
        units = inspection["units"]
        from harness.familiars.calls import unchanged_hook_claims
        from harness.match.members import resolve_data_peers
        from harness.match.members import local_handler_pointer
        from harness.match.storage import (
            local_alias_claim,
            local_caller_claims,
            collateral_spellings,
            format_alias,
        )

        def read_peer(path):
            return _observe(root, path, watch, inputs)

        table_cache = {}
        local_aliases = {}
        local_data = resolve_data_peers(
            root,
            manifests,
            data_scopes,
            groups or {},
            destination_spellings,
            external_widths,
            units,
            owners,
            local_bindings,
            read_peer,
        )
        _verify_manifest_inventory(root, inventory)
        launcher_watch.validate()
        watch.validate()
        mentions = (
            "mentions",
            "expanded_mentions",
            "assembly_mentions",
            "dependency_mentions",
        )

        # A map name discovered only through a different image is not a
        # supplier alias when that image binds it to its own reviewed function.
        # Keep all supplier spellings, raw references and destinations visible.
        independent = {scope: {} for scope in scopes}
        separate_calls = {scope: {} for scope in scopes}
        for scope in data_scopes:
            supplier, address, _ = scope
            for owner, sites in original_sites[address].items():
                if owner == supplier:
                    continue
                for name, entry in data_peer_functions[owner].items():
                    if (
                        entry == address
                        and name not in requested
                        and name not in destination_spellings.get(scope, ())
                    ):
                        independent[scope].setdefault(owner, {})[name] = entry
                        separate_calls[scope][owner] = sites
        function_scopes = by_scope.keys() - data_scopes
        edited_names = {}
        for edited in scopes:
            if edited not in confirmed_anchors:
                edited_names.setdefault(edited[0], set()).add(edited[2])
                edited_names[edited[0]].update(destination_spellings.get(edited, ()))
        for scope in function_scopes:
            supplier, address, _ = scope
            for owner, sites in original_sites[address].items():
                if (
                    owner not in edited_names
                    and manifests[owner].kind == manifests[supplier].kind == "emi"
                    and scope[2] == f"func_{address:08X}"
                    and data_peer_functions[owner].get(scope[2]) == address
                    and sites
                    and all(s["source"] and s["kind"] == "jal" for s in sites)
                    and all(
                        tagged_local_calls(
                            units[src], scope[2], address, src, sites, read_peer
                        )
                        for src in {s["source"] for s in sites}
                    )
                ):
                    independent[scope].setdefault(owner, {})[scope[2]] = address
                    separate_calls[scope][owner] = sites
                if (
                    address not in retained_exports[owner]
                    and (
                        f"func_{address:08X}" not in requested
                        or scope in retained_scopes
                    )
                    and sites
                    and all(
                        "local_entry" in site and "retained_sha256" in site
                        for site in sites
                    )
                ):
                    separate_calls[scope][owner] = sites
            # Distinct local definitions may split, but no cross-call may follow them.
            for owner in (groups or {}).get(scope, ()):
                name = scope[2]
                entry = local_functions[owner].get(name)
                peer = (owner, entry, name)
                if (
                    owner != supplier
                    and entry is not None
                    and peer in function_scopes
                    and supplier in groups.get(peer, ())
                    and (
                        destination_spellings.get(scope)
                        == destination_spellings.get(peer)
                        or entry != address
                        and owner not in original_sites[address]
                    )
                ):
                    independent[scope].setdefault(owner, {})[name] = entry
            # Explicit anchors still need local_reference for each use.
            for owner, entry, name in confirmed_anchors:
                if (
                    owner != supplier
                    and entry != address
                    and name != scope[2]
                    and name in destination_spellings.get(scope, ())
                    and local_functions[owner].get(name) == entry
                ):
                    independent[scope].setdefault(owner, {})[name] = entry
            collateral = by_scope[scope] - supplier_names[scope]
            for owner, functions in local_functions.items():
                # A different image may already define the supplier spelling at
                # a distinct entry. Every occurrence still needs local_reference.
                entry = functions.get(scope[2])
                # Independently renamed retained entries also have their own
                # weak origin and complete boundary check in this transaction.
                if (
                    scope in retained_scopes
                    and owner != supplier
                    and entry is not None
                    and owner not in original_sites[address]
                    and (
                        (owner not in edited_names and entry != address)
                        or (owner, entry, scope[2]) in retained_scopes
                    )
                ):
                    independent[scope].setdefault(owner, {})[scope[2]] = entry
                for name in collateral & functions.keys():
                    if (
                        name in destination_spellings.get(scope, ())
                        and owner in edited_names
                        and (name in edited_names[owner] or functions[name] == address)
                    ):
                        continue
                    if owner == supplier and functions[name] == address:
                        continue
                    independent[scope].setdefault(owner, {})[name] = functions[name]
                    if functions[name] == address and owner in original_sites[address]:
                        separate_calls[scope][owner] = original_sites[address][owner]
        support = {scope: {} for scope in scopes}
        for source, unit in units.items():
            owner = owners[source]
            manifest = manifests[owner]
            if (
                manifest.kind != "executable"
                or source not in manifest.support_sources
                or not source.endswith(".c")
            ):
                continue
            for scope in function_scopes:
                if (
                    manifests[scope[0]].kind != "emi"
                    or owner in original_sites[scope[1]]
                ):
                    continue
                for name in (set(unit["mentions"]) & by_scope[scope]) - supplier_names[
                    scope
                ]:
                    if name in local_functions[
                        owner
                    ] or name in destination_spellings.get(scope, ()):
                        continue
                    proof = support_call_owner(
                        _observe(root, source, watch, inputs).decode(),
                        unit,
                        name,
                        scope[1],
                        maps[owner],
                        executable_calls,
                    )
                    if proof and proof["owner"] in separate_calls[scope]:
                        support[scope].setdefault(source, {})[name] = proof

        # An executable support helper may call a separately loaded executable.
        # Require its weak binding, local prototype and a unique original call
        # sequence before attributing even unused copies of that prototype.
        for (owner, name), (address, origin) in imports.items():
            manifest = manifests[owner]
            if not local_function_use(
                units[origin], name, address, origin, manifest, (), read_peer
            ):
                continue
            for source in manifest.support_sources:
                unit = units[source]
                if (
                    not source.endswith(".c")
                    or name not in unit["mentions"]
                    or (
                        name in unit["external_counts"]
                        and not has_local_prototype(unit, name, manifest, read_peer)
                    )
                ):
                    continue
                proof = support_call_owner(
                    read_peer(source).decode(),
                    unit,
                    name,
                    address,
                    maps[owner],
                    executable_calls,
                    leading_import=True,
                )
                if not proof or proof["owner"] == owner:
                    continue
                provider = proof["owner"]
                if local_functions[provider].get(name) != address:
                    continue
                if address in destinations:
                    sites = executable_sites.get((provider, address), ())
                    if owner in original_sites[address] or not any(
                        site["function"] == proof["caller"] for site in sites
                    ):
                        continue
                for scope in function_scopes:
                    if (
                        name not in by_scope[scope] - supplier_names[scope]
                        or owner in edited_names
                        or proof["owner"] in edited_names
                        or owner in original_sites[scope[1]]
                        or manifests[scope[0]].kind != "emi"
                    ):
                        continue
                    evidence = {**proof, "origin": origin, "importer": owner}
                    support[scope].setdefault(source, {})[name] = evidence
                    support[scope].setdefault(origin, {})[name] = evidence
                    for path, other in units.items():
                        if (
                            path.endswith(".c")
                            and name in other["external_counts"]
                            and name not in other["mentions"]
                            and name not in other["assembly_mentions"]
                            and name not in other["unattributed_expansion"]
                            and name not in other["dependency_mentions"]
                            and has_local_prototype(other, name, manifest, read_peer)
                        ):
                            support[scope].setdefault(path, {})[name] = evidence

        @lru_cache(maxsize=None)
        def local_reference(source, name, address):
            owner = owners[source]
            return local_function_use(
                units[source],
                name,
                address,
                source,
                manifests[owner],
                original_sites.get(address, {}).get(
                    owner, executable_sites.get((owner, address), ())
                ),
                lambda path: _observe(root, path, watch, inputs),
            )

        @lru_cache(maxsize=None)
        def hook_pointer(owner, source, name, address):
            return local_handler_pointer(
                root, manifests[owner], source, units[source], name, address, read_peer
            )

        def matches(name, scope, aliases, source):
            owner = owners[source]
            if owner != scope[0] and scope in data_scopes and scratchpad_word(scope[1]):
                return False
            if isolated_fields and owner != scope[0]:
                # The paired census must prove that every other unit is unchanged.
                return False
            # Both edits must independently prove their own retained boundary,
            # hook publisher and linked pointer in the combined views.
            if (
                owner != scope[0]
                and name == scope[2]
                and scope in retained_scopes
                and (owner, scope[1], name) in retained_scopes
                and owner not in original_sites[scope[1]]
                and data_peer_functions[owner].get(name) == scope[1]
                and hook_pointer(owner, source, name, scope[1])
            ):
                return False
            address = independent[scope].get(owner, {}).get(name)
            if (
                address == scope[1]
                and owner in separate_calls[scope]
                and tagged_local_calls(
                    units[source],
                    name,
                    address,
                    source,
                    separate_calls[scope][owner],
                    read_peer,
                )
            ):
                return False
            if (
                owner in local_bin_sites[scope[1]]
                and name == f"func_{scope[1]:08X}"
                and name in units[source]["external_counts"]
                and name not in units[source]["assembly_mentions"]
                and name not in units[source]["mentions"]
                and local_reference(source, name, scope[1])
            ):
                return False
            if (
                scope not in data_scopes
                and address is not None
                and local_reference(source, name, address)
            ) or name in support[scope].get(source, {}):
                return False
            # A proven definition in an independently loaded image is not an alias
            # of the row being edited. Keep all other spellings in that unit visible.
            if (
                owner != scope[0]
                and (owner, scope[1], name) in confirmed_anchors
                and name != scope[2]
            ):
                return False
            return (
                name in aliases
                or resolve_address_symbol(
                    "D_" + name[4:] if name.startswith("DAT_") else name
                )
                == scope[1]
            )

        # Pair all units using each spelling that needs native proof.
        for scope, labels in by_scope.items():
            # Anchors participate in discovery without a supplier edit.
            if scope in confirmed_anchors:
                continue
            supplier, destination, spelling = scope
            if scope in data_scopes:
                candidates = labels - {spelling}
            else:
                raw_function = f"func_{destination:08X}"
                collateral = collateral_spellings(
                    scope,
                    labels,
                    supplier_names[scope],
                    requested,
                    destination_spellings.get(scope, ()),
                    maps[supplier],
                    new_names,
                    independent[scope] if scope in retained_scopes else {},
                )
                candidates = {
                    name
                    for source, unit in units.items()
                    for name in collateral.intersection(
                        chain(unit["mentions"], unit["expanded_mentions"])
                    )
                    if owners[source] != supplier
                    or (
                        name in independent[scope].get(supplier, {})
                        or name in unit.get("expanded_tables", ())
                    )
                    and name not in edited_names.get(supplier, ())
                    if matches(name, scope, labels, source)
                }
            claims = {}
            if scope in retained_scopes:
                claims = unchanged_hook_claims(
                    units,
                    owners,
                    spelling,
                    destination,
                    edited_names,
                    original_sites[destination],
                    data_peer_functions,
                    hook_pointer,
                )
            if scope in function_scopes:
                for owner, sites in original_sites[destination].items():
                    authored = [site for site in sites if site["source"]]
                    if (
                        authored
                        and owner not in edited_names
                        and raw_function in candidates
                    ):
                        source = authored[0]["source"]
                        if owners.get(source) == owner and (
                            numeric := retained_numeric_call(
                                scope, owner, sites, units[source], read_peer
                            )
                        ):
                            claims.setdefault(source, {})[raw_function] = numeric
                            continue
                    if not authored or any(
                        not site.get("local_entry")
                        or (not site["source"] and "retained_sha256" not in site)
                        for site in sites
                    ):
                        continue
                    entry = authored[0]["local_entry"]
                    if (
                        any(row["local_entry"] != entry for row in sites)
                        or any(owners.get(row["source"]) != owner for row in authored)
                        or (raw_function in requested and scope not in retained_scopes)
                    ):
                        continue
                    verified = local_caller_claims(
                        root,
                        manifests[owner],
                        units,
                        authored,
                        entry,
                        destination,
                        read_peer,
                        data_peer_functions[owner],
                        retained_exports[owner].get(destination),
                        owners,
                    )
                    if verified:
                        for path, proof in verified.items():
                            claims.setdefault(path, {})[entry] = proof
                        separate_calls[scope][owner] = sites
            if not candidates:
                if claims:
                    local_aliases[scope] = claims
                continue
            for source, unit in units.items():
                owner = owners[source]
                for name in candidates.intersection(
                    chain(unit["mentions"], unit["expanded_mentions"])
                ):
                    if owner == supplier:
                        if name in edited_names.get(owner, ()):
                            continue
                        if scope in data_scopes:
                            if local_functions[owner].get(name) in (None, destination):
                                continue
                        elif name not in independent[scope].get(
                            owner, {}
                        ) and name not in unit.get("expanded_tables", ()):
                            continue
                    claim = local_alias_claim(
                        root,
                        manifests[owner],
                        source,
                        unit,
                        name,
                        destination,
                        read_peer,
                        functions=data_peer_functions[owner],
                        table_cache=table_cache,
                        require_storage=scope not in data_scopes,
                        external_width=external_widths.get(scope),
                    )
                    if (
                        not claim
                        and scope in retained_scopes
                        and owner not in edited_names
                        and name not in requested | new_names
                        and name not in unit["dependency_mentions"]
                    ):
                        from harness.match.members import peer_object_reference

                        claim = peer_object_reference(
                            root,
                            manifests[owner],
                            source,
                            unit,
                            name,
                            destination,
                            read_peer,
                            manifests,
                            table_cache,
                        )
                    if (
                        claim
                        and scope in data_scopes
                        and owner == supplier
                        and claim["kind"] != "function"
                    ):
                        continue
                    if (
                        not claim
                        and scope in function_scopes
                        and owner not in edited_names
                        and (
                            owner not in original_sites[destination]
                            or (
                                name == f"D_{destination:08X}"
                                and binary_data.get((owner, destination)) == "export"
                                and all(
                                    site.get("unresolved_supplier")
                                    for site in original_sites[destination][owner]
                                )
                            )
                        )
                        and name in collateral
                        and name not in new_names
                        and name not in requested
                    ):
                        binary = (
                            binary_data.get((owner, destination))
                            if name == f"D_{destination:08X}"
                            else None
                        )
                        if binary == "format":
                            claim = format_alias(
                                root,
                                manifests[owner],
                                unit,
                                source,
                                name,
                                destination,
                                read_peer,
                            )
                            if claim:
                                claims.setdefault(source, {})[name] = {
                                    "owner": owner,
                                    **claim,
                                }
                            continue
                        export = isolated_weak_export(
                            manifests[owner],
                            maps[owner],
                            units,
                            source,
                            name,
                            destinations,
                            read_peer,
                            binary_address=destination if binary == "export" else None,
                        )
                        if export:
                            claims.setdefault(source, {})[name] = {
                                "owner": owner,
                                **export,
                            }
                            continue
                    if claim and scope not in data_scopes:
                        if (
                            claim["kind"] != "data"
                            and not claim.get("rodata")
                            and not (claim["kind"] == "export" and claim.get("storage"))
                            and not claim.get("pointer_header")
                            and not claim.get("unused_header")
                            and not claim.get("unused_table")
                            and "declared_consumer" not in claim
                            and not claim.get("unlifted_binding")
                            and local_functions[owner].get(name) != claim["address"]
                            and not (
                                claim["kind"] == "pointer"
                                and "slot" in claim
                                and owner not in edited_names
                                and name == f"func_{destination:08X}"
                                and data_peer_functions[owner].get(name) == destination
                            )
                        ):
                            continue
                    if claim:
                        claims.setdefault(source, {})[name] = {"owner": owner, **claim}
            local_aliases[scope] = claims

        watch.validate()
        local_units = {}
        if isolated_fields:
            for source, unit in units.items():
                local_units.setdefault(owners[source], {})[source] = unit
        return {
            scope: {
                "units": {
                    source: {
                        **row,
                        "target": owners[source],
                        **{
                            key: sorted(
                                name
                                for name in row[key]
                                if matches(name, scope, aliases, source)
                            )
                            for key in mentions
                        },
                    }
                    for source, row in (
                        local_units.get(scope[0], {}) if isolated_fields else units
                    ).items()
                    if any(
                        matches(name, scope, aliases, source)
                        for key in mentions
                        for name in row[key]
                    )
                },
                "independent_functions": independent[scope],
                "independent_calls": separate_calls[scope],
                "local_bin_sites": local_bin_sites[scope[1]],
                "support_calls": support[scope],
                "internal_jumps": internal_jumps.get(scope[1], {}),
                "original_sites": {
                    owner: sites
                    for owner, sites in original_sites[scope[1]].items()
                    if owner != scope[0]
                    and owner not in separate_calls[scope]
                    and not any(
                        anchor[0] == owner
                        and anchor[1] == scope[1]
                        and anchor[2] in destination_spellings.get(scope, ())
                        for anchor in confirmed_anchors
                    )
                },
                "retained_label": scope in retained_scopes,
                "read_only_anchors": sorted(confirmed_anchors),
                "unresolved_sites": unresolved_sites[scope[1]],
                "owned_sites": original_sites[scope[1]].get(scope[0], []),
                "local_data": local_data.get(scope, {}),
                "isolated_fields": isolated_fields,
                "local_aliases": local_aliases.get(scope, {}),
                "scope": scope,
                "spellings": sorted(aliases),
                "destination_mentions": {
                    source: {"target": owners[source], "spellings": sorted(seen)}
                    for source, row in units.items()
                    if (
                        seen := set(destination_spellings.get(scope, ())).intersection(
                            name for key in mentions for name in row[key]
                        )
                    )
                },
                "inputs": inputs,
                "programs": programs,
                "inspection": inspection,
                "inventory": (tuple(paths), tuple(directories)),
                "evidence_directory": directory.relative_to(root).as_posix(),
            }
            for scope, aliases in by_scope.items()
        }


def discover_prospective_headers(
    root, before, after, *, data_spellings=(), inspection=None
):
    """Find complete header-dependent targets against checkout PRE and combined POST."""
    require_writer(root)
    if before.keys() != after.keys():
        raise ValueError("prospective discovery requires paired input paths")
    files = {name: _path(root, name) for name in before}
    if any(path.relative_to(root).as_posix() != name for name, path in files.items()):
        raise ValueError(
            "prospective discovery paths must be canonical repository-relative names"
        )
    headers = {
        path
        for name, path in files.items()
        if path.suffix == ".h" and before[name] != after[name]
    }
    if not headers and not data_spellings:
        raise ValueError(
            "prospective discovery requires a changed header or data spelling"
        )
    with ExitStack() as stack:
        watch = stack.enter_context(closing(PathWatch(set(files.values()))))
        if any(
            (_read(path) if path.exists() else None) != before[name]
            for name, path in files.items()
        ):
            raise ValueError("prospective header discovery PRE changed")
        launcher, launcher_watch = _sandbox(root, stack)
        directory = Path(
            tempfile.mkdtemp(prefix="naming-prospective-headers-", dir=root / "out")
        )
        inputs, phases, _, inventory, assembly, programs, census = (
            _discover_header_views(
                root,
                {},
                after,
                headers,
                None,
                stack,
                directory,
                launcher,
                census_spellings=tuple(sorted(set(data_spellings))),
                previous=inspection,
            )
        )
        _verify_manifest_inventory(root, inventory)
        launcher_watch.validate()
        watch.validate()
        return {
            "headers": sorted(path.relative_to(root).as_posix() for path in headers),
            "inputs": inputs,
            "phases": phases,
            "assembly": assembly,
            "programs": programs,
            "census": census,
            "inventory": tuple(map(tuple, inventory)),
            "evidence_directory": directory.relative_to(root).as_posix(),
        }


def preprocess_prospective_sources(root, sources, *, overrides=None):
    """Run configured preprocessing in the same read-only view as native proof."""
    require_writer(root)
    with ExitStack() as stack:
        launcher, watch = _sandbox(root, stack)
        directory = Path(
            tempfile.mkdtemp(prefix="naming-prospective-", dir=root / "out")
        )
        result = _namespace(
            root,
            directory,
            overrides or {},
            {"preprocess_sources": sorted(sources)},
            "preprocess",
            launcher,
        )
        watch.validate()
    if result["expanded"].keys() != set(sources):
        raise ValueError("configured preprocessing did not cover the selected sources")
    return result


def verify_prospective_view(
    root,
    target,
    selectors,
    before,
    after,
    *,
    callsites=None,
    authored_sources=None,
    preprocessing=None,
    symbol_renames=(),
    moves=None,
    header_discovery=None,
    support_sources=(),
    data_rows=(),
    data_census=False,
    peer_imports=None,
    declaration_only=(),
    retained_tables=(),
    weak_origins=(),
    compiler_limit=None,
):
    """Compare an unchanged checkout and an isolated planned target view.

    The rename owner holds the lease and supplies the complete affected roster.
    Existing historical receipt admission remains separate.
    """
    require_writer(root)
    if not before or before.keys() != after.keys():
        raise ValueError(
            "prospective preservation requires complete paired checkout inputs"
        )
    selectors = _selectors(
        selectors,
        target,
        allow_empty=bool(support_sources or header_discovery or data_rows),
    )
    # Proposed-identity members without a reviewed splat boundary carry no
    # original bytes. They remain on the roster so their translation units
    # are proven as support companions, while native capture and coverage
    # exclude them (see _coverage and _worker).
    bounded = _reviewed_boundary_addresses(root, target)
    files = {name: _path(root, name) for name in before}
    if any(path.relative_to(root).as_posix() != name for name, path in files.items()):
        raise ValueError(
            "prospective override paths must be canonical repository-relative names"
        )
    # Native capture compiles C translation units. Internal headers travel in
    # the foreign roster as declaration artifacts but are not compiled units,
    # so the changed-source set keeps only the owner's .c sources; the headers
    # themselves are verified through header discovery.
    if authored_sources is not None:
        authored = {name for name in authored_sources if name.endswith(".c")}
    else:
        authored = {
            name for name in before if name.startswith("src/") and name.endswith(".c")
        }
    moves = moves or {}
    if not authored <= before.keys() or any(
        item not in before
        or dest not in before
        or before[item] is None
        or before[dest] is not None
        or after[item] is not None
        or after[dest] is None
        for item, dest in moves.items()
    ):
        raise ValueError(
            "prospective authored source or move is absent from the planned view"
        )

    def current(path):
        return _read(path) if path.exists() else None

    with ExitStack() as stack:
        watch = stack.enter_context(closing(PathWatch(set(files.values()))))
        if any(current(path) != before[name] for name, path in files.items()):
            raise ValueError("prospective PRE inputs changed")
        launcher, launcher_watch = _sandbox(root, stack)
        directory = Path(
            tempfile.mkdtemp(prefix="naming-prospective-", dir=root / "out")
        )
        scope = {
            "target": target,
            "selectors": list(selectors),
            "headers": header_discovery["headers"] if header_discovery else [],
            "prospective": True,
            "compiler_limit": compiler_limit,
            "changed_sources": sorted(authored),
            "changed_support": sorted(support_sources),
            "data_census": data_census,
            "peer_imports": peer_imports or {},
            "retained_tables": sorted(retained_tables),
            "bounded_addresses": sorted(bounded),
        }
        if peer_imports and (
            not data_census or not peer_imports.keys() <= set(selectors)
        ):
            raise ValueError("peer dispatcher proof requires full import coverage")
        if callsites:
            if not callsites.keys() <= set(selectors) or any(
                not rows or any(not row.get("new_spelling") for row in rows)
                for rows in callsites.values()
            ):
                raise ValueError("invalid prospective callsite scope")
            scope["callsites"] = callsites
        scope["data_rows"] = [
            {"address": row["address"], "spelling": row["old"]} for row in data_rows
        ]
        if header_discovery:
            scope["assembly"] = header_discovery["assembly"]["pre"][target]
        pre = _namespace(root, directory, {}, scope, "pre", launcher)
        if preprocessing is not None:
            # Only this target's preprocessing inputs are supplied here.
            for name, state in preprocessing["inputs"].items():
                if name not in pre["inputs"] or pre["inputs"][name] != state:
                    raise ValueError(
                        f"native PRE inputs differ from configured preprocessing: {name}"
                    )
            profiles = {
                Path(row["payload"]["source"]).relative_to(root).as_posix(): row[
                    "profile"
                ]
                for row in pre["records"]
            }
            if (
                pre["tools"] != preprocessing["tools"]
                or any(
                    profiles.get(name) != profile
                    for name, profile in preprocessing["profiles"].items()
                )
                or any(
                    description not in program_facts(pre["programs"], root)
                    for description in program_facts(preprocessing["programs"], root)
                )
            ):
                raise ValueError(
                    "native PRE compiler profile or tools differ from preprocessing"
                )
        if callsites:
            scope["callsites"] = {
                key: [{**row, "spelling": row["new_spelling"]} for row in rows]
                for key, rows in callsites.items()
            }
        scope["changed_sources"] = sorted(moves.get(name, name) for name in authored)
        scope["changed_support"] = sorted(
            moves.get(name, name) for name in support_sources
        )
        scope["data_rows"] = [
            {"address": row["address"], "spelling": row["new"]} for row in data_rows
        ]
        if header_discovery:
            scope["assembly"] = header_discovery["assembly"]["post"][target]
        post = _namespace(root, directory, after, scope, "planned-post", launcher)
        if callsites:
            phase_associations = []
            for phase, spelling in ((pre, "spelling"), (post, "new_spelling")):
                associations = {}
                if phase["callsites"].keys() != callsites.keys():
                    raise ValueError("prospective native check omitted callsite proof")
                for selector, claims in callsites.items():
                    proven = phase["callsites"][selector]
                    differences = []
                    if len(proven) != sum(len(claim["sites"]) for claim in claims):
                        differences.append(
                            f"count {len(proven)} != {sum(len(c['sites']) for c in claims)}"
                        )
                    for claim in claims:
                        rows = [
                            row
                            for row in proven
                            if row["symbol"] == claim[spelling]
                            and row["destination"] == claim["destination"]
                        ]
                        proven_lines = sorted(row["line"] for row in rows)
                        proven_sites = sorted(row["address"] for row in rows)
                        # Tail-merged source calls share one original
                        # callsite, so the proven lines may cover fewer
                        # claimed lines than there are. Require the proven
                        # lines to stay inside the reviewed claim and to
                        # cover either every claimed line or every callsite.
                        if set(proven_lines) - set(claim["lines"]) or (
                            len(set(proven_lines)) != len(claim["lines"])
                            and len(set(proven_lines)) != len(claim["sites"])
                        ):
                            differences.append(
                                f"lines {proven_lines} do not cover {claim['lines']}"
                            )
                        if proven_sites != claim["sites"]:
                            differences.append(
                                f"sites {[hex(s) for s in proven_sites]} != {[hex(s) for s in claim['sites']]}"
                            )
                    if differences:
                        raise ValueError(
                            "prospective callsite proof differs from the reviewed original site"
                        )
                    associations[selector] = sorted(
                        (row["line"], row["address"], row["destination"])
                        for row in proven
                    )
                phase_associations.append(associations)
            if phase_associations[0] != phase_associations[1]:
                raise ValueError(
                    "prospective source-line to original callsite mapping changed"
                )
        if header_discovery:
            for phase, view in (("pre", pre), ("post", post)):
                expected_coverage = header_discovery["phases"][phase].get(target, {})
                if set(expected_coverage.get("required_selectors", ())) - set(
                    view["required_selectors"]
                ):
                    raise ValueError(
                        f"prospective {phase} header coverage changed: {target}"
                    )
        support = compare_prospective_support(
            pre, post, symbol_renames, moves, weak_origins
        )
        data = pre["data_bindings"]
        expected_data = {f"0x{row['address']:08X}" for row in data_rows}
        if data.keys() != expected_data or data != post["data_bindings"]:
            raise ValueError(
                "prospective data placement, extent, content or reviewed binding changed"
            )
        for phase, spelling in ((pre, "old"), (post, "new")):
            for row in data_rows:
                binding = row[spelling]
                address = row["address"]
                observed = any(
                    image["image"]["exports"].get(binding, {}).get("address") == address
                    or image["image"]["bindings"].get(binding) == address
                    for image in phase["support_images"].values()
                )
                storage = data[f"0x{address:08X}"]
                if "consumers" in storage:
                    verify_field_consumers(phase, target, binding, storage)
                if address in declaration_only or storage.get("map_only"):
                    if (
                        observed
                        or storage.get("consumers") != {}
                        or storage.get("aliases")
                        or any(
                            binding in imports
                            for imports in phase["data_consumers"].values()
                        )
                    ):
                        raise ValueError(
                            f"unexpected declaration-only binding: {binding}"
                        )
                    continue
                sites = ()
                if dispatch := storage.get("binary_dispatch"):
                    if export := dispatch.get("export"):
                        image = phase["support_images"][export]["image"]
                        symbol = image["exports"].get(binding, {})
                        if (
                            symbol.get("address") != address
                            or symbol["info"] >> 4 != 2
                            or symbol["section"] is not None
                        ):
                            raise ValueError(f"unverified weak table export: {binding}")
                    sites = [{**dispatch, "label": binding, "base": address}]
                elif address in retained_tables:
                    if storage.get("retained_dispatch"):
                        continue
                    sites = storage.get("interior_dispatches")
                if sites:
                    images = {
                        r["selector"]: r["payload"]["function_image"]
                        for r in phase["records"]
                    }
                    for site in sites:
                        imports = phase["data_consumers"].get(site["source"], {})
                        image = images.get(site["selector"], {})
                        if (
                            imports.get(site["label"]) != site["base"]
                            or image.get("current_sha256") != site["sha256"]
                            or image.get("original_sha256") != site["sha256"]
                        ):
                            raise ValueError(
                                f"unverified table use: {site['selector']}"
                            )
                    continue
                if (
                    storage.get("retained_string_sites")
                    and not observed
                    and not any(
                        binding in imports
                        for imports in phase["data_consumers"].values()
                    )
                ):
                    continue
                if not observed and not any(
                    bindings.get(binding) == address
                    for bindings in phase["data_consumers"].values()
                ):
                    raise ValueError(
                        f"prospective data has no verified native binding: {binding}"
                    )
        retained_only = data and all(
            x.get("retained_string_sites") or x.get("map_only") for x in data.values()
        )
        # Proposed-identity members carry no original bytes, so the native
        # coverage obligation covers the bounded roster only.
        bounded_selectors = {
            selector
            for selector in selectors
            if parse_function_id(selector).address in bounded
        }
        if (
            (not pre["records"] and not support and not retained_only)
            or pre["required_selectors"] != post["required_selectors"]
            or {row["selector"] for row in pre["records"]} != bounded_selectors
        ):
            raise ValueError("prospective view lacks complete authored native coverage")
        expected = dict(pre["inputs"])
        for name, destination in moves.items():
            if name in expected:
                expected.pop(name)
                expected[destination] = {"sha256": _digest(after[destination])}
        for name, content in after.items():
            if name in expected:
                if content is None:
                    expected.pop(name)
                else:
                    expected[name] = {"sha256": _digest(content)}
        if post["inputs"] != expected:
            raise ValueError(
                "prospective dependency inputs differ outside the planned changes"
            )
        inputs = {name: _path(root, name) for name in pre["inputs"] | pre["tools"]}
        if inputs:
            watch.add_paths(set(inputs.values()))
        pinned = pre["inputs"] | pre["tools"]
        for name, path in inputs.items():
            value = current(path)
            if (None if value is None else {"sha256": _digest(value)}) != pinned[name]:
                raise ValueError(f"prospective input changed: {name}")
        outcomes, blockers = compare_view(
            root, pre, post, [], symbol_renames, prospective=True, moves=moves
        )
        watch.validate()
        launcher_watch.validate()
        if any(current(path) != before[name] for name, path in files.items()):
            raise ValueError(
                "prospective checkout changed before preservation completed"
            )
        return {
            "records": outcomes,
            "support_images": support,
            "data_bindings": data,
            "retained_references": {
                selector: refs
                for selector, refs in pre["retained_references"].items()
                if refs == post["retained_references"].get(selector)
            },
            "data_consumers": {
                "pre": pre["data_consumers"],
                "post": post["data_consumers"],
            },
            "delivery_blockers": blockers,
            "inputs": pinned,
            "programs": pre["programs"],
            "evidence_directory": directory.relative_to(root).as_posix(),
        }


@contextmanager
def guard_prospective_programs(root, descriptions):
    """Retain every recorded program lookup across the caller's freshness checks."""
    from harness.build.programs import ProgramSnapshot

    with ExitStack() as stack:
        # Identical lookups in separate target workspaces need one live watch.
        snapshots = {}
        for description in descriptions:
            requests = [
                {key: value for key, value in row.items() if key != "lookups"}
                for row in description["requests"]
                if not row["role"].startswith("runtime-")
            ]
            inputs = {
                "requests": requests,
                "runtime_seeds": description["runtime_seeds"],
            }
            key = json.dumps(inputs, sort_keys=True)
            if key not in snapshots:
                current = stack.enter_context(
                    closing(ProgramSnapshot.from_inputs(root, inputs))
                )
                facts = program_facts([current.describe()], root, mapped_owners=True)
                snapshots[key] = current, inputs, facts
            if (
                program_facts([description], root, mapped_owners=True)
                != snapshots[key][2]
            ):
                raise ValueError("prospective native program inputs changed")
        yield
        for current, inputs, _ in snapshots.values():
            current.validate_inputs(inputs)


def _unrelated_foreign_finding(root, finding, discovery_inputs, initial, spellings):
    """A source-only naming lead cannot expand the native scope of a header edit."""
    source = finding.get("source")
    if (
        finding.get("code") != "foreign_consumers"
        or not isinstance(source, str)
        or source in initial
        or discovery_inputs.get(source) is None
    ):
        return False
    content = _read(_path(root, source))
    if {"sha256": _digest(content)} != discovery_inputs[source]:
        raise ValueError("preservation foreign consumer changed after discovery")
    tokens = set(re.findall(r"\b[A-Za-z_]\w*\b", mask_c_text(content.decode("utf-8"))))
    return tokens.isdisjoint(spellings) and not any(
        token.lower() in spellings for token in tokens if token.startswith("func_")
    )


def _check_local_selection(root, views, manifests):
    """Refuse missing selectors early. Full discovery still verifies every input."""
    from harness.naming.inspection import selection_names
    from harness.familiars.consumers import identifier_consumers

    for name, view in views.items():
        if not view["selectors"]:
            continue
        chosen = {parse_function_id(value) for value in view["selectors"]}
        spellings = set(selection_names(root, name, chosen, manifests))
        local, _ = identifier_consumers(
            root, name, spellings, manifests={name: manifests[name]}
        )
        missing = {parse_function_id(value) for value in local} - chosen
        if missing:
            raise ValueError(
                "preservation requires every discovered consumer explicitly selected: "
                + ", ".join(sorted(map(str, missing)))
            )


def check_preservation(
    root: Path, target: str, selectors: tuple[str, ...], plan_path: Path
) -> dict:
    """Compare captured target-local transactions in explicit shared-header views."""
    from harness.domain.manifests import load_target_manifests
    from harness.naming.inspection import check_report

    root = root.resolve(strict=True)
    if not target:
        raise ValueError("preservation requires one explicit target")
    target = normalize_target_id(target).value
    selected = _selectors(selectors, target)
    plan_file = _path(root, str(plan_path), evidence=True)
    plan_content = _read(plan_file)
    plan_hash = _digest(plan_content)
    plan = _json(plan_file, plan_content)
    if (
        set(plan) - {"target", "before_check", "transactions", "consumers"}
        or plan.get("target") != target
        or not isinstance(plan.get("before_check"), str)
        or not isinstance(plan.get("transactions"), list)
        or not 1 <= len(plan["transactions"]) <= 256
        or any(
            not isinstance(entry, dict)
            or set(entry) != {"rename"}
            or any(not isinstance(value, str) for value in entry.values())
            for entry in plan["transactions"]
        )
    ):
        raise ValueError(
            "preservation plan requires target, before_check and ordered rename transactions"
        )
    entries = plan.get("consumers", [])
    if not isinstance(entries, list):
        raise ValueError("preservation consumers must be an array")
    views = {
        target: {
            "target": target,
            "selectors": selected,
            "before_check": plan["before_check"],
        }
    }
    seen = set()
    for entry in entries:
        if (
            not isinstance(entry, dict)
            or set(entry) - {"target", "selectors", "before_check"}
            or not isinstance(entry.get("target"), str)
            or "selectors" not in entry
            or "before_check" in entry
            and not isinstance(entry["before_check"], str)
        ):
            raise ValueError("malformed preservation consumer")
        consumer = normalize_target_id(entry["target"]).value
        if consumer != entry["target"] or consumer in seen:
            raise ValueError(
                "preservation consumer target is duplicate or noncanonical"
            )
        seen.add(consumer)
        members = _selectors(
            entry["selectors"], consumer, allow_empty=consumer != target
        )
        if consumer == target:
            if (
                members != selected
                or entry.get("before_check", plan["before_check"])
                != plan["before_check"]
            ):
                raise ValueError(
                    "primary consumer must match CLI selectors and original before_check"
                )
        else:
            views[consumer] = {**entry, "selectors": members}
    initial, inputs, names = _transactions(root, plan, target)
    headers = {
        name
        for name in initial
        if name.startswith("include/")
        or name.startswith("src/")
        and Path(name).suffix == ".h"
    }
    if len(views) > 1 and not headers:
        raise ValueError(
            "additional preservation views require captured shared headers"
        )
    baseline_bindings, transaction_bindings = {}, []
    owners = set()
    inputs.add(plan_file)
    for entry in plan["transactions"]:
        receipt = _json(_path(root, entry["rename"], evidence=True))
        owners.add(f"{target}@{int(receipt['address'], 16):08x}")
        transaction_bindings.append(
            {
                **{
                    key: {
                        "path": value,
                        "sha256": _digest(_read(_path(root, value, evidence=True))),
                    }
                    for key, value in entry.items()
                },
                "captured_files": receipt["pre_capture"]["files"],
            }
        )
    spellings = {name for pair in names for name in pair}
    address_aliases = {
        f"func_{parse_function_id(owner).address:08x}" for owner in owners
    }
    transaction_tokens = spellings | address_aliases
    with ExitStack() as stack, acquire_writer(root):
        watch = stack.enter_context(closing(PathWatch(inputs)))
        if (
            _digest(_read(plan_file)) != plan_hash
            or _transactions(root, plan, target)[0] != initial
        ):
            raise ValueError("preservation plan or captured PRE changed during pinning")
        manifests = load_target_manifests(root)
        if any(name not in manifests for name in views):
            raise ValueError("unknown preservation target")
        if headers:
            _check_local_selection(root, views, manifests)
        launcher, launcher_watch = _sandbox(root, stack)
        directory = Path(
            tempfile.mkdtemp(prefix="naming-preservation-", dir=root / "out")
        )
        discovery_inputs, discovery_phases, discovery_watch, inventory, assembly = (
            {},
            {},
            None,
            None,
            {},
        )
        watch.add_paths({root / name for name in _CHECKER_INPUTS})
        if headers:
            discovery_inputs, discovery_phases, discovery_watch, inventory, assembly = (
                _discover_header_targets(
                    root,
                    initial,
                    {root / name for name in headers},
                    views,
                    stack,
                    directory,
                    launcher,
                )
            )
            inputs.update(root / name for name in discovery_inputs)
        for name, view in views.items():
            if "before_check" in view:
                path, baseline = _baseline(root, view["before_check"], name)
                inputs.add(path)
                view["baseline"] = baseline
                baseline_bindings[name] = {
                    "path": str(path),
                    "sha256": _digest(_read(path)),
                }
                for finding in baseline.get("findings", ()):
                    if (
                        finding.get("code") == "foreign_consumers"
                        and finding.get("status") == "unavailable"
                        and any(
                            re.search(
                                r"(?<![A-Za-z0-9_])"
                                + re.escape(word)
                                + r"(?![A-Za-z0-9_])",
                                json.dumps(finding),
                            )
                            for word in spellings
                        )
                    ):
                        raise ValueError(
                            "preservation transaction has unresolved foreign consumers"
                        )
            pinned, required, companions = _coverage(
                root,
                manifests[name],
                set(view["selectors"]),
                {root / item for item in headers},
                initial.keys(),
                watch,
                assembly=assembly.get("post"),
            )
            view["pinned_current_inputs"] = pinned
            view["required_selectors"] = required
            view["companion_build_coverage"] = companions
            inputs.update(root / item for item in pinned)
        inputs.update(root / item for item in _CHECKER_INPUTS)
        checker = {name: _digest(_read(root / name)) for name in _CHECKER_INPUTS}
        pinned_inputs = {
            str(path): {"sha256": _digest(_read(path))} if path.exists() else None
            for path in inputs
        }
        watch.add_paths(inputs)
        for name, binding in baseline_bindings.items():
            if _json(Path(binding["path"])) != views[name]["baseline"] or pinned_inputs[
                binding["path"]
            ] != {"sha256": binding["sha256"]}:
                raise ValueError(
                    "preservation original baseline changed during pinning"
                )
        for binding in transaction_bindings:
            for key in ("rename",):
                path = _path(root, binding[key]["path"], evidence=True)
                if pinned_inputs[str(path)] != {"sha256": binding[key]["sha256"]}:
                    raise ValueError(
                        "preservation transaction receipt changed during pinning"
                    )
        for name, expected in discovery_inputs.items():
            if pinned_inputs[str(root / name)] != expected:
                raise ValueError(
                    "preservation header discovery input changed during pinning"
                )
        if discovery_watch is not None:
            discovery_watch.validate()
        for view in views.values():
            for name, expected in view["pinned_current_inputs"].items():
                if pinned_inputs[str(root / name)] != expected:
                    raise ValueError(
                        "preservation consumer changed during checkout pinning"
                    )
        for name, view in views.items():
            if not view["selectors"]:
                view["check"] = None
                continue
            result = check_report(root, name, tuple(view["selectors"]))
            if result["truncated"] or any(
                finding["status"] == "unavailable"
                and not _unrelated_foreign_finding(
                    root, finding, discovery_inputs, initial, transaction_tokens
                )
                for finding in result["findings"]
            ):
                raise ValueError(
                    "preservation requires complete available native naming checks"
                )
            records = result["records"]
            if not records or any(
                row.get("kind") != "function_metadata"
                or (row.get("measurement") or {}).get("state") != "live"
                for row in records
            ):
                raise ValueError(
                    "preservation requires authored functions with live measurements"
                )
            current = {str(parse_function_id(row["selector"])): row for row in records}
            if len(current) != len(records) or set(current) != set(view["selectors"]):
                raise ValueError(
                    "preservation requires every discovered consumer explicitly selected"
                )
            if "baseline" in view:
                compare_baseline(view["baseline"], current, name)
            view["check"] = result
        owner_records = set(views[target]["selectors"])
        if not owners <= owner_records:
            raise ValueError("preservation check omits a transaction owner")
        from harness.domain.functions import parse_function_records

        for name, content in initial.items():
            if content is not None and name.startswith("src/"):
                if (
                    not {
                        f"{target}@{record.address:08x}"
                        for record in parse_function_records(
                            content.decode("utf-8"), validate_progress=False
                        )
                    }
                    <= owner_records
                ):
                    raise ValueError(
                        "preservation check omits a changed source member or caller"
                    )
        if _json(plan_file) != plan or _transactions(root, plan, target)[0] != initial:
            raise ValueError("preservation inputs changed before native capture")
        outcomes, delivery_blockers, coverage = [], [], []
        for index, (name, view) in enumerate(views.items()):
            watch.validate()
            scope = {
                "target": name,
                "selectors": view["selectors"],
                "headers": sorted(headers),
                "changed_sources": sorted(initial),
            }
            if assembly:
                scope["assembly"] = assembly["pre"]
            pre = _namespace(
                root, directory, initial, scope, f"{index:03d}-pre", launcher
            )
            watch.validate()
            if assembly:
                scope["assembly"] = assembly["post"]
            post = _namespace(root, directory, {}, scope, f"{index:03d}-post", launcher)
            if (
                post["required_selectors"] != view["required_selectors"]
                or post["companion_build_coverage"] != view["companion_build_coverage"]
            ):
                raise ValueError("preservation POST coverage changed after discovery")
            companions = companion_coverage(pre, post)
            for phase, payload in (("pre", pre), ("post", post)):
                roster = discovery_phases.get(phase, {}).get(name, {})
                if set(roster.get("required_selectors", ())) - set(
                    payload["required_selectors"]
                ) or {
                    row["source"] for row in roster.get("companion_build_coverage", ())
                } - {row["source"] for row in payload["companion_build_coverage"]}:
                    raise ValueError(
                        f"preservation {phase} coverage changed after discovery"
                    )
            watch.validate()
            found, blockers = compare_view(
                root,
                pre,
                post,
                view["check"]["records"] if view["check"] is not None else [],
                names if name == target else [],
            )
            expected_inputs = dict(post["inputs"])
            for item, content in initial.items():
                if content is None:
                    expected_inputs.pop(item, None)
                elif item in pre["inputs"]:
                    expected_inputs[item] = {"sha256": _digest(content)}
            if pre["inputs"] != expected_inputs:
                raise ValueError(
                    "preservation dependencies differ outside captured edits"
                )
            for item, value in post["inputs"].items():
                actual = _read(_path(root, item)) if value is not None else None
                if (None if actual is None else {"sha256": _digest(actual)}) != value:
                    raise ValueError(
                        "preservation dependency changed after native capture"
                    )
            for item, value in post["tools"].items():
                if _digest(_read(_path(root, item))) != value["sha256"]:
                    raise ValueError("preservation native helper changed after capture")
            outcomes.extend(found)
            delivery_blockers.extend(
                {"target": name, **finding}
                for finding in (
                    view["check"]["findings"] if view["check"] is not None else []
                )
            )
            delivery_blockers.extend(
                {"target": name, **finding} for finding in blockers
            )
            for companion in companions:
                delivery_blockers.append(
                    {
                        **companion,
                        "code": "companion-build-required",
                        "status": "unavailable",
                    }
                )
            coverage.append(
                {
                    "target": name,
                    "kind": "authored-functions"
                    if view["selectors"]
                    else "support-only",
                    "authored_function_check": "complete"
                    if view["selectors"]
                    else "not-applicable",
                    "whole_target_naming_check": "required separately; not run by preservation",
                    "support_build_verification": "not-run"
                    if companions
                    else "not-applicable",
                    "selectors": view["selectors"],
                    "required_selectors": sorted(
                        set(pre["required_selectors"]) | set(post["required_selectors"])
                    ),
                    "baseline": baseline_bindings.get(name),
                    "baseline_record_comparison": {
                        "compared": "baseline" in view and bool(view["selectors"]),
                        "fields": ["measurement", "claim", "findings"],
                        "equal": True
                        if "baseline" in view and view["selectors"]
                        else None,
                    },
                    "baseline_provenance": "historical-saved-check"
                    if name in baseline_bindings
                    else "computed-from-captured-header/current-pinned-consumer",
                    "pinned_current_inputs": view["pinned_current_inputs"],
                    "check": view["check"],
                    "companion_build_coverage": companions,
                    "phases": {
                        phase: {
                            "result": str(
                                directory
                                / f"{index:03d}-{phase}"
                                / "workspace/out/preservation-result.json"
                            ),
                            "result_sha256": _digest(
                                _read(
                                    directory
                                    / f"{index:03d}-{phase}"
                                    / "workspace/out/preservation-result.json"
                                )
                            ),
                            "inputs": payload["inputs"],
                            "native_helpers": payload["tools"],
                            "native_programs": payload["programs"],
                            "environment_sha256": payload["environment_sha256"],
                            "inspection_unavailable": payload["inspection_unavailable"],
                        }
                        for phase, payload in (("pre", pre), ("post", post))
                    },
                }
            )
        if discovery_watch is not None:
            _verify_manifest_inventory(root, inventory)
            discovery_watch.validate()
        watch.validate()
        launcher_watch.validate()
        if any(
            (
                None
                if not Path(path).exists()
                else {"sha256": _digest(_read(Path(path)))}
            )
            != value
            for path, value in pinned_inputs.items()
        ):
            raise ValueError("preservation pinned checkout input changed")
        if _transactions(root, plan, target)[0] != initial:
            raise ValueError("preservation transaction or header POST changed")
        if discovery_watch is not None:
            discovery_watch.validate()
        watch.validate()
    result = dict(views[target]["check"])
    result["delivery"] = {
        "passed": not delivery_blockers,
        "blockers": delivery_blockers,
        "target_wide_checks": "required separately; not certified by preservation",
    }
    result["passed"] = result["delivery"]["passed"]
    result["preservation"] = {
        "passed": True,
        "plan": str(plan_file),
        "plan_sha256": plan_hash,
        "original_before_check": baseline_bindings[target],
        "transactions": transaction_bindings,
        "checker_inputs": checker,
        "pinned_current_inputs": pinned_inputs,
        "header_target_discovery": {
            "affected_targets_by_phase": discovery_phases,
            "assembly_inspections": {
                phase: str(
                    directory
                    / f"assembly-{phase}/workspace/out/preservation-result.json"
                )
                for phase in assembly
            },
            "pinned_inputs": discovery_inputs,
        },
        "views": coverage,
        "evidence_directory": str(directory),
        "sandbox": launcher,
        "records": outcomes,
        "exact": sum(row["outcome"] == "exact" for row in outcomes),
        "preserved_partial": sum(
            row["outcome"] == "preserved-partial" for row in outcomes
        ),
        "preserved_progress_mismatch": sum(
            row["outcome"] == "preserved-progress-mismatch" for row in outcomes
        ),
        "exact_gate": {"status": "not-run", "claimed": False},
        "gate": "ordinary exact-only lift gate unchanged; preservation is not partial exactness",
    }
    return result


if __name__ == "__main__":
    _worker(Path(sys.argv[1]))
