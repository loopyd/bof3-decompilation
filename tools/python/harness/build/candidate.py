"""Bind a private compiler input to an unchanged logical translation unit."""

from __future__ import annotations

from hashlib import sha256
from pathlib import Path
import re
import tempfile

from harness.build.dependencies import SourceImage
from harness.common.files import atomic_write, read_file
from harness.common.models import HarnessRecord, dataclass
from harness.domain.functions import parse_function_records
from harness.domain.policy import validate_matching_text


@dataclass(frozen=True)
class CandidateInput(HarnessRecord):
    image: SourceImage
    baseline: str
    directory: Path

    @classmethod
    def stage(
        cls, root: Path, source: Path, content: bytes, baseline: str
    ) -> CandidateInput:
        name = source.relative_to(root).as_posix()
        if source.resolve() != source or not re.fullmatch(r"src/bof3/[\w/-]+\.c", name):
            raise ValueError("candidate needs a canonical authored source")
        original = read_file(root, name, max_bytes=4 << 20)
        if sha256(original).hexdigest() != baseline:
            raise ValueError("candidate baseline drift")
        image = SourceImage(name, content, "prospective", sha256(content).hexdigest())
        text = image.decode_text()
        validate_matching_text(text)

        def members(data):
            return [
                (record.address, record.spelling, record.metadata)
                for record in parse_function_records(data)
            ]

        if members(text) != members(original.decode()) or re.findall(
            r"(?m)^\s*#.*$", text
        ) != re.findall(r"(?m)^\s*#.*$", original.decode()):
            raise ValueError(
                "candidate changed member identity, annotations or directives"
            )
        out = root / "out"
        if out.resolve() != out or not out.is_dir():
            raise ValueError("unsafe candidate root")
        directory = Path(tempfile.mkdtemp(prefix="lane-", dir=out))
        candidate = cls(image, baseline, directory)
        atomic_write(
            root,
            candidate.path.relative_to(root).as_posix(),
            candidate.render(root),
            exclusive=True,
        )
        return candidate

    @property
    def path(self) -> Path:
        return self.directory / "candidate.c"

    def render(self, root: Path) -> bytes:
        return f'#line 1 "{root / self.image.source}"\n'.encode() + self.image.content

    def verify(self, root: Path, source: Path, output: Path) -> None:
        if (
            source != root / self.image.source
            or source.resolve() != source
            or self.directory.parent != root / "out"
            or not self.directory.name.startswith("lane-")
            or self.directory.resolve() != self.directory
            or output.resolve() != output
            or not output.is_relative_to(self.directory)
            or output.suffix != ".o"
        ):
            raise ValueError("candidate path binding changed")
        if sha256(
            read_file(root, self.image.source, max_bytes=4 << 20)
        ).hexdigest() != self.baseline or read_file(
            root, self.path.relative_to(root).as_posix(), max_bytes=5 << 20
        ) != self.render(root):
            raise ValueError("candidate content drift")
