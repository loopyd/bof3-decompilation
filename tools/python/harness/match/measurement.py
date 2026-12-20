"""Live target-local comparison and optional diagnostic bundle publication."""

from __future__ import annotations

from pathlib import Path

from harness.common.io import repo_layout
from harness.common.models import FrozenHarnessModel
from harness.common.paths import OUT_ROOT
from harness.domain.ids import FunctionId
from harness.domain.manifests import TargetManifest
from harness.domain.tags import count_function_metadata
from harness.domain.symbols import load_target_bindings
from harness.match._asm_diff_payload import AsmDiffRequest
from harness.match.grouped import compare_selected_members
from harness.match.asm_diff import match_target_source
from harness.match.bundle import write_bundle


class NativeMeasurement(FrozenHarnessModel):
    root: Path
    function: FunctionId
    manifest: TargetManifest
    source: Path

    def measure_unit(self, functions: list[FunctionId]) -> dict[int, dict]:
        """Measure one translation unit and publish one diagnostic bundle per selector."""
        target = self.manifest.id.value
        if (
            not functions
            or self.function not in functions
            or any(f.target.value != target for f in functions)
        ):
            raise ValueError("measurement selectors and manifest targets differ")
        if len(functions) == 1:
            return {self.function.address: self.run(diagnostics=True)}
        bindings = load_target_bindings(self.root, self.manifest)
        requests = [
            AsmDiffRequest(
                source_path=self.source,
                address=f.address,
                binary_path=self.root / self.manifest.binary,
                load_address=self.manifest.load_address,
                output_root=self.root / OUT_ROOT / "asm-diff",
                canonical_bindings=bindings,
                section_placements=self.manifest.section_placements.get(f.address, ()),
                diagnostics=True,
                manifests={target: self.manifest},
            )
            for f in functions
        ]
        results = compare_selected_members(requests, layout=repo_layout(self.root))
        if set(results) != {f.address for f in functions}:
            raise ValueError("incomplete measurement result")
        for payload in results.values():
            write_bundle(
                self.root,
                payload,
                target=target,
                directory=Path(payload["outputs"]["directory"]) / "asm-differ",
            )
        return results

    def run(self, *, diagnostics: bool, image_evidence: bool = False) -> dict:
        target = self.function.target.value
        if self.manifest.id.value != target:
            raise ValueError("measurement selector and manifest targets differ")
        grouped = count_function_metadata(self.source.read_text(encoding="utf-8")) > 1
        if grouped and image_evidence:
            raise ValueError(
                "function-image evidence requires an ordinary single-function source"
            )
        payload = match_target_source(
            self.root,
            self.manifest,
            self.function.address,
            self.source,
            diagnostics=diagnostics,
            image_evidence=image_evidence,
        )
        if diagnostics:
            directory = (
                Path(payload["outputs"]["directory"]) / "asm-differ"
                if grouped
                else None
            )
            write_bundle(self.root, payload, target=target, directory=directory)
        return payload
