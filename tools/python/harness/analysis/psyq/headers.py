"""Exact-name catalog of declarations in the official Psy-Q header baseline.

This is deliberately a lexical catalog, not a C parser. It records only
complete, unambiguous declarations and never invents aliases for private SDK
object labels. The scanner can therefore attach header evidence without
turning a missing declaration into negative provenance evidence.
"""

from __future__ import annotations

import json
from pathlib import Path
import re

from harness.common.io import repo_layout

from .models import (
    HEADER_SCHEMA,
    PsyqHeaderCatalog,
    PsyqHeaderDeclaration,
    PsyqPaths,
)

_IDENTIFIER = r"[A-Za-z_]\w*"
_DEFINE_RE = re.compile(rf"^\s*#\s*define\s+({_IDENTIFIER})(?=\s|\(|$)")
_TYPEDEF_NAME_RE = re.compile(rf"({_IDENTIFIER})\s*$")
_STRUCT_TAG_RE = re.compile(rf"^\s*(?:struct|union|enum)\s+({_IDENTIFIER})\s*(?:\{{|;)")
_FUNCTION_RE = re.compile(rf"({_IDENTIFIER})\s*\(")
_VARIABLE_RE = re.compile(rf"\b({_IDENTIFIER})\s*(?:\[[^]]*\])?\s*;")


class PsyqHeaders:
    """Lexical catalog builder for one PsyQ include directory."""

    def __init__(self, include_root: Path) -> None:
        self.include_root = include_root

    @staticmethod
    def _without_comments(text: str) -> str:
        text = re.sub(
            r"/\*.*?\*/",
            lambda match: "\n" * match.group(0).count("\n"),
            text,
            flags=re.S,
        )
        return re.sub(r"//[^\n]*", "", text)

    @staticmethod
    def _record(
        *, name: str, kind: str, source: str, line: int, declaration: str
    ) -> PsyqHeaderDeclaration:
        return PsyqHeaderDeclaration(
            name=name,
            kind=kind,
            header=source,
            line=line,
            declaration=" ".join(declaration.split()),
        )

    @classmethod
    def _statements(cls, text: str) -> list[tuple[int, str]]:
        rows: list[tuple[int, str]] = []
        pending = ""
        start_line: int | None = None
        brace_depth = 0
        preprocessor_continues = False
        for line_number, line in enumerate(
            cls._without_comments(text).splitlines(), start=1
        ):
            if preprocessor_continues:
                preprocessor_continues = line.rstrip().endswith("\\")
                continue
            if not pending and line.lstrip().startswith("#"):
                preprocessor_continues = line.rstrip().endswith("\\")
                continue
            if not pending and line.strip() in {'extern "C" {', "}"}:
                continue
            if not pending and not line.strip():
                continue
            if not pending:
                start_line = line_number
            for character in line:
                pending += character
                if character == "{":
                    brace_depth += 1
                elif character == "}" and brace_depth:
                    brace_depth -= 1
                elif character == ";" and brace_depth == 0:
                    rows.append((start_line or line_number, pending))
                    pending = ""
                    start_line = None
            if pending:
                pending += "\n"
        return rows

    @classmethod
    def _declarations(cls, text: str, source: str) -> list[PsyqHeaderDeclaration]:
        records: list[PsyqHeaderDeclaration] = []
        for line_number, line in enumerate(
            cls._without_comments(text).splitlines(), start=1
        ):
            match = _DEFINE_RE.match(line)
            if match:
                records.append(
                    cls._record(
                        name=match.group(1),
                        kind="macro",
                        source=source,
                        line=line_number,
                        declaration=line,
                    )
                )

            tag = _STRUCT_TAG_RE.match(line)
            if tag:
                records.append(
                    cls._record(
                        name=tag.group(1),
                        kind="type",
                        source=source,
                        line=line_number,
                        declaration=line,
                    )
                )

        for line_number, statement in cls._statements(text):
            compact = " ".join(statement.split())
            if compact.startswith("typedef "):
                tail = compact[:-1]
                candidates = re.findall(_IDENTIFIER, tail)
                if candidates:
                    records.append(
                        cls._record(
                            name=candidates[-1],
                            kind="type",
                            source=source,
                            line=line_number,
                            declaration=statement,
                        )
                    )
                continue
            if "(" in compact:
                match = _FUNCTION_RE.search(compact)
                if match and not re.search(
                    rf"\(\s*\*\s*{re.escape(match.group(1))}\s*\)", compact
                ):
                    records.append(
                        cls._record(
                            name=match.group(1),
                            kind="function",
                            source=source,
                            line=line_number,
                            declaration=statement,
                        )
                    )
                continue
            if compact.startswith("extern "):
                candidates = _VARIABLE_RE.findall(compact)
                if candidates:
                    records.append(
                        cls._record(
                            name=candidates[-1],
                            kind="variable",
                            source=source,
                            line=line_number,
                            declaration=statement,
                        )
                    )
        return records

    def catalog(self) -> PsyqHeaderCatalog:
        """Build a stable, exact-name declaration catalog from official headers."""

        records: list[PsyqHeaderDeclaration] = []
        for path in sorted(self.include_root.rglob("*.h")):
            if not path.is_file():
                continue
            records.extend(
                self._declarations(
                    path.read_text(encoding="utf-8", errors="replace"),
                    path.relative_to(self.include_root).as_posix(),
                )
            )
        records.sort(
            key=lambda row: (
                row.name,
                row.kind,
                row.header,
                row.line,
                row.declaration,
            )
        )
        unique: list[PsyqHeaderDeclaration] = []
        for record in records:
            if not unique or record != unique[-1]:
                unique.append(record)
        return PsyqHeaderCatalog(declarations=tuple(unique))

    @classmethod
    def write_index(cls, root: Path, version: str) -> Path:
        include_root = repo_layout(root, psyq_version=version).psyq_include_dir
        payload = (
            cls(include_root).catalog().as_payload()
            if include_root.is_dir()
            else {"schema": HEADER_SCHEMA, "declarations": []}
        )
        output = PsyqPaths(root=root).headers(version)
        output.parent.mkdir(parents=True, exist_ok=True)
        output.write_text(
            json.dumps(payload, indent=2, sort_keys=True) + "\n", encoding="utf-8"
        )
        return output
