"""Read guarded program facts without changing their canonical owners."""

from __future__ import annotations

from harness.common.paths import target_manifest_relative

from contextlib import contextmanager
from harness.common.models import HarnessRecord, dataclass
from pathlib import Path

from harness.common.inputs import InputBatch
from harness.common.observation import PathWatch
from harness.domain.cache import collect_manifest_inventory
from harness.domain.ids import FunctionId, TargetId
from harness.domain.layout import ReviewedSplatLayout, parse_splat_text
from harness.domain.manifests import TargetManifest, load_target_manifests
from harness.domain.psx import PsxPayload, is_psx_exe, payload_for, validate_psx_header
from harness.domain.symbols import MapSymbol, map_path, parse_map

from .model import Evidence

_LIMIT = 64 * 1024 * 1024


@dataclass(frozen=True)
class ReviewedImage(HarnessRecord):
    target: TargetId
    binary: bytes
    payload: PsxPayload
    layout: ReviewedSplatLayout
    evidence: tuple[Evidence, ...]

    def body(self, address: int) -> bytes | None:
        boundary = self.layout.find_boundary_at(address)
        if (
            boundary is None
            or not boundary.is_function
            or boundary.virtual_end is None
            or not self.payload.load_address
            <= address
            < boundary.virtual_end
            <= self.payload.payload_end
            or (address | boundary.virtual_end) & 3
        ):
            return None
        start = self.payload.binary_offset + address - self.payload.load_address
        return self.binary[start : start + boundary.virtual_end - address]

    def function(self, address: int) -> FunctionId:
        return FunctionId(self.target, address)


@contextmanager
def read_facts(root: Path):
    """Hold manifest membership and input bytes through the complete query."""
    root = root.resolve(strict=True)
    paths, directories = collect_manifest_inventory(root)
    watcher = PathWatch(
        {root / name for name in paths},
        directories={root / name for name in directories},
        namespace_only=True,
    )
    try:
        if collect_manifest_inventory(root) != (paths, directories):
            raise ValueError("relationship manifest inventory changed during admission")
        with InputBatch(root) as inputs:
            yield Facts(root, inputs, inventory=(tuple(paths), tuple(directories)))
        watcher.validate()
    finally:
        watcher.close()


class Facts:
    """A query-scoped view, valid only while its input batch is held."""

    def __init__(
        self,
        root: Path,
        inputs: InputBatch,
        *,
        inventory: tuple[tuple[str, ...], tuple[str, ...]],
    ):
        self.root = root
        self.inputs = inputs
        self.manifest_inventory = inventory
        self._images: dict[str, ReviewedImage] = {}
        self._maps: dict[str, tuple[list[MapSymbol], Evidence]] = {}
        self._files: dict[str, tuple[bytes, str]] = {}
        self._observed: dict[str, str | None] = {}
        manifests_read = set()

        def read_manifest(name):
            manifests_read.add(name)
            return self.file(name, "target-manifest")[0]

        retained_bytes = 0

        def read_claim(name):
            nonlocal retained_bytes
            content = self.read(name)
            if content is not None and retained_bytes + len(content) <= _LIMIT:
                self._files[name] = content, self._observed[name]
                retained_bytes += len(content)
            return content

        self.manifests = load_target_manifests(
            root, read_manifest=read_manifest, read_claim=read_claim
        )
        if manifests_read != set(inventory[0]):
            raise ValueError(
                "relationship loader did not read the guarded manifest inventory"
            )

    def read(self, path: str) -> bytes | None:
        state, data = self.inputs.read(
            self.root / path, max_bytes=_LIMIT, single_link=True
        )
        digest = None if state is None else state["sha256"]
        if self._observed.setdefault(path, digest) != digest:
            raise ValueError(f"relationship input changed: {path}")
        return data if state is not None else None

    def file(self, path: str, authority: str) -> tuple[bytes, Evidence]:
        if path not in self._files:
            state, data = self.inputs.read(
                self.root / path, max_bytes=_LIMIT, single_link=True
            )
            if state is None or data is None:
                raise FileNotFoundError(path)
            if self._observed.setdefault(path, state["sha256"]) != state["sha256"]:
                raise ValueError(f"relationship input changed: {path}")
            self._files[path] = data, state["sha256"]
        data, digest = self._files[path]
        return data, Evidence(authority, path, digest)

    def digests(self) -> dict[str, str | None]:
        """Return captured file digests and explicit negative lookups."""
        return self._observed.copy()

    def manifest(self, target: str) -> tuple[TargetManifest, Evidence]:
        manifest = self.manifests.get(target)
        if manifest is None:
            raise ValueError(f"unknown relationship target: {target}")
        _, proof = self.file(target_manifest_relative(target), "target-manifest")
        return manifest, proof

    def map(self, target: str) -> tuple[list[MapSymbol], Evidence]:
        if target not in self._maps:
            path = map_path(self.root, target).relative_to(self.root).as_posix()
            data, proof = self.file(path, "target-symbol-map")
            self._maps[target] = parse_map(data.decode(), source=path), proof
        return self._maps[target]

    def image(self, target: str) -> ReviewedImage:
        if target not in self._images:
            manifest, claim = self.manifest(target)
            binary, proof = self.file(manifest.binary, "original-payload")
            if is_psx_exe(binary):
                validate_psx_header(
                    binary, manifest.load_address, binary_name=manifest.binary
                )
            payload = payload_for(
                binary, manifest.load_address, binary_name=manifest.binary
            )
            splat, bounds = self.file(manifest.splat, "reviewed-splat")
            layout = parse_splat_text(
                splat.decode(), manifest.load_address, origin=manifest.splat
            )
            self._images[target] = ReviewedImage(
                TargetId(target, manifest.disc_id),
                binary,
                payload,
                layout,
                (claim, proof, bounds),
            )
        return self._images[target]
