"""Measure private candidate images through the canonical member comparison paths."""

from __future__ import annotations

from contextlib import closing
from hashlib import sha256
from pathlib import Path

from harness.build.candidate import CandidateInput
from harness.build.compilation import configured_command
from harness.build.dependencies import IncludeSnapshot
from harness.build.dispatch import prepare_dispatch
from harness.build.driver import execute_compiler
from harness.common.files import read_file
from harness.common.io import repo_layout
from harness.domain.ids import FunctionId
from harness.domain.registry import resolve_function
from harness.domain.symbols import load_target_bindings
from harness.domain.tags import count_function_metadata
from harness.match._asm_diff_payload import AsmDiffRequest
from harness.match._asm_diff_run import _asm_diff_compare, _asm_diff_resolve
from harness.match.asm_diff import run_asm_diff_one
from harness.match.grouped import compare_selected_members


def measure(
    root: Path, ref: FunctionId, candidate: CandidateInput | None = None
) -> dict:
    fn = resolve_function(root, ref)
    source = fn.source
    manifest = fn.manifest
    if source is None:
        raise ValueError("no owned candidate source")
    layout = repo_layout(root)
    request = AsmDiffRequest(
        source_path=source,
        address=ref.address,
        binary_path=root / manifest.binary,
        load_address=manifest.load_address,
        output_root=candidate.directory if candidate else root / "out/asm-diff",
        canonical_bindings=load_target_bindings(root, manifest),
        section_placements=manifest.section_placements.get(ref.address, ()),
        image_evidence=True,
        manifests={ref.target.value: manifest},
    )
    if candidate is None:
        return run_asm_diff_one(request, layout=layout)
    output = candidate.directory / "candidate.o"
    candidate.verify(root, source, output)
    if count_function_metadata(candidate.image.decode_text()) > 1:
        return compare_selected_members([request], layout=layout, candidate=candidate)[
            ref.address
        ]
    resolved = _asm_diff_resolve(layout, request, manifests=request.manifests)
    resolved["object_path"] = output
    args, _ = configured_command(root, source, output)
    with (
        closing(
            prepare_dispatch(root, args[1:], configured=True, candidate=candidate)
        ) as dispatch,
        closing(
            IncludeSnapshot(
                root,
                source,
                image=candidate.image,
                forced=tuple(
                    Path(item["path"]) for item in dispatch.state["forced_inputs"]
                ),
            )
        ) as includes,
    ):
        includes.validate()
        code, receipt = execute_compiler(root, args[1:], dispatch=dispatch)
        if code or not receipt:
            raise ValueError("candidate compilation failed")
        dispatch.validate()
        obj = sha256(read_file(root, output.relative_to(root).as_posix())).digest()
        result = _asm_diff_compare(
            layout, request, resolved, manifests=request.manifests
        )
        if obj != sha256(read_file(root, output.relative_to(root).as_posix())).digest():
            raise ValueError("candidate object changed")
        dispatch.validate()
        includes.validate()
        return result


def verify_baseline(root, ref):
    source = resolve_function(root, ref).source
    content = read_file(root, source.relative_to(root).as_posix(), max_bytes=4 << 20)
    pin = sha256(content).hexdigest()
    live = measure(root, ref)
    candidate = CandidateInput.stage(root, source, content, pin)
    isolated = measure(root, ref, candidate)
    for key in (
        "address",
        "original_size",
        "current_size",
        "function_image",
        "instruction_count",
        "byte_match",
    ):
        if live[key] != isolated[key]:
            raise ValueError(f"isolated baseline differs: {key}")
    candidate.verify(root, source, candidate.directory / "candidate.o")
    return isolated
