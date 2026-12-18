from __future__ import annotations

import re
import shutil
import urllib.parse
from harness.common.models import HarnessRecord, dataclass
from pathlib import Path

from ..common.io import RepoLayout

from .base import Toolchain
from .helpers import (
    download_file,
    find_matching_files,
    require_path_under,
    unique_paths,
)
from .releases import (
    archive_path_looks_valid,
    archive_stem,
    extract_archive,
    sync_archive_into_store,
)


DEFAULT_BOF3_ARCHIVE_URL = "https://archive.org/download/BreathOfFireIIIv1.1.7z"
ARCHIVE_NAME = "BreathOfFireIIIv1.1.7z"

FILE_PATTERN = re.compile(r'^\s*FILE\s+"([^"]+)"\s+\S+', re.IGNORECASE)


@dataclass(frozen=True)
class DiscImportResult(HarnessRecord):
    archive_path: Path
    extracted_root: Path
    cue_path: Path
    staged_paths: tuple[Path, ...]


def discover_disc_archive(
    explicit_archive: Path | None = None,
    *,
    inputs_root: Path,
    archive_cache_root: Path,
) -> Path | None:
    candidates: list[Path] = []
    if explicit_archive is not None:
        candidates.append(
            require_path_under(explicit_archive, inputs_root, label="BOF3 archive")
        )
    candidates.extend((inputs_root / "external" / ARCHIVE_NAME, archive_cache_root))

    for candidate in unique_paths(candidates):
        matches = find_matching_files(candidate, archive_path_looks_valid)
        if matches:
            return matches[0]
    return None


def resolve_bof3_archive(
    *,
    inputs_root: Path,
    archive_cache_root: Path,
    downloads_root: Path,
    archive: Path | None = None,
    archive_url: str | None = None,
    force: bool = False,
) -> Path:
    if archive is not None:
        resolved_archive = discover_disc_archive(
            archive,
            inputs_root=inputs_root,
            archive_cache_root=archive_cache_root,
        )
        if resolved_archive is None:
            raise FileNotFoundError(f"missing BOF3 archive: {archive}")
        return sync_archive_into_store(
            resolved_archive,
            archive_cache_root / resolved_archive.name,
            force=force,
        )

    if archive_url is not None:
        archive_name = Path(urllib.parse.urlparse(archive_url).path).name
        if not archive_name:
            raise ValueError(f"could not derive archive name from URL: {archive_url}")
        downloaded = download_file(
            archive_url, downloads_root / archive_name, force=force
        )
        return sync_archive_into_store(
            downloaded, archive_cache_root / archive_name, force=force
        )

    resolved_archive = discover_disc_archive(
        inputs_root=inputs_root, archive_cache_root=archive_cache_root
    )
    if resolved_archive is None:
        raise FileNotFoundError(
            "missing BOF3 archive; pass --archive or use `toolchain disc import` to download, cache, and stage it via the optional private-assets workspace"
        )
    return sync_archive_into_store(
        resolved_archive,
        archive_cache_root / resolved_archive.name,
        force=force,
    )


def parse_cue_bin_paths(cue_path: Path) -> list[Path]:
    matches: list[Path] = []
    for line in cue_path.read_text(encoding="utf-8", errors="ignore").splitlines():
        match = FILE_PATTERN.match(line)
        if match is None:
            continue
        matches.append((cue_path.parent / match.group(1)).resolve())
    return matches


def find_disc_set(root: Path) -> tuple[Path, list[Path]]:
    candidates: list[tuple[tuple[int, str], Path, list[Path]]] = []
    for cue_path in sorted(root.rglob("*.cue")):
        bin_paths = parse_cue_bin_paths(cue_path)
        if not bin_paths or not all(path.exists() for path in bin_paths):
            continue
        relative_parent = cue_path.parent.relative_to(root)
        sort_key = (len(relative_parent.parts), str(cue_path.relative_to(root)).lower())
        candidates.append((sort_key, cue_path, bin_paths))

    if not candidates:
        raise FileNotFoundError(
            f"could not find a complete BOF3 cue/bin set under {root}"
        )

    _, cue_path, bin_paths = min(candidates, key=lambda item: item[0])
    return cue_path, bin_paths


def import_bof3_disc(
    *,
    inputs_root: Path,
    private_assets_root: Path,
    downloads_root: Path,
    archive: Path | None = None,
    archive_url: str | None = None,
    force: bool = False,
) -> DiscImportResult:
    archive_cache_root = private_assets_root / "bof3" / "source-media"
    archive_path = resolve_bof3_archive(
        inputs_root=inputs_root,
        archive_cache_root=archive_cache_root,
        downloads_root=downloads_root,
        archive=archive,
        archive_url=archive_url,
        force=force,
    )
    extracted_root = (
        private_assets_root / "bof3" / "source-tree" / archive_stem(archive_path)
    )
    if force and extracted_root.exists():
        shutil.rmtree(extracted_root)
    if not extracted_root.exists() or not any(extracted_root.iterdir()):
        extract_archive(archive_path, extracted_root)

    cue_path, bin_paths = find_disc_set(extracted_root)
    return DiscImportResult(
        archive_path=archive_path,
        extracted_root=extracted_root,
        cue_path=cue_path,
        staged_paths=(cue_path, *bin_paths),
    )


class DiscToolchain(Toolchain):
    label = "disc media"

    def __init__(self, layout: RepoLayout) -> None:
        super().__init__(layout)
        self.disc_root = layout.external_inputs_dir
        self.cue_path: Path | None = None

    def install(self, *, force: bool = False) -> str:
        disc_root = self.disc_root
        try:
            self.cue_path, tracks = find_disc_set(disc_root)
        except FileNotFoundError:
            result = import_bof3_disc(
                inputs_root=self.layout.inputs_dir,
                private_assets_root=self.layout.private_assets_dir,
                downloads_root=self.layout.downloads_dir,
                force=force,
            )
            self.cue_path, tracks = result.cue_path, list(result.staged_paths[1:])
        return f"{self.cue_path.name}, {len(tracks)} tracks"

    def verify(self) -> str:
        cue, tracks = find_disc_set(self.disc_root)
        self.cue_path = cue
        return f"{cue.name}, {len(tracks)} tracks"
