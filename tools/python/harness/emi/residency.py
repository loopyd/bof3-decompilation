"""Validate reviewed game-code load relationships against original payloads."""

from __future__ import annotations

from harness.common.paths import EXTRACTED_ROOT

from collections.abc import Callable, Mapping, Sequence
from dataclasses import asdict
from harness.common.models import HarnessRecord, dataclass
import hashlib
import json
from pathlib import Path
from typing import Literal

from harness.domain.ids import normalize_target_id
from harness.domain.manifests import GameResidency, ResidentImage, TargetManifest
from harness.domain.psx import is_psx_exe, payload_for, validate_psx_header

from .catalog_verify import resolve_shipped_entry


_SCHEMA = "bof3.game-residency/v1"


@dataclass(frozen=True)
class ResidencyResult(HarnessRecord):
    declaration: GameResidency
    supplier: str | None
    status: Literal["validated", "stale", "ambiguous"]
    inputs: tuple[tuple[str, str], ...]
    reason: str = ""


def _match_image(root, read, manifest: TargetManifest, identity: ResidentImage) -> None:
    if (
        identity.disc_id != manifest.disc_id
        or identity.load_address != manifest.load_address
        or normalize_target_id(identity.disc_id).value != manifest.id.value
        or manifest.id.kind != manifest.kind
    ):
        raise ValueError("shipped target or load address changed")
    binary = read(manifest.binary)
    if is_psx_exe(binary):
        validate_psx_header(binary, manifest.load_address, binary_name=manifest.binary)
    payload = payload_for(binary, manifest.load_address, binary_name=manifest.binary)
    digest = hashlib.sha256(binary[payload.binary_offset :]).hexdigest()
    if (digest, payload.payload_size) != (identity.payload_sha256, identity.size):
        raise ValueError("original payload digest or extent changed")
    if manifest.id.kind == "emi":
        shipped = resolve_shipped_entry(root, identity.disc_id, read_input=read)
        if shipped["payload_kind"] != "ram" or (
            shipped["sha256"],
            shipped["load_address"],
            shipped["size"],
        ) != (digest, identity.load_address, identity.size):
            raise ValueError(
                "original EMI catalog entry does not match the declared image"
            )


def _verify_executable_overlay(row, evidence, manifests, read):
    """Require the entire caller image to fit in a reviewed executable data range."""
    from harness.domain.layout import parse_splat_text

    loader = manifests.get(evidence.get("loader"))
    if (
        loader is None
        or loader.disc_id != row.supplier.disc_id
        or evidence["method"] != "loader-review"
        or evidence.get("loader") != loader.id.value
        or row.context != "all-loads"
        or loader.kind != "executable"
        or loader.load_address != row.supplier.load_address
        or not evidence.get("extent_sha256")
    ):
        raise ValueError("overlapping caller lacks a reviewed executable load map")
    layout = parse_splat_text(
        read(loader.splat).decode(), loader.load_address, origin=loader.splat
    )
    region = layout.find_containing_boundary(row.caller.load_address)
    routine = layout.find_boundary_at(row.supplier_address)
    if (
        not region
        or region.kind != "bin"
        or region.source
        or not region.virtual_end
        or not region.virtual_start
        <= row.caller.load_address
        < row.caller.load_address + row.caller.size
        <= region.virtual_end
        or not routine
        or not routine.is_function
        or not routine.virtual_end
        or not row.supplier.load_address
        <= routine.virtual_start
        < routine.virtual_end
        <= row.supplier.load_address + row.supplier.size
        or routine.virtual_start < row.caller.load_address + row.caller.size
        and routine.virtual_end > row.caller.load_address
    ):
        raise ValueError("caller or supplier extends beyond the reviewed load ranges")


def _validate_evidence(
    data: bytes, row: GameResidency, manifests, input_digest, read
) -> None:
    if hashlib.sha256(data).hexdigest() != row.evidence_sha256:
        raise ValueError("reviewed residency evidence digest changed")
    evidence = json.loads(data)
    expected = {
        "schema": _SCHEMA,
        "caller": asdict(row.caller),
        "supplier": asdict(row.supplier),
        "caller_address": row.caller_address,
        "supplier_address": row.supplier_address,
        "context": row.context,
    }
    if (
        not isinstance(evidence, dict)
        or any(evidence.get(key) != value for key, value in expected.items())
        or evidence.get("method") not in ("loader-review", "runtime-review")
        or not isinstance(evidence.get("observation"), str)
        or not evidence["observation"].strip()
        or not isinstance(evidence.get("review"), str)
        or not evidence["review"].strip()
    ):
        raise ValueError(
            "reviewed residency evidence does not bind the images, sites and context"
        )
    if (
        row.caller.load_address
        <= row.supplier_address
        < row.caller.load_address + row.caller.size
    ):
        raise ValueError(
            "declared payloads overlap at the caller site or supplier entry"
        )
    if (
        row.supplier.load_address
        <= row.caller_address
        < row.supplier.load_address + row.supplier.size
    ):
        _verify_executable_overlay(row, evidence, manifests, read)
    if evidence["method"] == "loader-review":
        # Entry digests alone cannot detect changed load order or loader code.
        loader = manifests.get(evidence.get("loader"))
        if loader is None or loader.kind != "executable":
            raise ValueError("missing reviewed executable loader")
        paths = {loader.binary}
        for image in (row.caller, row.supplier):
            if normalize_target_id(image.disc_id).kind == "emi":
                paths.add(f"{EXTRACTED_ROOT}/" + image.disc_id.split("#")[0])
        if evidence.get("loader_inputs") != {
            path: input_digest(path) for path in sorted(paths)
        }:
            raise ValueError("reviewed loader or archive changed")


def verify_game_residency(
    root: Path,
    caller: TargetManifest,
    manifests: Mapping[str, TargetManifest],
    transfers: Sequence[tuple[int, int]],
    *,
    read_input: Callable[[str], bytes],
    context: str | None,
) -> tuple[ResidencyResult, ...]:
    """Validate matching declarations; the caller owns a guarded input view."""
    if not caller.game_residency:
        return ()
    sites = set(transfers)
    universal = {
        (row.caller_address, row.supplier_address): row.supplier
        for row in caller.game_residency
        if row.context == "all-loads"
    }
    conflicts = {
        (row.caller_address, row.supplier_address)
        for row in caller.game_residency
        if (row.caller_address, row.supplier_address) in universal
        and universal[(row.caller_address, row.supplier_address)] != row.supplier
    }
    by_disc = {}
    for manifest in manifests.values():
        by_disc.setdefault(manifest.disc_id, []).append(manifest)
    results = []
    loader_digests = {}
    verified_images = {}
    for row in caller.game_residency:
        site = row.caller_address, row.supplier_address
        if site not in sites or not (
            site in conflicts
            or row.context in (context, "all-loads")
            or (site in universal and context in (None, "all-loads"))
        ):
            continue
        candidates = by_disc.get(row.supplier.disc_id, [])
        if site in conflicts:
            results.append(
                ResidencyResult(
                    row,
                    candidates[0].id.value if len(candidates) == 1 else None,
                    "ambiguous",
                    (),
                    "conflicting suppliers overlap an all-loads declaration",
                )
            )
            continue
        if len(candidates) != 1:
            results.append(
                ResidencyResult(
                    row,
                    None,
                    "ambiguous" if candidates else "stale",
                    (),
                    "supplier identity is not unique or no longer exists",
                )
            )
            continue
        supplier = candidates[0]
        inputs = {}

        def read(path):
            data = read_input(path)
            inputs[path] = hashlib.sha256(data).hexdigest()
            return data

        # All transfers in this query share the caller's guarded input view.
        # Keep the evidence attached to each site even on a cache hit.
        def check_image(manifest, identity):
            if identity not in verified_images:
                paths = {}

                def read_image(path):
                    data = read(path)
                    paths[path] = inputs[path]
                    return data

                _match_image(root, read_image, manifest, identity)
                verified_images[identity] = paths
            inputs.update(verified_images[identity])

        def loader_digest(path):
            if path not in loader_digests:
                read(path)
                loader_digests[path] = inputs[path]
            inputs[path] = loader_digests[path]
            return inputs[path]

        try:
            check_image(caller, row.caller)
            check_image(supplier, row.supplier)
            _validate_evidence(read(row.evidence), row, manifests, loader_digest, read)
        except (OSError, ValueError, TypeError) as error:
            results.append(
                ResidencyResult(
                    row, supplier.id.value, "stale", tuple(inputs.items()), str(error)
                )
            )
        else:
            results.append(
                ResidencyResult(
                    row, supplier.id.value, "validated", tuple(inputs.items())
                )
            )
    return tuple(results)
