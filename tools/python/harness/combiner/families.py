"""Partition standalone macro invocations by binding and native build profile."""

from __future__ import annotations

from collections import defaultdict
from pathlib import Path

from harness.common.lexicon import c_identifiers
from harness.domain.functions import parse_function_records


class InvocationFamilies:
    def __init__(self, root: Path, target: str) -> None:
        self.root = root
        self.target = target
        self._groups = defaultdict(list)
        self._implementations = {}
        self._source_members = {}
        self._addresses = {}

    def add(self, row: dict, boundary) -> None:
        facts = row["relationships"]
        profile = row["profile"]
        if not facts or not profile or row["findings"] or row["target"] != self.target:
            return
        source = row["source"]
        if (
            not boundary
            or boundary.kind != "c"
            or boundary.source != source
            or not boundary.virtual_size
        ):
            return
        templates = [
            use
            for use in facts["macros"]
            if use["classification"] == "body_emitting_template"
            and use["definition_id"]
            and not use["generated"]
            and use["source_path"] == source
        ]
        if len(templates) != 1:
            return
        template = templates[0]
        if source not in self._implementations:
            self._source_members[source] = facts["source_members"]
            text = (self.root / source).read_text(encoding="utf-8")
            self._implementations[source] = {
                record.address: (
                    record,
                    text[record.implementation_start : record.implementation_end],
                    text.count("\n", 0, record.implementation_start) + 1,
                )
                for record in parse_function_records(text)
                if record.kind == "template"
            }
        implementation = self._implementations[source].get(boundary.virtual_start)
        if not implementation:
            raise ValueError(f"missing attached invocation: {row['selector']}")
        record, invocation, line = implementation
        if record.spelling != template["name"] or line != template["source_line"]:
            raise ValueError(f"invocation and index disagree: {row['selector']}")
        names = c_identifiers(template["arguments"] or "")
        variants = sorted(
            {
                use["name"]
                for use in facts["macros"]
                if use["classification"] == "object_like"
                and use["name"] in names
                and use["definition_id"]
                and use["source_path"] == source
                and line <= use["source_line"] <= line + invocation.count("\n")
            }
        )
        key = (
            template["definition_id"],
            profile["compiler_id"],
            tuple(profile["arguments"]),
        )
        self._addresses[row["selector"]] = boundary.virtual_start
        self._groups[key].append(
            {
                "selector": row["selector"],
                "source": source,
                "line": line,
                "invocation": invocation,
                "variant_candidates": variants,
                "metadata_line": row["line"],
                "reviewed_size": boundary.virtual_size,
            }
        )

    def rows(self) -> list[dict]:
        families = []
        for (definition, compiler, arguments), members in sorted(self._groups.items()):
            if len(members) < 2:
                continue
            members.sort(key=lambda member: self._addresses[member["selector"]])
            sources = list(dict.fromkeys(member["source"] for member in members))
            families.append(
                {
                    "target": self.target,
                    "definition_id": definition,
                    "profile": {"compiler_id": compiler, "arguments": list(arguments)},
                    "sources": sources,
                    "already_grouped": len(sources) == 1,
                    "source_members": {
                        source: self._source_members[source] for source in sources
                    },
                    "members": members,
                    "review_required": True,
                }
            )
        return families
