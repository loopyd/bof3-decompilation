"""Materialize reviewed executable payloads and EMI images for a checkout."""

from __future__ import annotations

from pathlib import Path

from harness.common.files import atomic_write, read_file
from harness.common.logging import emit_json
from harness.common.models import FrozenHarnessModel
from harness.common.paths import OUT_ROOT
from harness.domain.manifests import TargetManifest, load_target_manifests
from harness.domain.psx import is_psx_exe, payload_for, validate_psx_header
from harness.emi.catalog import load_catalog
from harness.emi.catalog_bootstrap import materialize_reviewed_targets


class TargetImages(FrozenHarnessModel):
    root: Path
    force: bool = False

    def _payload(self, manifest: TargetManifest) -> tuple[bytes, bytes]:
        extracted = self.root / OUT_ROOT / "extracted"
        source = (extracted / manifest.disc_id).resolve()
        if not source.is_relative_to(extracted) or not source.is_file():
            raise FileNotFoundError(
                f"missing extracted executable for {manifest.id}: {source}"
            )
        original = read_file(self.root, source.relative_to(self.root).as_posix())
        if original is None or not is_psx_exe(original):
            raise ValueError(f"missing PS-X EXE header: {source}")
        validate_psx_header(
            original, manifest.load_address, binary_name=manifest.disc_id
        )
        bounds = payload_for(
            original, manifest.load_address, binary_name=manifest.disc_id
        )
        return original, original[bounds.binary_offset :]

    def materialize(self) -> list[Path]:
        images = []
        pending = []
        for manifest in load_target_manifests(self.root).values():
            if manifest.kind != "executable":
                continue
            original, payload = self._payload(manifest)
            name = str(manifest.binary)
            current = read_file(self.root, name, missing_ok=True)
            if current != payload:
                if current is not None and current != original and not self.force:
                    raise ValueError(
                        f"normalized binary differs from {manifest.disc_id}: {name}; "
                        "inspect it before explicitly forcing replacement"
                    )
                pending.append((name, payload, current))
            images.append(self.root / name)
        for name, payload, current in pending:
            quarantine = atomic_write(self.root, name, payload, expected=current)
            if quarantine is not None:
                emit_json(
                    {
                        "event": "retained-previous-binary",
                        "name": name,
                        "quarantine": str(quarantine),
                    }
                )
        images.extend(
            materialize_reviewed_targets(
                root=self.root, catalog=load_catalog(self.root)
            )
        )
        return images
