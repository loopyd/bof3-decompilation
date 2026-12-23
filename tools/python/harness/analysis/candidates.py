"""Screen ranked candidates against current target claims and original payloads."""

from __future__ import annotations

from pathlib import Path
from struct import iter_unpack

from harness.analysis.refresh import connect_fresh
from harness.analysis.priority import priority_rows
from harness.domain.claims import collect_manifest_source_addresses
from harness.domain.ids import normalize_target_id
from harness.domain.manifests import load_target_manifests
from harness.domain.psx import PSX_EXE_MAGIC, binary_offset_for
from harness.domain.sdk_map import load_sdk_map, sdk_map_path

_TRAPS = {0x1A, 0x1B, 0x0D}
_MAX_SCREEN_POOL = 512
_HEAD_WORDS = 7
_HEAD_POINTERS = 3


def has_trap(payload: bytes | memoryview) -> bool:
    aligned = payload[: len(payload) // 4 * 4]
    return any(
        word >> 26 == 0 and word & 0x3F in _TRAPS
        for (word,) in iter_unpack("<I", aligned)
    )


def candidate_address(row: dict) -> int:
    value = row["address"]
    return value if isinstance(value, int) else int(value, 0)


class CandidatePool:
    """Share a validated manifest generation and repository across a selection."""

    def __init__(self, root: Path, manifests, repository) -> None:
        self.root = root
        self.manifests = manifests
        self.repository = repository

    def ranked(self, target: str | None, limit: int) -> list[dict]:
        return priority_rows(
            self.repository,
            target=target,
            command="quick-wins",
            limit=limit,
            unlifted=True,
            root=self.root,
            manifests=self.manifests,
        )

    def screen(self, target: str, limit: int) -> tuple[list[dict], int]:
        if target not in self.manifests or not self.repository.known_target(target):
            raise ValueError(f"unknown target: {target}")
        manifest = self.manifests[target]
        claimed = {
            address
            for _, address in collect_manifest_source_addresses(self.root, manifest)
        }
        rows = self.ranked(target, _MAX_SCREEN_POOL)
        if not rows:
            return [], 0
        image = (self.root / manifest.binary).read_bytes()
        data = memoryview(image)[binary_offset_for(image) :]
        survivors = []
        scanned = 0
        requested = min(max(1, limit), _MAX_SCREEN_POOL)
        while True:
            for row in rows[scanned:requested]:
                address = candidate_address(row)
                if address in claimed:
                    continue
                offset = address - manifest.load_address
                end = offset + row["size"]
                if offset < 0 or end > len(data) or end <= offset:
                    raise ValueError(f"candidate outside payload: {row['id']}")
                if not has_trap(data[offset:end]):
                    survivors.append({**row, "trap_screened": True})
            scanned = min(requested, len(rows))
            if survivors or scanned == len(rows):
                return survivors, scanned
            requested = min(requested * 2, _MAX_SCREEN_POOL)

    def is_data_head(self, target: str, address: int) -> bool:
        manifest = self.manifests[target]
        path = self.root / manifest.binary
        load = manifest.load_address
        offset = address - load
        with path.open("rb") as stream:
            start = binary_offset_for(stream.read(len(PSX_EXE_MAGIC)))
            size = path.stat().st_size - start
            if offset < 0 or offset + 4 * _HEAD_WORDS > size:
                return False
            stream.seek(start + offset)
            head = stream.read(4 * _HEAD_WORDS)
        if len(head) != 4 * _HEAD_WORDS:
            raise ValueError(f"candidate payload changed: {target}")
        return (
            sum(load <= word < load + size for (word,) in iter_unpack("<I", head))
            >= _HEAD_POINTERS
        )

    def lanes(
        self, limit: int, pool: int, exclude: set[str]
    ) -> tuple[list[dict], list[dict]]:
        excluded = {value.lower() for value in exclude}
        sdk = {symbol.address for symbol in load_sdk_map(sdk_map_path(self.root))}
        lanes, skipped = [], []
        for target in dict.fromkeys(row["target"] for row in self.ranked(None, pool)):
            if len(lanes) >= limit:
                break
            survivors, _ = self.screen(target, 12)
            for row in survivors:
                address = candidate_address(row)
                selector = f"{target}@{address:#010x}"
                if selector.lower() in excluded:
                    reason = "excluded"
                elif address in sdk:
                    reason = "sdk_address"
                elif self.is_data_head(target, address):
                    reason = "data_head"
                else:
                    lanes.append(
                        {
                            "key": target.replace("/", "_"),
                            "target": target,
                            "refs": [selector],
                        }
                    )
                    break
                skipped.append({"selector": selector, "reason": reason})
        return lanes, skipped


def surviving_rows(root: Path, target: str, limit: int) -> tuple[list[dict], int]:
    manifests = load_target_manifests(root)
    owner = normalize_target_id(target).value
    with connect_fresh(root, manifests=manifests, targets=(owner,)) as repository:
        return CandidatePool(root, manifests, repository).screen(owner, limit)


def select_lanes(
    root: Path, *, limit: int, pool: int, exclude: set[str]
) -> tuple[list[dict], list[dict]]:
    if limit < 1 or pool < 1:
        raise ValueError("lane limit and pool must be positive")
    manifests = load_target_manifests(root)
    with connect_fresh(root, manifests=manifests) as repository:
        return CandidatePool(root, manifests, repository).lanes(limit, pool, exclude)
