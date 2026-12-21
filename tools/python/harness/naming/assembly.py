"""Inspect configured assembly and preprocessor inputs for the naming census."""

from __future__ import annotations

from collections import deque
from concurrent.futures import ProcessPoolExecutor
from contextlib import ExitStack, closing
from functools import lru_cache
from multiprocessing import get_context
import json
import os
from pathlib import Path
import re

from harness.common.lease import acquire_writer
from harness.common.lexicon import mask_c_text
from harness.common.observation import PathWatch
from harness.common.resources import select_build_jobs
from harness.naming.evidence import (
    _DISCOVERY_SAMPLE_LIMIT,
    _digest,
    _merge_inputs,
    _observe,
    _path,
    _read,
)


def _verify_assembly_inputs(root, inputs):
    for name, expected in inputs.items():
        path = _path(root, name)
        actual = _digest(_read(path)) if path.exists() else None
        if actual != expected:
            raise ValueError(f"preservation assembler inspection input changed: {name}")


def _assembler_operands(seeds, source):
    from harness.build.assembler_inputs import inspect_assembler_text

    pending, identifiers = set(), set()
    for content in seeds:
        operands, names = inspect_assembler_text(content, source=source)
        pending.update(operands)
        identifiers.update(names)
    return pending, identifiers


def _assembler_dependencies(root, seeds, source, watch):
    operands, _ = _assembler_operands(seeds, source)
    return _observe_operands(root, operands, source, watch)


def _observe_operands(root, pending, source, watch, *, identifiers=None):
    from harness.build.assembler_inputs import inspect_assembler_text

    seen, inputs = set(), {}
    total = 0
    while pending:
        directive, name = pending.pop()
        if (directive, name) in seen:
            continue
        if len(seen) >= 16384:
            raise ValueError(
                f"preservation assembler dependency count exceeded: {source}"
            )
        seen.add((directive, name))
        content = _observe(root, name, watch, inputs)
        if content is None:
            raise ValueError(
                f"missing preservation assembler dependency: {name} in {source}"
            )
        total += len(content)
        if total > _DISCOVERY_SAMPLE_LIMIT:
            raise ValueError(
                f"preservation assembler dependency bytes exceeded: {source}"
            )
        if directive == "include":
            operands, names = inspect_assembler_text(content, source=name)
            pending.update(operands)
            if identifiers is not None:
                identifiers.update(names)
    return inputs


def _inspect_assembly_unit(root, source, *, preprocess=False):
    from harness.build.driver import inspect_assembler_input

    path = _path(root, source)
    try:
        if path.suffix == ".c":
            output = root / "out/assembly-inspection" / Path(source).with_suffix(".o")
            generated, translated, programs = inspect_assembler_input(
                root, path, output
            )
            expanded, preprocessing_programs = None, ()
            if preprocess:
                from harness.build.expansion import preprocess_source_with_programs

                expanded, preprocessing = preprocess_source_with_programs(root, path)
                preprocessing_programs = (preprocessing,)
            return (
                (generated, translated),
                (programs, *preprocessing_programs),
                expanded,
            )
        return (_read(path),), (), None
    except (OSError, ValueError, RuntimeError) as error:
        raise ValueError(
            f"preservation assembler inspection failed for {source}: {error}"
        ) from error


def extern_declaration_address(text, line, name):
    """Read a tagged array or scratchpad pointer declaration."""
    from harness.domain.tags import parse_declaration_source_tag
    from harness.match.members import scratch_pointer_declaration

    symbol = re.escape(name)
    if (
        "*" in line
        and "extern" in line
        and (address := scratch_pointer_declaration(text, name))
    ):
        return address
    if re.fullmatch(
        rf"\s*extern\s+(?:\w+\s+{symbol}\s*\[\s*\]"
        rf"|void\s*\(\s*\*\s*{symbol}\s*\[\s*\]\s*\)\s*\(\s*void\s*\))\s*;\s*",
        line,
    ):
        return parse_declaration_source_tag(text, name)
    return None


def _unused_declarations(unit, source_text, lexical):
    """Recognize an attributed extern with no other active occurrence."""
    declarations = {}
    for name in set(unit["mentions"]) - set(unit["assembly_mentions"]):
        if name in unit["unattributed_expansion"] or name in unit["external_counts"]:
            continue
        counts = [
            [(line, row[name]) for line, row in unit[key].items() if name in row]
            for key in ("authored_counts", "expanded_counts")
        ]
        if counts[0] != counts[1] or len(counts[0]) != 1 or counts[0][0][1] != 1:
            continue
        line = lexical.splitlines()[int(counts[0][0][0]) - 1]
        address = extern_declaration_address(source_text, line, name)
        if address is not None:
            declarations[name] = address
    return declarations


_sent_programs: set[str] = set()


def _inspect_pool_unit(root, source, preprocess, needles):
    """Send each full tool description once per spawned worker."""
    images, descriptions, expanded = _inspect_assembly_unit(
        root, source, preprocess=preprocess
    )
    identities = []
    fresh = {}
    for description in descriptions:
        identity = _digest(json.dumps(description, sort_keys=True).encode())
        identities.append(identity)
        if identity not in _sent_programs:
            fresh[identity] = description
            _sent_programs.add(identity)
    operands, assembly_names = _assembler_operands(images, source)
    if expanded is not None:
        folded = expanded.casefold()
        if not any(needle in folded for needle in needles):
            from harness.build.expansion import attributed_lines

            attributed_lines(root, (), expanded)
            expanded = ""
    return (
        [_digest(image) for image in images],
        operands,
        assembly_names,
        identities,
        fresh,
        expanded,
    )


def _expanded_occurrences(source_lines, located, tokens, selected):
    """Count matching names first, then check only their expansion sites."""
    from collections import Counter
    from harness.common.lexicon import c_preprocessing_tokens
    from harness.macros.definitions import literal_operands

    counts = {}
    unattributed = []
    for line, fragments in located.items():
        fragment = "".join(fragments)
        names = [
            name for name in tokens.findall(mask_c_text(fragment)) if selected(name)
        ]
        if not names:
            continue
        counts[str(line)] = dict(Counter(names))
        literal = set()
        if 0 < line <= len(source_lines):
            authored = source_lines[line - 1]
            before = c_preprocessing_tokens(authored)
            after = c_preprocessing_tokens(fragment)
            if before == after:
                continue
            continued = False
            if line > 1 and before[1:2] == ("==",):
                previous = c_preprocessing_tokens(source_lines[line - 2])
                continued = (
                    previous[:2] == ("if", "(")
                    and previous[-1:] in (("&&",), ("||",))
                    and previous
                    == c_preprocessing_tokens("".join(located.get(line - 1, ())))
                )
            literal = literal_operands(before, after, condition_continues=continued)
        unattributed.extend((line, name) for name in sorted(set(names) - literal))
    return unattributed, counts


def _assembly_worker(root, request):
    # A header or absent include candidate may belong to thousands of units.
    # Require one expected state and watch it across the entire worker pool.
    expected = dict(request["configuration"])
    for inputs in request["inspect_assembly"].values():
        _merge_inputs(expected, inputs)
    from harness.build.expansion import attributed_lines
    from harness.build.programs import initialize_inspection_worker
    from harness.domain.symbols import resolve_address_symbol

    spellings = set(request.get("census_spellings", ()))
    addresses = set(request.get("census_addresses", ()))

    def encoded_address(name):
        return resolve_address_symbol(
            "D_" + name[4:] if name.startswith("DAT_") else name
        )

    @lru_cache(maxsize=8192)
    def selected(name):
        return name in spellings or encoded_address(name) in addresses

    # Small batches can rule out most expansions before tokenizing them.
    # One folded address covers all spellings and mixed-case hex digits.
    needles = {f"{address:08x}" for address in addresses}
    needles.update(
        name.casefold() for name in spellings if encoded_address(name) not in addresses
    )

    def mentions_selection(expanded):
        return any(map(selected, tokens.findall(expanded)))

    def relevant(names):
        return sorted({name for name in names if selected(name)})

    if any(not re.fullmatch(r"[A-Za-z_]\w*", spelling) for spelling in spellings):
        raise ValueError("foreign census requires exact identifier spellings")
    tokens = re.compile(r"\b[A-Za-z_]\w*\b") if spellings or addresses else None
    if tokens is not None and os.environ.get("PSX_PYTHON"):
        raise ValueError(
            "foreign census cannot use a preprocessing interpreter override"
        )
    with (
        acquire_writer(root),
        closing(PathWatch({root / name for name in expected})) as watch,
    ):
        _verify_assembly_inputs(root, expected)
        units, programs = {}, {}
        count = len(request["inspect_assembly"])
        workers = min(8, max(1, count), len(os.sched_getaffinity(0)))
        if count > 32:
            workers = min(24, select_build_jobs())

        # Reuse canonical header paths only between the two complete input
        # checks. The watch covers all parent directories throughout the scan.
        @lru_cache(maxsize=128)
        def header_path(name):
            return _path(root, name)

        @lru_cache(maxsize=128)
        def header_lines(header):
            return _read(header).decode("utf-8").splitlines(keepends=True)

        @lru_cache(maxsize=4096)
        def header_names(fragment):
            return relevant(tokens.findall(mask_c_text(fragment)))

        def inspections(pools):
            # Keep the queue bounded and consume results in manifest order.
            def start_pool(jobs):
                return pools.enter_context(
                    ProcessPoolExecutor(
                        max_workers=jobs,
                        mp_context=get_context("spawn"),
                        initializer=initialize_inspection_worker,
                    )
                )

            pending = deque()
            jobs = workers
            pool = start_pool(jobs)
            # Bound the work per worker between samples. At two workers
            # a fixed 1024-unit batch can hold a stale budget for minutes.
            next_sample = min(1024, 128 * jobs)
            items = request["inspect_assembly"].items()
            for index, (source, inputs) in enumerate(items):
                # A short idle sample can misrepresent a many-minute scan.
                # Drain the queue before sampling so we exclude our own work.
                if index == next_sample and count - index >= 128:
                    yield from pending
                    pending.clear()
                    available = min(24, select_build_jobs())
                    if available != jobs:
                        pools.close()
                        jobs = available
                        pool = start_pool(jobs)
                    next_sample = index + min(1024, 128 * jobs)
                watch.add_paths({root / source})
                future = pool.submit(
                    _inspect_pool_unit, root, source, bool(tokens), needles
                )
                pending.append((source, inputs, future))
                if len(pending) == 2 * jobs:
                    yield pending.popleft()
            yield from pending

        with ExitStack() as pools:
            for source, inputs, future in inspections(pools):
                hashes, operands, assembly_names, identities, fresh, expanded = (
                    future.result()
                )
                # Futures are consumed in submission order, including after a
                # pool resize. A reference must follow its full description.
                for identity, description in fresh.items():
                    if identity != _digest(
                        json.dumps(description, sort_keys=True).encode()
                    ):
                        raise ValueError("assembler program identity changed")
                    if identity not in programs:
                        nodes = description["nodes"]
                        # External nodes are declared lookups only; their ancestor
                        # chains would pull volatile directories outside the
                        # repository into the event watch.
                        watch.add_paths(
                            {
                                Path(name)
                                for name, node in nodes.items()
                                if name != "/" and node.get("root") == "repository"
                            }
                        )
                        programs[identity] = description
                if not programs.keys() >= set(identities):
                    raise ValueError("assembler program description missing")
                dependency_names = set()
                dependencies = _observe_operands(
                    root,
                    operands,
                    source,
                    watch,
                    identifiers=dependency_names if tokens else None,
                )
                units[source] = {
                    "assembly_sha256": hashes,
                    "inputs": dependencies,
                    "programs": identities,
                }
                if tokens is not None:
                    source_text = _read(_path(root, source)).decode("utf-8")
                    lexical = mask_c_text(source_text)
                    units[source]["mentions"] = relevant(tokens.findall(lexical))
                    units[source]["assembly_mentions"] = relevant(assembly_names)
                    units[source]["dependency_mentions"] = relevant(dependency_names)
                    if (
                        expanded is not None
                        and not units[source]["mentions"]
                        and not mentions_selection(expanded)
                    ):
                        # Still validate every directive and resolve marker paths.
                        # No local or header line can contribute a selected token.
                        attributed_lines(root, (), expanded)
                        units[source].update(
                            expanded_mentions=[],
                            expanded_headers={},
                            unattributed_expansion=[],
                            authored_counts={},
                            expanded_counts={},
                            external_counts={},
                            unused_declarations={},
                        )
                        continue
                    expanded_text = mask_c_text(expanded or "")
                    expanded_names = tokens.findall(expanded_text)
                    units[source]["expanded_mentions"] = relevant(expanded_names)
                    if expanded is not None:
                        from collections import Counter
                        from harness.common.lexicon import c_preprocessing_tokens

                        unit_path = _path(root, source)
                        headers = tuple(
                            header_path(name)
                            for name, digest in inputs.items()
                            if digest is not None and Path(name).suffix == ".h"
                        )
                        attributed = attributed_lines(
                            root, (unit_path, *headers), expanded
                        )
                        located = attributed.get(unit_path, {})
                        header_counts = {}
                        for header in headers:
                            if header not in attributed:
                                continue
                            lines = header_lines(header)
                            matches = {}
                            for line, fragments in attributed[header].items():
                                fragment = "".join(fragments)
                                names = (
                                    header_names(fragment)
                                    if len(fragment) <= 1024
                                    else relevant(tokens.findall(mask_c_text(fragment)))
                                )
                                if (
                                    names
                                    and 0 < line <= len(lines)
                                    and c_preprocessing_tokens(lines[line - 1])
                                    == c_preprocessing_tokens(fragment)
                                ):
                                    matches[str(line)] = dict(
                                        Counter(
                                            name
                                            for name in tokens.findall(
                                                mask_c_text(fragment)
                                            )
                                            if name in names
                                        )
                                    )
                            if matches:
                                header_counts[header.relative_to(root).as_posix()] = (
                                    matches
                                )
                        units[source]["expanded_headers"] = header_counts
                        source_lines_text = source_text.splitlines(keepends=True)
                        unattributed, counts = _expanded_occurrences(
                            source_lines_text, located, tokens, selected
                        )
                        units[source]["unattributed_expansion"] = sorted(
                            {name for _, name in unattributed}
                        )
                        units[source]["authored_counts"] = {
                            str(line): dict(
                                Counter(name for name in names if name in unit_names)
                            )
                            for line, text in enumerate(lexical.splitlines(), 1)
                            if (
                                unit_names := set(
                                    relevant(names := tokens.findall(text))
                                )
                            )
                        }
                        units[source]["expanded_counts"] = counts
                        local_counts = Counter()
                        for counts in units[source]["expanded_counts"].values():
                            local_counts.update(counts)
                        expanded_counts = Counter(expanded_names)
                        if units[source]["unattributed_expansion"]:
                            from harness.macros.definitions import (
                                expanded_argument_calls,
                                expanded_definitions,
                                expanded_table_call,
                            )

                            repeated = {
                                name
                                for name in units[source]["unattributed_expansion"]
                                if expanded_counts[name] > 2 and name in assembly_names
                            }
                            if repeated:
                                units[source]["expanded_calls"] = (
                                    expanded_argument_calls(
                                        source_text, located, repeated
                                    )
                                )
                            definitions = expanded_definitions(source_text, located)
                            tables = {
                                (line, row.table)
                                for row in definitions
                                if row.table
                                for line in range(row.line, row.end_line + 1)
                                if units[source]["authored_counts"]
                                .get(str(line), {})
                                .get(row.table)
                                == 1
                            }
                            for line, name in unattributed:
                                if (
                                    0 < line <= len(source_lines_text)
                                    and expanded_table_call(
                                        source_lines_text[line - 1],
                                        "".join(located[line]),
                                    )
                                    == name
                                ):
                                    tables.add((line, name))
                            units[source]["expanded_tables"] = sorted(
                                {name for _, name in unattributed}
                                - {
                                    name
                                    for line, name in unattributed
                                    if (line, name) not in tables
                                }
                            )
                            authored = (
                                Counter(tokens.findall(lexical)) if definitions else {}
                            )
                            units[source]["expanded_definitions"] = {
                                row.name: row.address
                                for row in definitions
                                if row.name in units[source]["unattributed_expansion"]
                                and authored[row.name] == local_counts[row.name] == 1
                            }
                        units[source]["external_counts"] = {
                            name: expanded_counts[name] - local_counts[name]
                            for name in relevant(expanded_counts)
                            if expanded_counts[name] > local_counts[name]
                        }
                        units[source]["unused_declarations"] = _unused_declarations(
                            units[source], source_text, lexical
                        )
        _verify_assembly_inputs(root, expected)
        watch.validate()
        Path(request["result"]).write_text(
            json.dumps({"units": units, "programs": programs}) + "\n"
        )
