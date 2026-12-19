"""Pin CUE/BINARY media and stage an isolated descriptor with declared tracks."""

from __future__ import annotations

import hashlib
import re
from pathlib import Path

from harness.common.io import file_sha256
from harness.common.models import FrozenHarnessModel


def _read_disc(path: Path) -> tuple[dict, str]:
    path = path.resolve(strict=True)
    if (
        path.suffix.lower() != ".cue"
        or not path.is_file()
        or path.stat().st_size > 1048576
    ):
        raise ValueError("runtime disc requires a CUE file at most 1 MiB")
    data = path.read_bytes()
    entries = {
        "disc:cue": {
            "path": str(path),
            "bytes": len(data),
            "sha256": hashlib.sha256(data).hexdigest(),
        }
    }
    lines = []
    total = 0
    for line in data.decode("utf-8-sig").splitlines():
        if re.match(r"\s*CDTEXTFILE\b", line, re.IGNORECASE):
            raise ValueError("runtime disc does not support external CD-TEXT files")
        if re.match(r"\s*FILE\b", line, re.IGNORECASE):
            match = re.fullmatch(
                r'\s*FILE\s+"([^"\r\n]+)"\s+BINARY\s*', line, re.IGNORECASE
            )
            if not match or len(entries) > 99:
                raise ValueError(
                    "runtime disc supports at most 99 quoted BINARY FILE entries"
                )
            track = (path.parent / match[1]).resolve(strict=True)
            if not track.is_file():
                raise ValueError(f"disc track must be a regular file: {track}")
            size = track.stat().st_size
            total += size
            if not 0 < size <= 1024**3 or total > 2 * 1024**3:
                raise ValueError("runtime disc exceeds 1 GiB per track or 2 GiB total")
            name = f"track{len(entries):02d}.bin"
            entries[f"disc:{name}"] = {
                "path": str(track),
                "bytes": size,
                "sha256": file_sha256(track),
            }
            lines.append(f'FILE "{name}" BINARY')
        else:
            lines.append(line)
    if len(entries) == 1:
        raise ValueError("runtime disc CUE has no BINARY tracks")
    return entries, "\n".join(lines) + "\n"


class DiscImage(FrozenHarnessModel):
    entries: dict[str, dict[str, str | int]]
    cue: str

    @classmethod
    def read(cls, path: Path) -> DiscImage:
        entries, cue = _read_disc(path)
        return cls(entries=entries, cue=cue)

    @property
    def size(self) -> int:
        return sum(int(entry["bytes"]) for entry in self.entries.values())

    def stage(self, directory: Path, output: Path) -> dict[str, str]:
        folder = directory / "disc"
        folder.mkdir()
        for key, entry in self.entries.items():
            if key != "disc:cue":
                (folder / key.removeprefix("disc:")).symlink_to(str(entry["path"]))
        path = folder / "media.cue"
        path.write_text(self.cue, encoding="utf-8")
        return {"path": str(path.relative_to(output)), "sha256": file_sha256(path)}


def _verify_disc(output: Path, image: DiscImage) -> None:
    entries, cue = image.entries, image.cue
    folder = output / "disc"
    expected = {
        "media.cue",
        *(key.removeprefix("disc:") for key in entries if key != "disc:cue"),
    }
    if folder.is_symlink() or (folder / "media.cue").is_symlink():
        raise ValueError("runtime staged disc changed")
    if {p.name for p in folder.iterdir()} != expected or (
        folder / "media.cue"
    ).read_text() != cue:
        raise ValueError("runtime staged disc changed")
    for key, entry in entries.items():
        if key != "disc:cue" and (folder / key.removeprefix("disc:")).resolve(
            strict=True
        ) != Path(entry["path"]):
            raise ValueError("runtime staged disc track changed")


def _collect_replacements(
    values: list[str], initial: DiscImage | None
) -> dict[str, DiscImage]:
    """Collect at most seven named discs within one 8 GiB session budget."""
    if values and not initial:
        raise ValueError("replacement discs require an initial --disc")
    declarations = {}
    for value in values:
        name, separator, path = value.partition("=")
        if (
            not separator
            or not re.fullmatch(r"[a-z][a-z0-9-]{0,31}", name)
            or not path
            or name in declarations
            or len(declarations) >= 7
        ):
            raise ValueError(
                "replacement requires a unique NAME=CUE; at most seven names"
            )
        declarations[name] = Path(path)
    result = {}
    total = initial.size if initial else 0
    for name, path in sorted(declarations.items()):
        image = DiscImage.read(path)
        total += image.size
        if total > 8 * 1024**3:
            raise ValueError("runtime declared media exceeds 8 GiB total")
        result[name] = image
    return result


class SessionMedia(FrozenHarnessModel):
    initial: DiscImage | None
    replacements: dict[str, DiscImage]

    @classmethod
    def collect(cls, disc: Path | None, replacements: list[str]) -> SessionMedia:
        initial = DiscImage.read(disc) if disc is not None else None
        return cls(
            initial=initial, replacements=_collect_replacements(replacements, initial)
        )

    def inputs(self) -> dict:
        inputs = dict(self.initial.entries) if self.initial else {}
        for name, image in self.replacements.items():
            for key, entry in image.entries.items():
                inputs[f"replacement:{name}:{key.removeprefix('disc:')}"] = entry
        return inputs

    def bindings(self) -> str:
        return "".join(
            f"{key}\t{entry['bytes']}\t{entry['sha256']}\n"
            for key, entry in self.inputs().items()
            if not key.endswith(":cue")
        )

    def stage(self, output: Path, receipt: dict) -> None:
        if self.initial:
            receipt["disc"] = self.initial.stage(output, output)
        receipt["replacements"] = {}
        if self.replacements:
            (output / "replacements").mkdir()
        for name, image in self.replacements.items():
            parent = output / "replacements" / name
            parent.mkdir()
            receipt["replacements"][name] = image.stage(parent, output)

    def verify(self, output: Path) -> None:
        if self.initial:
            _verify_disc(output, self.initial)
        verify_replacement_layout(output, self.replacements)
        for name, image in self.replacements.items():
            _verify_disc(output / "replacements" / name, image)


def verify_replacement_layout(output: Path, names) -> None:
    folder = output / "replacements"
    if not names:
        if folder.exists() or folder.is_symlink():
            raise ValueError("undeclared staged replacement media")
        return
    if folder.is_symlink() or {path.name for path in folder.iterdir()} != set(names):
        raise ValueError("runtime replacement set changed")
    for name in names:
        parent = folder / name
        if parent.is_symlink() or {path.name for path in parent.iterdir()} != {"disc"}:
            raise ValueError("runtime replacement directory changed")
