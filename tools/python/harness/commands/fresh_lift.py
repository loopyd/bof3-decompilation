"""Install a single reviewed C candidate with its source claim and Splat placement."""

from hashlib import sha256
from pathlib import Path
from tempfile import TemporaryDirectory
from harness.build.compilation import compile_object
from harness.match._asm_link import function_bytes_match
from harness.match._asm_resolve import extract_original_bytes
from harness.domain.symbols import load_target_bindings
import re
import tomllib

from harness.common.files import read_file
from harness.common.lease import acquire_writer, wait_for_writer
from harness.common.paths import target_manifest_relative, target_symbols_relative
from harness.domain.functions import parse_function_records
from harness.domain.registry import resolve_function
from harness.macros.packet import reviewed_range
from harness.match.sweep_receipts import validate_findings
from harness.naming.combined import CombinedEdit, publish_combined


def _inputs(root, fn):
    target = fn.id.target.value
    return {
        path: read_file(root, path)
        for path in (
            target_manifest_relative(target),
            fn.manifest.splat,
            target_symbols_relative(target),
        )
    }


def _pin(inputs):
    return {path: sha256(data).hexdigest() for path, data in inputs.items()}


def plan_fresh(root, fn, evidence):
    symbol = fn.compiled_symbol
    if not symbol or not re.fullmatch(r"[A-Za-z_]\w*", symbol):
        raise ValueError("fresh lift requires a mapped C symbol")
    folder = evidence["source_dir"]
    if not re.fullmatch(r"src/bof3/[\w-]+", folder):
        raise ValueError("invalid fresh source class")
    return dict(folder=folder, symbol=symbol, inputs=_pin(_inputs(root, fn)))


def _render(fn, proposal, progress):
    if (
        not isinstance(proposal, dict)
        or set(proposal) != {"declarations", "function", "behavior"}
        or not all(isinstance(v, str) for v in proposal.values())
    ):
        raise ValueError("fresh requires declarations, function and behavior strings")
    behavior = proposal["behavior"].strip()
    if (
        not behavior
        or len(behavior) > 600
        or any(c in behavior for c in ("\n", "\r", "*/", "/*", "@", "\x00"))
    ):
        raise ValueError("supply a single-line behavior without metadata")
    declarations, body = proposal["declarations"].strip(), proposal["function"].strip()
    text = declarations + "\n" + body
    if len(text) > 32000 or re.search(
        r"#|\b(?:M2C_\w*|asm|__asm__?|REGISTER_PIN|CLOBBER_\w*|barrier)\b|@(behavior|status|match|residual)|\x00",
        text,
    ):
        raise ValueError(
            "use ordinary C89 without directives, matching aids or M2C placeholders"
        )
    if re.search(r"[{}]", declarations) or "@source" in body:
        raise ValueError("supply declarations and one untagged function separately")
    source = f'#include "bof3/bof3.h"\n\n{declarations}\n\n/* @source 0x{fn.id.address:08X}\n * @behavior {behavior}\n{progress} */\n{body}\n'
    (record,) = parse_function_records(source)
    if (
        record.address != fn.id.address
        or record.kind != "function"
        or record.spelling != fn.compiled_symbol
        or source[record.implementation_end :].strip()
    ):
        raise ValueError("expected only the mapped function definition")
    return source.encode()


def _probe(root, fn, original, draft, source):
    draft.write_bytes(source)
    obj = draft.with_suffix(".o")
    built = compile_object(root, draft, obj)
    if built.returncode:
        raise ValueError(f"fresh C rejected: {built.stderr[-500:]}")
    return function_bytes_match(
        obj,
        function_name=fn.compiled_symbol,
        address=fn.id.address,
        size=len(original),
        original_bytes=original,
        canonical_bindings=load_target_bindings(root, fn.manifest),
    )


def install(root, ref, baseline, snapshot, findings, gate):
    validate_findings(findings)
    proposal = findings.pop("fresh")
    if (
        baseline.get("route") != "lift"
        or baseline.get("selector") != str(ref)
        or baseline.get("snapshot_dir") != snapshot
    ):
        raise ValueError("fresh packet identity changed")
    with wait_for_writer(), acquire_writer(root):
        fn = resolve_function(root, ref)
        boundary, identity = reviewed_range(root, fn, "asm")
        if (
            fn.source
            or not fn.compiled_symbol
            or fn.compiled_symbol != boundary.name
            or identity != (baseline["original_sha256"], baseline["size"])
        ):
            raise ValueError("fresh boundary changed")
        before = _inputs(root, fn)
        family = re.sub(r"^world\d+$", "world", ref.target.value.split("/")[1])
        plan = plan_fresh(root, fn, dict(source_dir=f"src/bof3/{family}"))
        if baseline.get("fresh_plan") != plan or plan["inputs"] != _pin(before):
            raise ValueError("fresh inputs or destination changed; request new intake")
        from harness.common.paths import leaf_stat

        stem = f"{plan['folder']}/{plan['symbol']}"
        path = next(
            (
                f"{stem}{suffix}.c"
                for suffix in ["", *range(2, 1000)]
                if leaf_stat(root, f"{stem}{suffix}.c") is None
            ),
            None,
        )
        if not path:
            raise ValueError("no free source filename")
        manifest = target_manifest_relative(ref.target.value)
        splat = fn.manifest.splat
        source = _render(fn, proposal, "")
        text = before[manifest].decode()
        claims = tomllib.loads(text).get("sources", [])
        text, count = re.subn(
            r"(?m)^sources\s*=\s*\[", lambda m: m[0] + f'\n    "{path}",', text
        )
        text = text.replace(f'"{path}",]', f'"{path}",\n]')
        if count != 1 or tomllib.loads(text)["sources"] != [path, *claims]:
            raise ValueError("unsupported source claim format")
        pattern = rf"(?m)^( +)- asm\n\1- {re.escape(fn.compiled_symbol)}$"
        behavior = proposal["behavior"].strip().replace("'", "''")

        def placement(m):
            indent = m[1]
            return "\n".join(
                indent + "- " + v
                for v in (
                    "c",
                    fn.compiled_symbol,
                    f"'@source: {path}'",
                    f"'@behavior: {behavior}'",
                )
            )

        layout, count = re.subn(pattern, placement, before[splat].decode())
        if count != 1:
            raise ValueError("expected one reviewed asm placement")
        original = extract_original_bytes(
            root / fn.manifest.binary,
            address=ref.address,
            size=identity[1],
            load_address=fn.manifest.load_address,
        )
        with TemporaryDirectory(dir=root / "out", prefix="fresh-") as temp:
            draft = Path(temp) / "candidate.c"
            exact, _ = _probe(root, fn, original, draft, source)
        progress = (
            " * @status exact\n * @match 100.00\n * @residual none\n"
            if exact
            else " * @status partial\n * @match unavailable\n * @residual native mismatch\n"
        )
        final = _render(fn, proposal, progress)
        before[path] = None
        after = {**before, path: final, manifest: text.encode(), splat: layout.encode()}
        verified = {}

        def confirm():
            data = gate(root, ref, gate_only=True)
            result = data["gate"]
            if (
                data["passed"] != exact
                or result["evidence"]["metadata"]["status"] != "agrees"
                or result["input_generation"]["source"] != sha256(final).hexdigest()
            ):
                raise ValueError("fresh progress verification failed")
            verified.update(data)

        publish_combined(
            root,
            CombinedEdit(before, after, {}, ()),
            verify_current=lambda: None,
            verify_final=confirm,
        )
    return verified, path
