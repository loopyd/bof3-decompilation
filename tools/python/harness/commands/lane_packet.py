"""Stream a live, selector-pinned gate and partial compiler diagnostics to a lift lane."""

from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
import re
import tempfile

from harness.common.fields import json_object
from harness.common.lexicon import iter_c_lexemes
from harness.common.io import unique_object
from harness.common.logging import emit_json
from harness.common.action_client import run_local
from harness.common.files import atomic_write, read_file
from harness.common.paths import target_symbols_path
from harness.context.stable import load_manifest
from harness.domain.layout import parse_splat_layout
from harness.domain.registry import resolve_function
from harness.analysis.coordination import stable_sources
from harness.lift_experiments.transformations import select_forms
from harness.match.compiler_probes import compiler_observations
from harness.match.partial_promotion import (
    exact_progress,
    installed_source,
    select_improvement,
    verify_partial,
)
from harness.domain.ids import parse_function_id
from harness.match.sweep_receipts import (
    cleanup_generated,
    lane_report,
    retry_context,
    scratch_file,
    sweep_history,
    validate_findings,
)


def measure(root, action, fields, selector):
    output = run_local({action: {**fields, "selectors": [selector]}})
    payload = output.result
    if (
        output.exit_code not in (0, 1)
        or not isinstance(payload, dict)
        or "members" not in payload
    ):
        raise ValueError(output.error or f"{action} failed")
    (member,) = payload["members"]
    if member["selector"] != selector:
        raise ValueError("unexpected selector")
    return output.exit_code, payload, member


def packet(root, ref, *, gate_only=False, scratch=False):
    selector = str(ref)
    code, gate, member = measure(
        root,
        "lift gate",
        {
            "target_id": str(ref.target),
            "generation": True,
            "packet_diff": scratch and not gate_only,
        },
        selector,
    )
    pins = member["input_generation"]
    if (
        gate["diff_check"] != 0
        or any(stage.get("exit_code", 0) for stage in gate.get("stages", []))
        or gate["passed"] is not (code == 0)
        or member["exit_code"] != code
        or member["bytes"] != ("DIFFER" if code else "MATCH")
    ):
        raise ValueError("inconsistent native gate")
    for field in ("compiler", "target_inputs", "source"):
        if not re.fullmatch(
            ("v1:" if field == "compiler" else "") + "[a-f0-9]{64}", pins[field]
        ):
            raise ValueError("missing generation pin")
    if gate_only:
        return {
            "gate": member,
            "passed": gate["passed"],
            "diff_check": gate["diff_check"],
        }
    if not code:
        return {"gate": member}
    if scratch:
        status, diff = code, gate.get("packet_diff", {})
        if diff.get("selector") != selector:
            raise ValueError("missing pinned gate comparison")
    else:
        status, _, diff = measure(
            root,
            "lift asm-diff",
            {"passes": True, "context": 8, "limit": 256},
            selector,
        )
    source = diff["source"]
    if (
        status != 1
        or diff["byte_match"] is not False
        or diff["compiler"]["source_sha256"] != pins["source"]
        or not source.startswith("src/bof3/")
        or not source.endswith(".c")
        or hashlib.sha256(read_file(root, source, max_bytes=4 << 20)).hexdigest()
        != pins["source"]
    ):
        raise ValueError("missing partial evidence or source drift")
    return {"gate": member, "diff": diff}


def cited_siblings(root, source, selector):
    citations = re.findall(
        r"\b(emi/[a-z0-9_/-]+)(?: at |@)(0x[0-9a-fA-F]{8})\b", source
    )
    for target, address in list(dict.fromkeys(citations))[:4]:
        try:
            ref = parse_function_id(f"{target}@{address}")
            if str(ref) == selector:
                continue
            sibling = resolve_function(root, ref)
            if sibling.source and sibling.compiled_symbol:
                yield {
                    "target": target,
                    "address": address,
                    "source": str(sibling.source.relative_to(root)),
                    "symbol": sibling.compiled_symbol,
                }
        except (ValueError, OSError):
            continue


def pass_summary(passes):
    summary = {}
    evidence = {}
    for name, stage in passes.items():
        lines = stage.get("lines") or []
        operations = []
        in_note = False
        for row in lines if stage["available"] else ():
            text = row["text"]
            if text.startswith("("):
                in_note = False
            if "(expr_list:" in text:
                in_note = True
            if in_note:
                continue
            for match in re.finditer(
                r"\((ashift|ashiftrt|lshiftrt|mult|div|udiv|minus|truncate|sign_extend|zero_extend):"
                r"|(?<!\(call )(\(set )?\(mem(?:/[a-z]+)?:(\w+)|\((symbol_ref):",
                text,
            ):
                op = (
                    match[1]
                    or match[4]
                    or ("store:" if match[2] else "load:") + match[3]
                )
                operations.append([row["line"], op])
                evidence.setdefault(op, {}).setdefault(name, row["line"])
        summary[name] = dict(
            available=stage["available"],
            operations=operations
            if len(operations) <= 20
            else operations[:10] + operations[-10:],
            omitted_middle=max(0, len(operations) - 20),
            next_offset=stage.get("next_offset"),
        )
    return summary, evidence


REGISTER = re.compile(r"\b(?:zero|at|[vksat]\d|gp|sp|fp|ra)\b")
MEMORY_OP = {
    "lb": "load:QI",
    "lbu": "load:QI",
    "lh": "load:HI",
    "lhu": "load:HI",
    "lw": "load:SI",
    "sb": "store:QI",
    "sh": "store:HI",
    "sw": "store:SI",
}
COMPILER_OP = {
    **MEMORY_OP,
    "lui": "symbol_ref",
    "subu": "minus",
    "sll": "ashift",
    "sra": "ashiftrt",
    "srl": "lshiftrt",
    "mult": "mult",
    "div": "div",
    "divu": "udiv",
}


def hypotheses(rows, evidence):
    changes = [row for row in rows if row["differs"]]
    current = {row["current"]: row["index"] for row in changes if row["current"]}
    hints = {}

    def observe(kind, row, op):
        if kind not in hints and op in evidence:
            hints[kind] = dict(row=row["index"], first_pass_lines={op: evidence[op]})

    for row in changes:
        original, actual = row["original"] or "", row["current"] or ""
        target, _, lhs = original.partition(" ")
        emitted, _, rhs = actual.partition(" ")
        op = COMPILER_OP.get(emitted)
        if (
            emitted in MEMORY_OP
            and target in MEMORY_OP
            and target[0] == emitted[0]
            and target != emitted
            and lhs == rhs
        ):
            observe("width", row, op)
        if (
            emitted == "addiu"
            and target != emitted
            and rhs.split(",")[:1] == rhs.split(",")[1:2]
            and any(
                index < row["index"]
                and insn.startswith("lui " + rhs.partition(",")[0] + ",")
                for insn, index in current.items()
            )
        ):
            observe("address", row, "symbol_ref")
        if original in current and "(sp)" not in lhs:
            observe("ordering", row, COMPILER_OP.get(target))
        if original and REGISTER.sub("#", original) == REGISTER.sub("#", actual):
            observe("register", row, op)
    return hints


def suggested_variants(text, data, hints):
    from harness.commands.sweep_family import (
        VariantPlans,
        candidate_rejection,
        sweep_constraints,
    )

    from harness.common.lexicon import c_preprocessing_tokens
    from harness.match.sweep_receipts import token_fingerprint

    prior = data.get("prior_sources", {})
    shapes = {c_preprocessing_tokens(text): "baseline"}
    effects = sweep_constraints(text)
    ranked = {}
    for plan in select_forms(text, data["diff"], hints):
        if plan["name"] in ranked or len(json.dumps(plan, separators=(",", ":"))) > 512:
            continue
        plans = VariantPlans.model_validate([plan])
        name, rendered = next(plans.render(text))
        if prior and (
            hashlib.sha256(rendered.encode()).hexdigest() in prior
            or f"tokens:{token_fingerprint(rendered)}" in prior
        ):
            continue
        if not candidate_rejection(rendered, shapes, effects, name):
            ranked[name] = plans.model_dump(exclude_none=True)[0]
    return list(ranked.values())


def retain_snapshot(root, directory, source, pin):
    if not re.fullmatch(
        r"out/lift-batches/[\w-]+-attempt-[1-9]\d*", directory
    ) or not re.fullmatch(r"src/bof3/[\w/-]+\.c", source):
        raise ValueError("invalid snapshot destination")
    data = read_file(root, source, max_bytes=4 << 20)
    if hashlib.sha256(data).hexdigest() != pin:
        raise ValueError("source changed since final gate")
    path = Path(directory) / source
    if path.exists():
        if scratch_file(path) != data:
            raise ValueError("snapshot already holds a different generation")
    else:
        atomic_write(root, str(path), data, exclusive=True)
    return str(path)


def source_excerpt(text):
    parts = []
    start = 0
    for match in iter_c_lexemes(text):
        if match.group().startswith(("/*", "//")):
            parts.extend(
                (text[start : match.start()], " " + "\n" * match.group().count("\n"))
            )
            start = match.end()
    parts.append(text[start:])
    return "\n".join(
        f"{n}:{line}"
        for n, line in enumerate("".join(parts).splitlines(), 1)
        if line.strip()
    )


def build_parser():
    parser = argparse.ArgumentParser(prog="lift packet", description=__doc__)
    parser.add_argument("selector")
    parser.add_argument(
        "--experiment",
        type=json_object,
        help="Plan or inspect a deterministic partial experiment",
    )
    parser.add_argument(
        "--publication-review", help="Completed independent publication review run ID"
    )
    parser.add_argument("--sweep-limit", type=int, choices=range(1, 51), default=50)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument(
        "--gate-only",
        action="store_true",
        help="Verify retained source without collecting compiler passes.",
    )
    mode.add_argument(
        "--scratch",
        action="store_true",
        help="Save the packet under out/ and show a compact instruction comparison.",
    )
    parser.add_argument(
        "--probe-deadline",
        type=int,
        help="Assigned Unix deadline for the sweep command",
    )
    parser.add_argument(
        "--packet",
        type=Path,
        help="Build the measured report fields for this packet with --gate-only",
    )
    parser.add_argument(
        "--snapshot-dir", help="Assigned out/lift-batches attempt directory"
    )
    parser.add_argument(
        "--auto-report",
        action="store_true",
        help="Prepare final command for assigned automatic reporting",
    )
    parser.add_argument(
        "--retain-improvement",
        action="store_true",
        help="Allow automatic final reporting to retain a reviewed findings.variant basename.",
    )
    parser.add_argument(
        "--findings",
        type=json_object,
        help="Semantic findings for the assigned single-selector report",
    )
    parser.add_argument(
        "--prefill",
        action="store_true",
        help="Include lifter role context with the first packet",
    )
    mode.add_argument(
        "--source-line",
        type=int,
        help="Read the pinned source starting at this one-based line",
    )
    return parser


def fresh_residual(gate):
    evidence = gate["evidence"]
    mismatch = evidence.get("first_mismatch") or {}
    index = mismatch.get("original_index")
    original = mismatch.get("original") or "missing"
    current = mismatch.get("current") or "missing"
    residual = f"{gate['score']}% at instruction {index}: expected {original}, emitted {current}"
    return dict(
        residual=residual[:180],
        next_fix=residual[:180]
        if isinstance(index, int)
        and index >= 0
        and evidence.get("metadata", {}).get("status") == "agrees"
        else None,
    )


def finish_packet(root, args, baseline, data, history):
    source = (
        baseline["diff"]["source"] if "diff" in baseline else baseline["source_path"]
    )
    report = args.packet.with_name(
        f"measured-{data['gate']['input_generation']['source'][:12]}-{history['sweep_totals']['batches']}.json"
    )
    snapshot = None
    if args.snapshot_dir and not data["passed"]:
        snapshot = retain_snapshot(
            root,
            args.snapshot_dir,
            source,
            data["gate"]["input_generation"]["source"],
        )
    fields = dict(
        snapshot_path=snapshot,
        packet=str(args.packet),
        source_path=source,
        baseline=baseline["gate"]["input_generation"] if "gate" in baseline else None,
        baseline_evidence=baseline["gate"]["evidence"] if "gate" in baseline else None,
        final_gate=data,
        **history,
    )
    payload = json.dumps(fields, separators=(",", ":")).encode()
    if report.exists():
        if scratch_file(report) != payload:
            raise ValueError("measured report conflict")
    else:
        with report.open("xb") as stream:
            stream.write(payload)
    if not args.findings:
        data = dict(
            data,
            snapshot_path=snapshot,
            measured_report=str(report),
            sweep_totals=history["sweep_totals"],
        )
    candidates = {
        row["shape"]
        for row in history["measurements"]
        if row["match_percent"] > baseline["diff"]["instruction_count"]["match_percent"]
        and row["source_sha256"]
        and row.get("retained_sha256", row["source_sha256"])
        != fields["final_gate"]["gate"]["input_generation"]["source"]
    }
    cleaned = cleanup_generated(
        args.packet.parent,
        [
            b["id"]
            for b in history["sweep_batches"]
            if not b["failed"] and not b["unrun"]
        ],
        preserve=candidates,
    )
    if args.findings:
        data = lane_report(args.snapshot_dir, fields, report, args.findings)
        if fields["final_gate"]["passed"]:
            from harness.macros.packet import packet_report

            selector = fields["final_gate"]["gate"]["selector"]
            intake = packet_report(
                root, selector.split("@")[0], selector, brief=True, post_lift=True
            )
            if intake["route"] == "bof3-macro":
                data["macro_intake"] = intake
    if "promotion" in history:
        candidates.discard(history["promotion"]["variant"])
    data["review_candidates"] = len(candidates)
    data["cleaned_variants"] = cleaned
    return data


def save_packet(root, data, source=None, *, indent=None):
    output = root / "out"
    if output.is_symlink() or not output.is_dir():
        raise ValueError("expected a local out/ directory")
    scratch = Path(tempfile.mkdtemp(prefix="lane-", dir=output))
    path = scratch.relative_to(root) / "packet.json"
    if source is not None:
        with (scratch / "baseline.c").open("xb") as stream:
            stream.write(source)
    with path.open("x", encoding="utf-8") as stream:
        json.dump(data, stream, separators=(",", ":"), allow_nan=False, indent=indent)
    return path


def fresh_preflight(root, function, boundary, intake):
    from harness.common.process import run_command
    from harness.common.paths import target_manifest_relative, target_symbols_relative
    from harness.macros.packet import reviewed_range
    from harness.match._asm_resolve import extract_original_bytes

    ref = function.id
    target = ref.target.value
    manifest = function.manifest
    command = root / ".agents/skills/bof3-lift-loop/scripts/lift-preflight.py"
    result = run_command(["python3", command, str(ref)], cwd=root)
    if result.returncode:
        raise ValueError(f"fresh preflight failed: {result.stderr[-400:]}")
    report = json.loads(result.stdout)
    span = report["brief"]["reviewed_range"]
    if (
        report["errors"]
        or not span
        or span["kind"] != "asm"
        or span["symbol"] != boundary.name
        or report["selector"] != str(ref)
    ):
        raise ValueError(f"fresh preflight unavailable: {report['errors']}")
    words = re.findall(
        r"(?m)^\s*([0-9a-fA-F]+):\s+([0-9a-fA-F]{8})\s+([^\n]+)", report["disasm"]
    )
    original = extract_original_bytes(
        root / manifest.binary,
        address=ref.address,
        size=intake["size"],
        load_address=manifest.load_address,
    )
    if (
        len(words) * 4 != intake["size"]
        or any(
            int(offset, 16) != span["start"] + 4 * i
            for i, (offset, _, _) in enumerate(words)
        )
        or b"".join(int(word, 16).to_bytes(4, "little") for _, word, _ in words)
        != original
        or reviewed_range(root, function, "asm")[1]
        != (intake["original_sha256"], intake["size"])
    ):
        raise ValueError("preflight instructions disagree with reviewed range")
    family = re.sub(r"^world\d+$", "world", target.split("/")[1])
    seed = report["m2c"]
    try:
        seed = json.JSONDecoder().raw_decode(seed)[0]["seed"]
    except (ValueError, KeyError, TypeError):
        pass
    evidence = dict(
        symbol=boundary.name,
        offset=boundary.file_start,
        instruction_count=len(words),
        manifest=target_manifest_relative(target),
        splat=manifest.splat,
        symbols=target_symbols_relative(target),
        source_dir=f"src/bof3/{family}",
        instructions=[
            f"{ref.address + 4 * i:08X} {word} {op.strip()}"
            for i, (_, word, op) in enumerate(words)
        ],
        seed=seed,
        psyq=report["psyq"],
        caller_work=report["caller_work"],
        data_table_probe=report["brief"]["data_table_probe"],
    )
    return evidence


def final_request(ref, path, snapshot_dir):
    args = dict(selector=str(ref), gate_only=True, packet=str(path))
    if snapshot_dir:
        args["snapshot_dir"] = snapshot_dir
    return dict(action="lift packet", args=args)


def save_scratch(root, ref, data, snapshot_dir=None):
    manifest = load_manifest(root, str(ref.target))
    if manifest is None:
        raise ValueError(f"missing manifest for {ref.target}")
    diff = data["diff"]
    source = read_file(root, diff["source"], max_bytes=4 << 20)
    if hashlib.sha256(source).hexdigest() != data["gate"]["input_generation"]["source"]:
        raise ValueError("source drift before scratch creation")
    if snapshot_dir:
        data.update(retain_improvement=True, snapshot_dir=snapshot_dir)
    return manifest, source, save_packet(root, data, source, indent=0)


def main(argv=None):
    parser = build_parser()
    args = parser.parse_args(argv)
    if args.retain_improvement and not (
        args.auto_report or (args.gate_only and args.findings)
    ):
        parser.error("--retain-improvement requires automatic reporting")
    if args.publication_review and not (
        args.gate_only
        and args.retain_improvement
        and args.findings
        and args.findings.get("variant")
        and re.fullmatch(
            r"[0-9a-f]{8}(?:-[0-9a-f]{4}){3}-[0-9a-f]{12}", args.publication_review
        )
    ):
        parser.error("review requires one selected partial candidate")
    if args.findings and "variant" in args.findings and not args.retain_improvement:
        parser.error("findings.variant requires --retain-improvement")
    if args.auto_report and not (args.scratch and args.snapshot_dir):
        parser.error("--auto-report requires --scratch and --snapshot-dir")
    if args.findings is not None and not (
        args.findings and args.packet and args.snapshot_dir
    ):
        parser.error("--findings requires --packet and --snapshot-dir")
    if args.snapshot_dir and not re.fullmatch(
        r"out/lift-batches/[\w-]+-attempt-[1-9]\d*", args.snapshot_dir
    ):
        parser.error("invalid attempt directory")
    if args.experiment is not None and not args.auto_report:
        from harness.lift_experiments.service import experiment

        try:
            if (
                args.gate_only
                or args.findings
                or args.retain_improvement
                or args.auto_report
                or args.source_line is not None
            ):
                raise ValueError("experiment planning cannot publish or finalize")
            ref = parse_function_id(args.selector)
            path = args.packet
            if not path:
                data = packet(Path.cwd(), ref, scratch=True)
                if "diff" not in data:
                    raise ValueError("expected a partial selector")
                data["sweep_limit"] = args.sweep_limit
                data["experiment_deadline"] = args.probe_deadline
                data["experiment_hints"] = hypotheses(
                    data["diff"]["window"]["rows"],
                    pass_summary(data["diff"]["compiler"]["passes"])[1],
                )
                _, _, path = save_scratch(Path.cwd(), ref, data)
            emit_json(
                experiment(
                    Path.cwd(),
                    path,
                    args.experiment,
                    args.probe_deadline,
                    selector=str(ref),
                )
            )
            return 0
        except (ValueError, OSError, KeyError, TypeError) as error:
            parser.error(str(error))
    if args.packet and not args.gate_only and args.source_line is None:
        parser.error("packet requires gate_only or source_line")
    if args.source_line is not None and (
        not args.packet or args.source_line < 1 or args.findings is not None
    ):
        parser.error("source_line requires a packet and positive line number")
    try:
        root = Path.cwd()
        ref = parse_function_id(args.selector)
        function = resolve_function(root, ref)
        manifest = function.manifest
        boundary = parse_splat_layout(
            root / manifest.splat, manifest.load_address
        ).find_boundary_at(ref.address)
        if not boundary:
            raise ValueError("expected a reviewed function boundary")
        if (
            function.source is None
            and boundary.kind == "asm"
            and not args.packet
            and not args.gate_only
        ):
            from harness.macros.packet import packet_report

            intake = packet_report(root, ref.target.value, str(ref), brief=True)
            if args.auto_report and intake["route"] == "lift":
                if args.retain_improvement:
                    raise ValueError("retention requires an existing C baseline")
                evidence = fresh_preflight(root, function, boundary, intake)
                from harness.commands.fresh_lift import plan_fresh

                plan = plan_fresh(root, function, evidence)
                path = save_packet(
                    root, dict(intake, snapshot_dir=args.snapshot_dir, fresh_plan=plan)
                )
                if len(json.dumps(evidence)) > 12000:
                    evidence_path = path.with_name("preflight.json")
                    with evidence_path.open("x", encoding="utf-8") as stream:
                        json.dump(evidence, stream, indent=2)
                    evidence = dict(path=str(evidence_path), symbol=boundary.name)
                intake.update(
                    packet=str(path),
                    final_gate=final_request(ref, path, args.snapshot_dir),
                    preflight=evidence,
                    prefill="Preflight complete. Next and only action: call final_gate adding args.findings with fresh:{declarations, function, behavior}, hypotheses, symbols, types, residual, next_fix:null. Supply C89 strings, no include directives or metadata. bof3/bof3.h, filename, progress, manifest and Splat are managed automatically. Replace all M2C placeholders. Use the mapped function symbol. No discovery or manual edits.",
                )
            emit_json(intake)
            return 0
        if (
            args.packet
            and args.gate_only
            and args.findings
            and "fresh" in args.findings
        ):
            from harness.commands.fresh_lift import install

            baseline = json.loads(
                scratch_file(args.packet), object_pairs_hook=unique_object
            )
            if (
                args.retain_improvement
                or "variant" in args.findings
                or not args.snapshot_dir
                or (Path(args.snapshot_dir.rsplit("-attempt-", 1)[0] + ".md")).exists()
            ):
                raise ValueError(
                    "fresh installation requires a new report and no promotion"
                )
            _, history = sweep_history(args.packet, baseline)
            data, source = install(
                root, ref, baseline, args.snapshot_dir, args.findings, packet
            )
            baseline["source_path"] = source
            if not data["passed"]:
                args.findings.update(fresh_residual(data["gate"]))
            report = finish_packet(root, args, baseline, data, history)
            if "fresh_probe" in data:
                report["fresh_probe"] = data["fresh_probe"]
            if not data["passed"] and args.findings["next_fix"]:
                report["fresh_recovery"] = True
            report["next_action"] = "stop"
            emit_json(report)
            return 0
        if (
            boundary.kind != "c"
            or not function.source
            or (boundary.source and root / boundary.source != function.source)
        ):
            raise ValueError(f"inconsistent source claim and Splat boundary for {ref}")
        if args.source_line is not None:
            saved = json.loads(scratch_file(args.packet))
            name = saved["diff"]["source"]
            if saved["gate"]["selector"] != str(ref) or not re.fullmatch(
                r"src/bof3/[\w/-]+\.c", name
            ):
                raise ValueError("unexpected source or selector")
            content = read_file(root, name, max_bytes=4 << 20)
            if (
                hashlib.sha256(content).hexdigest()
                != saved["gate"]["input_generation"]["source"]
            ):
                raise ValueError("source drift")
            lines = content.decode().splitlines()
            start = args.source_line - 1
            if start >= len(lines):
                raise ValueError("source_line beyond end")
            end = min(len(lines), start + 60)
            while end > start + 1 and len(json.dumps(lines[start:end])) > 3400:
                end -= 1
            emit_json(
                dict(
                    source=name,
                    source_line=start + 1,
                    source_line_bounds=[1, len(lines)],
                    end_line=end,
                    lines=lines[start:end],
                    next_line=end + 1 if end < len(lines) else None,
                )
            )
            return 0
        if args.prefill:
            from harness.context.agent_profiles import lifter_section

            if not args.scratch:
                parser.error("prefill requires scratch")
            prefill = lifter_section(root, "Packet-first decisions")
        selected = args.findings and "variant" in args.findings
        data = (
            {}
            if args.packet
            else packet(root, ref, gate_only=args.gate_only, scratch=args.scratch)
        )
        exact = not args.packet and data["gate"]["bytes"] == "MATCH"
        if args.prefill and "diff" not in data:
            data["prefill"] = prefill
        if args.packet:
            baseline = json.loads(
                scratch_file(args.packet), object_pairs_hook=unique_object
            )
            if baseline.get("route") == "lift":
                from harness.macros.packet import reviewed_range

                if (
                    selected
                    or args.retain_improvement
                    or not args.findings
                    or baseline["selector"] != str(ref)
                    or baseline["snapshot_dir"] != args.snapshot_dir
                    or reviewed_range(root, function, "c")[1]
                    != (baseline["original_sha256"], baseline["size"])
                ):
                    raise ValueError("lift intake or original range changed")
                baseline["source_path"] = function.source.relative_to(root).as_posix()
            elif baseline["gate"]["selector"] != str(ref) or baseline["diff"][
                "selector"
            ] != str(ref):
                raise ValueError("packet selector mismatch")
            _, history = sweep_history(args.packet, baseline)
            if baseline.get(
                "retain_improvement", False
            ) is not args.retain_improvement or (
                args.retain_improvement
                and args.snapshot_dir != baseline["snapshot_dir"]
            ):
                raise ValueError("packet retention authorization mismatch")
            if args.findings:
                validate_findings(args.findings)
            if selected:
                with stable_sources(root):
                    live = packet(root, ref, gate_only=True)
                    row, original, updated = select_improvement(
                        root, ref, args, baseline, live, history
                    )
                    promotion = history["promotion"]
                    if not args.publication_review:
                        emit_json(
                            dict(
                                selector=str(ref),
                                route="review-gain",
                                packet=str(args.packet),
                                snapshot_dir=args.snapshot_dir,
                                source=baseline["diff"]["source"],
                                baseline_sha256=live["gate"]["input_generation"][
                                    "source"
                                ],
                                candidate=str(
                                    args.packet.parent / promotion["variant"]
                                ),
                                score=row["match_percent"],
                                baseline_score=live["gate"]["score"],
                                promotion=promotion,
                                findings=args.findings,
                                sweep_totals=history["sweep_totals"],
                            )
                        )
                        return 0
                    from harness.lift_experiments.review import PublicationDecision

                    PublicationDecision.verify(
                        root,
                        args.publication_review,
                        args.packet,
                        str(ref),
                        live["gate"]["input_generation"]["source"],
                        promotion,
                    )
                    promotion["review_run"] = args.publication_review
                    with installed_source(
                        root, baseline["diff"]["source"], original, updated
                    ):
                        code, _, member = measure(
                            root,
                            "lift gate",
                            {"target_id": str(ref.target), "generation_only": True},
                            str(ref),
                        )
                        pins = member["input_generation"]
                        if (
                            code
                            or pins["source"] != history["promotion"]["retained_sha256"]
                            or pins["compiler"]
                            != live["gate"]["input_generation"]["compiler"]
                        ):
                            raise ValueError("unexpected promotion generation")
                        data = packet(root, ref, gate_only=True)
                        verify_partial(data, pins, row)
                        data = finish_packet(root, args, baseline, data, history)
            elif (
                args.findings
                and "diff" in baseline
                and any(
                    row["effect"] == "exact" and row["source_sha256"]
                    for row in history["measurements"]
                )
            ):
                with (
                    stable_sources(root),
                    exact_progress(
                        root, ref, args.packet.parent, baseline, history
                    ) as digest,
                ):
                    data = packet(root, ref, gate_only=True)
                    pins = data["gate"]["input_generation"]
                    if digest is None:
                        if data["gate"] != baseline["gate"]:
                            raise ValueError("rejected exact candidate baseline drift")
                    elif (
                        not data["passed"]
                        or pins["source"] != digest
                        or pins["compiler"]
                        != baseline["gate"]["input_generation"]["compiler"]
                    ):
                        raise ValueError("exact progress verification failed")
                data = finish_packet(root, args, baseline, data, history)
            else:
                data = packet(root, ref, gate_only=True)
                if (
                    args.retain_improvement
                    and not data["passed"]
                    and data["gate"] != baseline["gate"]
                ):
                    raise ValueError(
                        "unselected partial differs from the measured baseline"
                    )
                data = finish_packet(root, args, baseline, data, history)
        retry = (
            retry_context(args.snapshot_dir, data)
            if args.auto_report and "diff" in data
            else None
        )
        if not args.scratch or "diff" not in data:
            if exact and not args.gate_only:
                selector = str(ref)
                target = str(ref.target)
                from harness.domain.target_units import authored_path

                source = resolve_function(root, ref).source
                if not source:
                    raise ValueError("exact selector has no source")
                authored = authored_path(manifest, source.relative_to(root).as_posix())
                from harness.domain.manifests import load_target_manifests

                catalog = load_target_manifests(root)
                owners = [
                    owner
                    for owner, other in catalog.items()
                    if authored
                    in (*other.target_sources, *other.sources, *other.support_sources)
                ]
                data.update(
                    route="bof3-namer",
                    source_owners=sorted(owners),
                    selector=selector,
                    target=target,
                    source_path=authored,
                    target_section=target
                    if authored != source.relative_to(root).as_posix()
                    else None,
                    source_sha256=hashlib.sha256(read_file(root, authored)).hexdigest(),
                    request=dict(
                        action="naming",
                        args=dict(
                            command="packet", target=target, selectors=[selector]
                        ),
                    ),
                )
            emit_json(data)
            return 0
        data["sweep_limit"] = args.sweep_limit
        data["compiler_evidence"] = compiler_observations(data["diff"])
        if args.experiment is not None:
            data["experiment_deadline"] = args.probe_deadline
            data["experiment_hints"] = hypotheses(
                data["diff"]["window"]["rows"],
                pass_summary(data["diff"]["compiler"]["passes"])[1],
            )
        manifest, source, path = save_scratch(
            root, ref, data, args.snapshot_dir if args.retain_improvement else None
        )
        diff = data["diff"]
        text = source.decode("utf-8")
        types = read_file(root, "include/base/types.h", max_bytes=1 << 20).decode()
        used = set(re.findall(r"\b[su](?:8|16|32|64)\b", text))
        passes, evidence = pass_summary(diff["compiler"]["passes"])
        hints = hypotheses(diff["window"]["rows"], evidence)
        summary = dict(
            sweep_limit=args.sweep_limit,
            first_pass_evidence=hints,
            source_line_bounds=[1, len(text.splitlines())],
            packet=str(path),
            base_types={
                alias: " ".join(value.split())
                for value, alias in re.findall(
                    r"^typedef\s+([^;\n]+?)\s+([su]\d+);", types, re.M
                )
                if alias in used
            },
            function=diff["function"],
            source_text=source_excerpt(text) if len(source) <= 32768 else None,
            source_page=dict(
                action="lift packet",
                args=dict(selector=str(ref), packet=str(path), source_line=1),
            ),
            declarations=[
                f"{i}:{line.strip()[:90]}"
                for i, line in enumerate(text.splitlines(), 1)
                if line.lstrip().startswith(("extern ", "typedef "))
            ][:6],
            sizes=[diff["original_size"], diff["current_size"]],
            final_gate=final_request(ref, path, args.snapshot_dir),
            selector=data["gate"]["selector"],
            source=diff["source"],
            source_sha256=data["gate"]["input_generation"]["source"],
            private_headers=manifest.headers,
            project_headers=[
                f"include/{name}"
                for name in re.findall(r'^#include\s+"([\w/.-]+)"', text, re.M)
                if ".." not in name
                and not name.startswith("/")
                and (root / "include" / name).is_file()
            ][:6],
            symbols=str(target_symbols_path(root, manifest.id).relative_to(root)),
            sweep=dict(
                action="lift family",
                args=dict(packet=str(path), probe_deadline=args.probe_deadline),
            ),
            variants="Choose hypotheses from matching knowledge and measurements. Add variants:[{name,probe,edits:[{start,end,replacement}]}] to sweep.args. Disjoint pinned lines (1-based inclusive); no labels or final newline. Preserve accesses, sequencing and arithmetic.",
            gate=data["gate"]["bytes"],
            instructions=diff["instruction_count"],
            first=diff["first_mismatch"],
            cited_siblings=list(cited_siblings(root, text, data["gate"]["selector"])),
            passes=passes,
            rows=[
                f"{r['index']} {r['original'] or '∅'}"
                + (f" -> {r['current'] or '∅'}" if r["differs"] else "")
                for r in diff["window"]["rows"][:64]
            ],
            next_offset=diff["window"]["next_offset"],
            extra_packet_rows=max(0, len(diff["window"]["rows"]) - 64),
        )
        evidence = data["compiler_evidence"]
        if "probe_feedback" in data:
            summary["probe_feedback"] = data["probe_feedback"]
        summary["trace"] = dict(list(evidence["trace"].items())[:20])
        summary["targets"] = dict(list(evidence["targets"].items())[:32])
        summary["variants"] += (
            " Each variant requires probe:{line,stage,cause,fix,why}. Cite trace source line"
            " (0 only if empty; R/W=read/write, both=shared operations). Earliest supported"
            " stage: rtl, cse (observed change), or emitted (later/unknown). Cause: allocation,"
            " scheduling, lowering or aliasing. fix=int key from targets, NOT an aligned row index; why=12-180 chars"
            " linking evidence to predicted effect. Dumps are current build only."
        )
        if args.retain_improvement:
            summary["final_gate"]["args"]["retain_improvement"] = True
            summary["variants"] += (
                " Optional findings.variant: reviewed improved_candidates basename."
            )
        if "campaign_memory" in data:
            summary["campaign_memory"] = data["campaign_memory"]
            summary["variants"] += (
                " Each equivalent_shapes group emitted the same assembly in prior campaigns."
                " Avoid those approaches. Vary independent causes across probes and predict"
                " a new instruction effect before revisiting a group."
            )
        if args.experiment is not None:
            from harness.lift_experiments.service import experiment

            planned = experiment(
                root, path, args.experiment, args.probe_deadline, selector=str(ref)
            )
            summary["plan"] = planned["plan"]
            summary["candidate_ids"] = [c["identity"] for c in planned["candidates"]]
            summary["inspect_plan"] = dict(
                action="lift packet",
                args=dict(
                    selector=str(ref),
                    packet=str(path),
                    experiment={},
                    probe_deadline=args.probe_deadline,
                ),
            )
            summary["variants"] = (
                "Inspect the plan or add proposals through inspect_plan.args.experiment. Submit lift family with experiment:{plan,candidates:[IDs]}. Reinspect after every batch. If no eligible work remains, report the evidence blocker."
            )
        if retry:
            summary["retry"] = retry
            summary.pop("cited_siblings")
        if args.prefill:
            summary["prefill"] = prefill
        cited = {hint["row"] for hint in hints.values()}
        summary["focus"] = [
            [r["index"], r["original"], r["current"]]
            for r in diff["window"]["rows"]
            if r["index"] in cited
            or (
                r["differs"]
                and r["original"]
                and r["current"]
                and r["original"].split()[0] != r["current"].split()[0]
            )
        ][:6]
        if args.prefill and summary["source_text"] and len(summary["rows"]) > 30:
            summary["rows"] = [line for line in summary["rows"] if " -> " in line]
            summary["changed_rows_only"] = True

        def fits():
            return len(json.dumps(summary, separators=(",", ":"))) < (
                18000 if args.prefill else 3700
            )

        summary["omitted"] = []
        for field in (
            "declarations",
            "cited_siblings",
            "first",
            "sizes",
            "passes",
            "rows",
            "source_text",
            "private_headers",
            "project_headers",
            "focus",
        ):
            if fits():
                break
            if summary.get(field):
                summary["omitted"].append(field)
                summary[field] = None
        if retry:
            for key in (
                "same_assembly",
                "closed_shapes",
                "previous_attempts",
                "misses",
                "best",
            ):
                if fits():
                    break
                summary["omitted"].append(f"retry.{key}")
                retry.pop(key, None)
        if not fits():
            summary["trace"] = dict(list(summary["trace"].items())[:4])
            summary["targets"] = dict(list(summary["targets"].items())[:3])
        if not fits() and "campaign_memory" in summary:
            summary["omitted"].append("campaign_memory.equivalent_shapes")
            summary["campaign_memory"].pop("equivalent_shapes")
        if not fits():
            summary["trace"] = dict(list(summary["trace"].items())[:1])
            summary["targets"] = dict(list(summary["targets"].items())[:1])
        if not fits():
            raise ValueError(f"packet summary exceeds limit; full evidence: {path}")
        emit_json(summary)
        return 0
    except (OSError, ValueError, KeyError, TypeError) as error:
        parser.error(str(error))


if __name__ == "__main__":
    main()
