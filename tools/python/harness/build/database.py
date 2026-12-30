"""Generate a compilation database from one configuration and variant selection."""

from __future__ import annotations

import json
from pathlib import Path

from harness.build.compiler import (
    build_compiler_arguments,
    load_compiler_configuration,
    resolve_compiler_settings,
)
from harness.common.io import RepoLayout
from harness.common.paths import BUILD_ROOT, SOURCE_ROOT
from harness.toolchain.gcc_variants import lookup_variant, resolve_variant


class CompilationDatabase:
    def __init__(self, layout: RepoLayout) -> None:
        self.layout = layout
        self.root = layout.root
        self.flags, self.compilers = load_compiler_configuration(self.root)
        self._prefixes: dict[str, tuple[str, ...]] = {}

    def _prefix(self, compiler_id: str | None) -> tuple[str, ...]:
        if compiler_id is None:
            return ()
        if compiler_id not in self._prefixes:
            variant = lookup_variant(self.layout, compiler_id)
            compiler = resolve_variant(self.layout, variant)
            self._prefixes[compiler_id] = ("cmake", "-E", "env", f"PSX_GCC={compiler}")
        return self._prefixes[compiler_id]

    def entry(self, source: Path) -> dict:
        relative = source.relative_to(self.root)
        settings = resolve_compiler_settings(
            relative.as_posix(),
            source.read_text(encoding="utf-8"),
            self.flags,
            self.compilers,
        )
        return {
            "directory": str(self.root),
            "file": str(source),
            "arguments": [
                *self._prefix(settings.compiler_id),
                *build_compiler_arguments(self.root, settings.flags),
                "-c",
                str(source),
                "-o",
                str(self.root / BUILD_ROOT / relative.with_suffix(".o")),
            ],
        }

    def write(self) -> Path:
        output = self.root / "compile_commands.json"
        from harness.domain.target_units import materialize

        units = materialize(self.root)
        sources = set((self.root / SOURCE_ROOT).rglob("*.c"))
        sources.difference_update(self.root / name for name in units.values())
        sources.update(self.root / name for name in units)
        entries = [self.entry(path) for path in sorted(sources)]
        output.write_text(json.dumps(entries, indent=2) + "\n", encoding="utf-8")
        return output
