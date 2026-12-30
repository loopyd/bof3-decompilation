"""TOML-backed target manifests."""

from __future__ import annotations

from harness.domain.psx import CACHED_SEGMENT, RAM_END
from dataclasses import field
from harness.common.models import HarnessRecord, dataclass
from pathlib import Path
import re
import tomllib
from typing import Any, Callable

from harness.common.paths import OUT_ROOT, is_path_within

from .cache import ClaimFiles
from .ids import TargetId, normalize_target_id

_SHA256 = re.compile(r"[0-9a-f]{64}")
_REPLICA_SLOT = re.compile(r"BIN/(?:[A-Z0-9_]+/)+[A-Z0-9_]+\.EMI#\d+")


@dataclass(frozen=True)
class SectionPlacement(HarnessRecord):
    function: int
    section: str
    address: int
    size: int


@dataclass(frozen=True)
class CompanionStaticCall(HarnessRecord):
    caller_address: int
    target_address: int


@dataclass(frozen=True)
class CompanionAbi(HarnessRecord):
    target_address: int
    prototype: str
    evidence: str


@dataclass(frozen=True)
class CompanionOverlay(HarnessRecord):
    target: TargetId
    disc_id: str
    payload_sha256: str
    load_address: int
    size: int
    static_calls: tuple[CompanionStaticCall, ...]
    evidence: str
    abi: CompanionAbi | None = None


@dataclass(frozen=True)
class ResidentImage(HarnessRecord):
    disc_id: str
    payload_sha256: str
    load_address: int
    size: int


@dataclass(frozen=True)
class GameResidency(HarnessRecord):
    caller: ResidentImage
    supplier: ResidentImage
    caller_address: int
    supplier_address: int
    context: str
    evidence: str
    evidence_sha256: str


@dataclass(frozen=True)
class ReplicaOverlay(HarnessRecord):
    """One byte-identical shipped EMI slot covered by this target's boundaries.

    The declaration carries its own identity evidence (payload digest, load
    address and size) so coverage can fail closed when a replica no longer
    matches the archive inventory.  Boundaries and symbol names belong to the
    canonical target only; a replica contributes configuration identity, never
    duplicated boundaries or raw names.
    """

    disc_id: str
    payload_sha256: str
    load_address: int
    size: int
    evidence: str


@dataclass(frozen=True)
class TargetManifest(HarnessRecord):
    id: TargetId
    disc_id: str
    kind: str
    source_dir: str
    binary: str
    splat: str
    load_address: int
    psyq_space: str = "slus"
    # Explicit target-qualified source claims. ``sources`` are authored lift
    # translation units, ``support_sources`` generated/helper units the build
    # must compile, and ``headers`` target-private headers. One path may be
    # claimed by several targets when a combined or overlay-shared translation
    # unit feeds multiple builds. Claims may point outside ``source_dir``
    # (semantic ``src/bof3/<class>/`` folders); when a target declares no
    # claims, ``source_dir`` remains the inventory root (legacy compatibility
    # mode).
    sources: tuple[str, ...] = ()
    target_sources: tuple[str, ...] = ()
    support_sources: tuple[str, ...] = ()
    headers: tuple[str, ...] = ()
    # Generated PsyQ weak-binding source (relative to the repo root).  Every
    # target must declare this so ``bin/harness source symbols psyq-bindings`` never guesses
    # an output path.
    psyq_source: str = ""
    libraries: dict[str, tuple[str, ...]] = field(default_factory=dict)
    library_confidence: dict[str, str] = field(default_factory=dict)
    library_evidence: dict[str, tuple[str, ...]] = field(default_factory=dict)
    section_placements: dict[int, tuple[SectionPlacement, ...]] = field(
        default_factory=dict
    )
    companions: tuple[CompanionOverlay, ...] = ()
    replicas: tuple[ReplicaOverlay, ...] = ()
    game_residency: tuple[GameResidency, ...] = ()

    @property
    def has_explicit_sources(self) -> bool:
        """True when this target owns its build inputs by explicit source claim.

        Only ``sources``/``support_sources`` activate the explicit source
        inventory. A header-only claim independently overrides the private
        header list while sources keep the legacy ``source_dir`` inventory.
        """

        return bool(self.sources or self.support_sources)

    def __post_init__(self) -> None:
        if self.kind not in {"executable", "emi"}:
            raise ValueError(f"unsupported target kind: {self.kind}")
        if not re.fullmatch(r"[a-z][a-z0-9_]*", self.psyq_space):
            raise ValueError(f"unsupported psyq space: {self.psyq_space}")
        if self.companions and self.kind != "emi":
            raise ValueError("only EMI targets may declare companion overlays")
        if self.replicas and self.kind != "emi":
            raise ValueError("only EMI targets may declare replicas")


@dataclass(frozen=True)
class ManifestGeneration(HarnessRecord):
    """One load's isolated models and immutable validated claim sample."""

    root: Path
    manifests: dict[str, TargetManifest]
    claims: ClaimFiles


def _load_toml(path: Path, content: bytes | None = None) -> dict[str, Any]:
    return tomllib.loads(
        (content if content is not None else path.read_bytes()).decode()
    )


def _parse_companions(
    raw: dict[str, Any], caller: TargetId
) -> tuple[CompanionOverlay, ...]:
    values = raw.get("companion_overlays", [])
    if not isinstance(values, list):
        raise ValueError("companion_overlays must be an array of tables")
    companions: list[CompanionOverlay] = []
    seen: set[str] = set()
    for value in values:
        if not isinstance(value, dict):
            raise ValueError("companion overlay must be a table")
        target = normalize_target_id(str(value["target"]))
        disc_id = str(value["disc_id"])
        if target.kind != "emi" or normalize_target_id(disc_id).value != target.value:
            raise ValueError(f"invalid companion overlay identity: {disc_id}")
        if target.value == caller.value:
            raise ValueError(
                f"companion overlay cannot reference itself: {target.value}"
            )
        if target.value in seen:
            raise ValueError(f"duplicate companion overlay: {target.value}")
        seen.add(target.value)
        digest = str(value["payload_sha256"])
        if _SHA256.fullmatch(digest) is None:
            raise ValueError(f"invalid companion payload SHA-256: {target.value}")
        load_address = int(value["load_address"])
        size = int(value["size"])
        if load_address % 4 or not CACHED_SEGMENT <= load_address < RAM_END:
            raise ValueError(f"invalid companion load address: {target.value}")
        if size <= 0 or load_address + size > RAM_END:
            raise ValueError(f"invalid companion payload size: {target.value}")
        calls = value.get("static_calls", [])
        if not isinstance(calls, list) or not calls:
            raise ValueError(f"missing companion static calls: {target.value}")
        static_calls: list[CompanionStaticCall] = []
        seen_calls: set[tuple[int, int]] = set()
        for call in calls:
            if not isinstance(call, dict):
                raise ValueError(f"invalid companion static call: {target.value}")
            caller_address = int(call["caller_address"])
            target_address = int(call["target_address"])
            key = (caller_address, target_address)
            if caller_address % 4 or target_address % 4:
                raise ValueError(f"unaligned companion static call: {target.value}")
            if not load_address <= target_address < load_address + size:
                raise ValueError(f"companion call outside payload: {target.value}")
            if key in seen_calls:
                raise ValueError(f"duplicate companion static call: {target.value}")
            seen_calls.add(key)
            static_calls.append(CompanionStaticCall(*key))
        evidence = str(value["evidence"]).strip()
        if not evidence:
            raise ValueError(f"missing companion evidence: {target.value}")
        abi_raw = value.get("abi")
        abi = None
        if abi_raw is not None:
            if not isinstance(abi_raw, dict):
                raise ValueError(f"invalid companion ABI: {target.value}")
            target_address = int(abi_raw.get("target_address", 0))
            prototype = str(abi_raw.get("prototype", "")).strip()
            abi_evidence = str(abi_raw.get("evidence", "")).strip()
            call_targets = {call.target_address for call in static_calls}
            if target_address not in call_targets or not prototype or not abi_evidence:
                raise ValueError(f"missing companion ABI evidence: {target.value}")
            abi = CompanionAbi(target_address, prototype, abi_evidence)
        companions.append(
            CompanionOverlay(
                target=target,
                disc_id=disc_id,
                payload_sha256=digest,
                load_address=load_address,
                size=size,
                static_calls=tuple(static_calls),
                evidence=evidence,
                abi=abi,
            )
        )
    return tuple(companions)


def _parse_replicas(
    raw: dict[str, Any], caller: TargetId
) -> tuple[ReplicaOverlay, ...]:
    """Parse byte-identical slot claims owned by this target's boundaries."""

    values = raw.get("replicas", [])
    if not isinstance(values, list):
        raise ValueError("replicas must be an array of tables")
    own = str(raw.get("disc_id", caller.shipped))
    replicas: list[ReplicaOverlay] = []
    seen: set[str] = set()
    for value in values:
        if not isinstance(value, dict):
            raise ValueError("replica must be a table")
        disc_id = str(value["disc_id"])
        if _REPLICA_SLOT.fullmatch(disc_id) is None:
            raise ValueError(f"invalid replica slot identity: {disc_id}")
        if disc_id == own:
            raise ValueError(f"replica cannot reference its own target: {disc_id}")
        if disc_id in seen:
            raise ValueError(f"duplicate replica: {disc_id}")
        seen.add(disc_id)
        digest = str(value["payload_sha256"])
        if _SHA256.fullmatch(digest) is None:
            raise ValueError(f"invalid replica payload SHA-256: {disc_id}")
        raw_address = value["load_address"]
        raw_size = value["size"]
        if type(raw_address) is not int or type(raw_size) is not int:
            raise ValueError(
                f"replica load address and size must be integers: {disc_id}"
            )
        load_address = raw_address
        size = raw_size
        if load_address % 4 or not CACHED_SEGMENT <= load_address < RAM_END:
            raise ValueError(f"invalid replica load address: {disc_id}")
        if size <= 0 or load_address + size > RAM_END:
            raise ValueError(f"invalid replica payload size: {disc_id}")
        evidence = str(value["evidence"]).strip()
        if not evidence:
            raise ValueError(f"missing replica evidence: {disc_id}")
        replicas.append(ReplicaOverlay(disc_id, digest, load_address, size, evidence))
    return tuple(replicas)


def _parse_path_claims(raw: dict[str, Any], key: str) -> tuple[str, ...]:
    """Parse canonical repo-relative path claims.

    Rejects absolute paths, escape/alias spellings (``.``/``..`` components,
    duplicate slashes, trailing slashes, backslashes), and characters that
    corrupt the CMake handoff (``|``, ``;``, newline, carriage return).  Only
    the exact lexical-canonical spelling is accepted.
    """

    values = raw.get(key)
    if values is None:
        return ()
    if not isinstance(values, list) or not all(isinstance(v, str) for v in values):
        raise ValueError(f"{key} must be an array of strings")
    seen: set[str] = set()
    for value in values:
        if not value:
            raise ValueError(f"invalid {key} path: {value!r}")
        if value.startswith("/") or not re.fullmatch(r"[A-Za-z0-9_./-]+", value):
            raise ValueError(f"invalid {key} path: {value!r}")
        if any(part in {"", ".", ".."} for part in value.split("/")):
            canonical = str(Path(value))
            if canonical != value:
                raise ValueError(
                    f"non-canonical {key} path: {value!r} (use {canonical!r})"
                )
            raise ValueError(f"invalid {key} path: {value!r}")
        if value in seen:
            raise ValueError(f"duplicate {key} path: {value}")
        seen.add(value)
    return tuple(values)


def _parse_single_path_claim(raw: dict[str, Any], key: str) -> str:
    """Parse one canonical repo-relative path claim (e.g. ``psyq_source``).

    Reuses the ``_parse_path_claims`` validation rules for a scalar string:
    empty or missing claims stay empty; anything else must be one canonical
    repo-relative path.
    """

    value = raw.get(key)
    if value is None or value == "":
        return ""
    if not isinstance(value, str):
        raise ValueError(f"{key} must be a string")
    parsed = _parse_path_claims({key: [value]}, key)
    if parsed[0] != value:
        raise ValueError(f"invalid {key} path: {value!r}")
    return value


def _parse_resident_image(raw: Any) -> ResidentImage:
    if not isinstance(raw, dict) or set(raw) != {
        "disc_id",
        "payload_sha256",
        "load_address",
        "size",
    }:
        raise ValueError("game residency requires a complete image identity")
    disc_id, digest, start, size = (
        raw[key] for key in ("disc_id", "payload_sha256", "load_address", "size")
    )
    if (
        not isinstance(disc_id, str)
        or not disc_id
        or not isinstance(digest, str)
        or _SHA256.fullmatch(digest) is None
        or type(start) is not int
        or type(size) is not int
        or start % 4
        or not CACHED_SEGMENT <= start < start + size <= RAM_END
    ):
        raise ValueError("invalid game residency image identity")
    return ResidentImage(disc_id, digest, start, size)


def _parse_game_residency(raw: dict[str, Any]) -> tuple[GameResidency, ...]:
    values = raw.get("game_residency", [])
    if not isinstance(values, list):
        raise ValueError("game_residency must be an array of tables")
    result = []
    for value in values:
        if not isinstance(value, dict) or set(value) != {
            "caller",
            "supplier",
            "caller_address",
            "supplier_address",
            "context",
            "evidence",
            "evidence_sha256",
        }:
            raise ValueError("invalid game residency declaration fields")
        caller = _parse_resident_image(value["caller"])
        supplier = _parse_resident_image(value["supplier"])
        caller_address, supplier_address = (
            value["caller_address"],
            value["supplier_address"],
        )
        if caller.disc_id != raw.get("disc_id") or caller.disc_id == supplier.disc_id:
            raise ValueError(
                "game residency belongs to a different caller or names itself"
            )
        if any(
            type(address) is not int
            or address % 4
            or not image.load_address <= address <= image.load_address + image.size - 4
            for address, image in (
                (caller_address, caller),
                (supplier_address, supplier),
            )
        ):
            raise ValueError(
                "game residency sites must be aligned and inside their images"
            )
        context, digest = value["context"], value["evidence_sha256"]
        path = _parse_single_path_claim(value, "evidence")
        if (
            not isinstance(context, str)
            or not context.strip()
            or not path.startswith("config/")
            or Path(path).suffix != ".json"
            or not isinstance(digest, str)
            or _SHA256.fullmatch(digest) is None
        ):
            raise ValueError(
                "game residency requires scoped, hash-bound reviewed JSON evidence under config/"
            )
        result.append(
            GameResidency(
                caller,
                supplier,
                caller_address,
                supplier_address,
                context,
                path,
                digest,
            )
        )
    return tuple(result)


def _validate_replicas(manifests: dict[str, TargetManifest]) -> None:
    """Every byte-identical slot is owned by at most one canonical target."""

    owners: dict[str, str] = {}
    for manifest in manifests.values():
        for replica in manifest.replicas:
            if replica.disc_id in owners:
                raise ValueError(
                    f"duplicate replica claim for {replica.disc_id}: "
                    f"{owners[replica.disc_id]} and {manifest.id.value}"
                )
            owners[replica.disc_id] = manifest.id.value
    shipped = {manifest.disc_id: manifest.id.value for manifest in manifests.values()}
    for disc_id, owner in owners.items():
        if disc_id in shipped and shipped[disc_id] != owner:
            raise ValueError(
                f"replica {disc_id} is also the shipped slot of {shipped[disc_id]}"
            )


def _validate_companions(manifests: dict[str, TargetManifest]) -> None:
    for manifest in manifests.values():
        for companion in manifest.companions:
            target = manifests.get(companion.target.value)
            if target is None:
                raise ValueError(f"unknown companion overlay: {companion.target.value}")
            if (
                target.kind != "emi"
                or target.disc_id != companion.disc_id
                or target.load_address != companion.load_address
            ):
                raise ValueError(
                    f"companion overlay identity mismatch: {companion.target.value}"
                )


def _validate_claim_overlap(manifests: dict[str, TargetManifest]) -> None:
    """Reject one path claimed twice by the same target (sources ∩ support_sources)."""

    for manifest in manifests.values():
        overlap = set(manifest.sources) & set(manifest.support_sources)
        if overlap:
            raise ValueError(
                f"claimed path in both sources and support_sources for "
                f"{manifest.id.value}: {sorted(overlap)[0]}"
            )


def _validate_claim_files(
    root: Path, manifests: dict[str, TargetManifest], canonical: dict[str, Path]
) -> None:
    """Require each canonical claimed path to have its expected file kind."""

    kinds = {
        "sources": {".c", ".s", ".S"},
        "support_sources": {".c", ".s", ".S"},
        "headers": {".h"},
    }
    root_resolved = root.resolve()
    generated_binding_root = f"{OUT_ROOT}/bindings/"
    for manifest in manifests.values():
        generated = manifest.psyq_source or ""
        for key in ("sources", "support_sources", "headers"):
            for claimed in getattr(manifest, key):
                path = canonical.get(claimed)
                if path is None:
                    # Generated bindings are build artifacts (design D2): a
                    # fresh checkout claims them before the generation step
                    # has produced them. Only the manifest's own canonical
                    # generated path may be missing here.
                    if (
                        key == "support_sources"
                        and generated
                        and claimed == generated
                        and claimed.startswith(generated_binding_root)
                    ):
                        continue
                    raise ValueError(
                        f"claimed {key} file missing for {manifest.id.value}: {claimed}"
                    )
                if Path(claimed).suffix not in kinds[key]:
                    raise ValueError(
                        f"claimed {key} path has unexpected kind for "
                        f"{manifest.id.value}: {claimed} "
                        f"(expected one of {sorted(kinds[key])})"
                    )
                if not is_path_within(path, root_resolved):
                    raise ValueError(
                        f"claimed {key} path escapes repository for "
                        f"{manifest.id.value}: {claimed}"
                    )


def _validate_section_placements(
    manifests: dict[str, TargetManifest], claims: ClaimFiles
) -> None:
    """Validate placement bounds against the sampled binary lengths."""

    for manifest in manifests.values():
        size = claims.sizes.get(manifest.binary, -1)
        if size < 0:
            continue
        target_end = manifest.load_address + size
        for values in manifest.section_placements.values():
            for placement in values:
                if not (
                    manifest.load_address <= placement.function < target_end
                    and manifest.load_address <= placement.address
                    and placement.address + placement.size <= target_end
                ):
                    raise ValueError(
                        f"matching section placement outside target "
                        f"{manifest.id.value}: {placement.section} at "
                        f"{placement.address:#x}"
                    )


def load_target_manifests(
    root: Path,
    *,
    read_manifest: Callable[[str], bytes] | None = None,
    read_claim: Callable[[str], bytes | None] | None = None,
) -> dict[str, TargetManifest]:
    """Load isolated manifest models, validating current claims on every call."""
    return load_manifest_generation(
        root, read_manifest=read_manifest, read_claim=read_claim
    ).manifests


def _parse_manifest(path: Path, content: bytes) -> TargetManifest:
    """Parse one captured target model without reading other repository inputs."""
    raw = _load_toml(path, content)
    if raw.get("schema") != "harness.target/v2":
        raise ValueError(
            f"unsupported target manifest schema in {path}: {raw.get('schema')!r}"
        )
    target_id = normalize_target_id(str(raw["id"]))
    from .target_units import unit_path

    target_sources = _parse_path_claims(raw, "target_sources")
    sources = _parse_path_claims(raw, "sources")
    if set(target_sources).intersection(
        sources + _parse_path_claims(raw, "support_sources")
    ):
        raise ValueError(f"duplicate target-qualified source in {path}")
    psyq = raw.get("psyq", {})
    libraries = {
        name: tuple(str(member) for member in value.get("members", []))
        for name, value in psyq.get("libraries", {}).items()
    }
    library_confidence = {
        name: str(value.get("confidence", ""))
        for name, value in psyq.get("libraries", {}).items()
        if value.get("confidence") is not None
    }
    library_evidence = {
        name: tuple(str(item) for item in value.get("evidence", []))
        for name, value in psyq.get("libraries", {}).items()
        if value.get("evidence")
    }
    placements: dict[int, list[SectionPlacement]] = {}
    seen_placements: set[tuple[int, str]] = set()
    for value in raw.get("matching", {}).get("section_placements", []):
        placement = SectionPlacement(
            function=int(value["function"]),
            section=str(value["section"]),
            address=int(value["address"]),
            size=int(value["size"]),
        )
        key = (placement.function, placement.section)
        if not re.fullmatch(r"\.[A-Za-z0-9_.]+", placement.section):
            raise ValueError(f"invalid matching section name: {placement.section}")
        if placement.function % 4 or placement.address % 4:
            raise ValueError("matching function and section addresses must be aligned")
        if placement.size <= 0:
            raise ValueError("matching section placement size must be positive")
        if key in seen_placements:
            raise ValueError(
                f"duplicate matching section placement: {placement.function:#x} "
                f"{placement.section}"
            )
        seen_placements.add(key)
        placements.setdefault(placement.function, []).append(placement)
    return TargetManifest(
        id=target_id,
        disc_id=str(raw.get("disc_id", target_id.shipped)),
        kind=str(raw["kind"]),
        source_dir=str(raw["source_dir"]),
        binary=str(raw["binary"]),
        splat=str(raw["splat"]),
        load_address=int(raw.get("load_address", 0)),
        psyq_space=str(psyq.get("space", "slus")),
        libraries=libraries,
        library_confidence=library_confidence,
        library_evidence=library_evidence,
        sources=sources
        + tuple(unit_path(target_id.value, source) for source in target_sources),
        target_sources=target_sources,
        support_sources=_parse_path_claims(raw, "support_sources"),
        headers=_parse_path_claims(raw, "headers"),
        psyq_source=_parse_single_path_claim(raw, "psyq_source"),
        section_placements={
            function: tuple(values) for function, values in placements.items()
        },
        companions=_parse_companions(raw, target_id),
        replicas=_parse_replicas(raw, target_id),
        game_residency=_parse_game_residency(raw),
    )


def load_manifest_generation(
    root: Path,
    *,
    read_manifest: Callable[[str], bytes] | None = None,
    read_claim: Callable[[str], bytes | None] | None = None,
) -> ManifestGeneration:
    """Return models with the exact claim sample used to validate this load."""
    from . import cache

    root = root.resolve()
    fingerprint, manifest_contents = cache.read_manifest_inputs(
        root, read_manifest=read_manifest
    )
    cached = cache.get_manifests(root, fingerprint)
    manifests: dict[str, TargetManifest] = cached if cached is not None else {}
    for path, content in () if cached is not None else manifest_contents.items():
        try:
            manifest = _parse_manifest(path, content)
        except (AttributeError, KeyError, TypeError, OverflowError) as error:
            raise ValueError(f"invalid target manifest in {path}: {error}") from error
        if manifest.id.value in manifests:
            raise ValueError(f"duplicate target manifest: {manifest.id.value}")
        manifests[manifest.id.value] = manifest
    if (
        read_manifest is None
        and read_claim is None
        and any(m.target_sources for m in manifests.values())
    ):
        from .target_units import materialize

        materialize(root, manifests=manifests)
    claims = cache.collect_claim_files(
        root,
        manifests,
        read_claim=read_claim,
        generation=fingerprint if read_manifest is None else None,
    )
    if not cache.has_validation(root, fingerprint, claims.fingerprint):
        _validate_companions(manifests)
        _validate_replicas(manifests)
        _validate_claim_overlap(manifests)
        _validate_claim_files(root, manifests, dict(claims.canonical))
        _validate_section_placements(manifests, claims)
        for manifest in manifests.values():
            if (
                manifest.has_explicit_sources
                and manifest.psyq_source
                and manifest.psyq_source
                not in manifest.sources + manifest.support_sources
            ):
                raise ValueError(
                    f"{manifest.id.value}: psyq_source must be explicitly claimed "
                    "in sources or support_sources"
                )
        cache.store_validation(root, fingerprint, claims.fingerprint)
    if cached is None:
        cache.store_manifests(root, fingerprint, manifests)
    return ManifestGeneration(root, manifests, claims)
