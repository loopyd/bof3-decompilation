"""Live target-local comparison and optional diagnostic bundle publication."""

from __future__ import annotations

from pathlib import Path

from harness.common.models import FrozenHarnessModel
from harness.domain.ids import FunctionId
from harness.domain.manifests import TargetManifest
from harness.domain.tags import count_function_metadata
from harness.match.asm_diff import match_target_source
from harness.match.bundle import write_bundle


class NativeMeasurement(FrozenHarnessModel):
    root: Path
    function: FunctionId
    manifest: TargetManifest
    source: Path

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
