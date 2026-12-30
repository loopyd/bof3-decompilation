"""Generate evidence-linked edits and render against a pinned C member."""

from __future__ import annotations

from hashlib import sha256
from itertools import islice
import re

from harness.common.lexicon import mask_c_text
from harness.domain.functions import select_function_record
from harness.match.compiler_variants import compiler_variants
from harness.match.probe_selection import transformation_family

from .classification import Classification
from .declarations import ReviewedDeclaration
from .evidence import Evidence
from .models import Edit, Hypothesis, Proposal


_LOCAL = re.compile(
    r"^[ \t]*(?P<type>[su](?:8|16|32|64))[ \t]+(?P<name>[a-zA-Z_]\w*)[ \t]*;[ \t]*$"
)
_ASSIGN = re.compile(r"^(\s*)([A-Za-z_]\w*)\s*=\s*(.*?)\s*;\s*$")
_MAGNITUDE = re.compile(r"(\w+) >= 0 \? \1 : -\1")


def select_forms(text: str, diff: dict, hints: dict):
    signals = {
        "width": ("width", "shift", "signed", "mask", "counter"),
        "address": ("base", "index", "store", "address", "reload"),
        "register": ("temp", "register", "lifetime", "constant"),
        "ordering": ("store", "order", "schedul", "delay"),
    }
    preferred = tuple(
        word
        for kind, words in signals.items()
        if hints.get(kind, {}).get("first_pass_lines")
        for word in words
    )
    return sorted(
        compiler_variants(text, diff, hints),
        key=lambda form: not any(word in form["name"] for word in preferred),
    )


class Transformations:
    def __init__(self, text: str, evidence: Evidence):
        if sha256(text.encode()).hexdigest() != evidence.baseline.source_sha256:
            raise ValueError("source drift")
        self.text = text
        self.evidence = evidence
        self.lines = text.splitlines(keepends=True)
        record = select_function_record(text, evidence.baseline.start)
        opening = mask_c_text(text).index(
            "{", record.implementation_start, record.implementation_end
        )
        self.first = text.count("\n", 0, opening) + 2
        self.last = text.count("\n", 0, record.implementation_end)
        self.locals = {
            match["name"]
            for line in self.lines[self.first - 1 : self.last]
            if (match := _LOCAL.fullmatch(line.rstrip("\r\n")))
        }

    def local_widths(self, rendered: str) -> tuple[tuple[str, str, str], ...]:
        record = select_function_record(rendered, self.evidence.baseline.start)
        masked = mask_c_text(rendered)
        opening = masked.index(
            "{", record.implementation_start, record.implementation_end
        )
        body = masked[opening + 1 : record.implementation_end - 1]
        original = mask_c_text("".join(self.lines[self.first - 1 : self.last]))

        def declarations(block):
            result = []
            depth = 0
            for line in block.splitlines():
                if depth == 0 and (m := _LOCAL.fullmatch(line)):
                    result.append((m["name"], m["type"]))
                depth += line.count("{") - line.count("}")
            return result

        before, after = declarations(original), declarations(body)
        changes = []
        for name, kind in before:
            types = [new for local, new in after if local == name]
            if not types or all(new == kind for new in types):
                continue
            if (
                any(
                    sum(
                        1
                        for line in block.splitlines()
                        if (m := _LOCAL.fullmatch(line)) and m["name"] == name
                    )
                    != 1
                    for block in (original, body)
                )
                or len(types) != 1
                or sum(local == name for local, _ in before) != 1
            ):
                raise ValueError("ambiguous local width change")
            for block in (original, body):
                if re.search(
                    rf"(?:&|\bsizeof\b|\b_Alignof\b)\s*(?:\(\s*)*\b{name}\b|\b{name}\s*(?:\[|->|\.)|(?:\.|->)\s*\b{name}\b",
                    block,
                ):
                    raise ValueError("local storage width is observable")
            changes.append((name, kind, types[0]))
        return tuple(sorted(changes))

    def render(
        self, edits: tuple[Edit, ...], declaration: ReviewedDeclaration | None = None
    ) -> str:
        if declaration:
            declaration.check_source(self.evidence.baseline, self.text)
            if (
                declaration.facts.replacement not in edits
                or declaration.facts.replacement.end >= self.first - 1
            ):
                raise ValueError("unbound or nonlocal prototype replacement")
        output = []
        previous = 0
        for edit in edits:
            if (
                not self.first <= edit.start <= edit.end <= self.last
                and not (declaration and edit == declaration.facts.replacement)
            ) or edit.start <= previous:
                raise ValueError("edit outside owned body or overlapping")
            output.extend(self.lines[previous : edit.start - 1])
            newline = "\r\n" if self.lines[edit.end - 1].endswith("\r\n") else "\n"
            output.append(newline.join(edit.replacement.splitlines()) + newline)
            previous = edit.end
        return "".join(output + self.lines[previous:])

    def accesses(
        self, edits: tuple[Edit, ...]
    ) -> tuple[tuple[str, ...], tuple[str, ...]]:
        reads, writes = set(), set()
        for edit in edits:
            if edit in self.local_forms() and edit.start == edit.end:
                name = _ASSIGN.fullmatch(self.lines[edit.start - 1])[2]
                reads.add(name)
                writes.add(name)
                continue
            for line in [
                *self.lines[edit.start - 1 : edit.end],
                *edit.replacement.splitlines(),
            ]:
                match = _ASSIGN.fullmatch(line)
                if match:
                    writes.add(match[2])
                    line = match[3]
                else:
                    writes.add("*")
                reads.update(re.findall(r"\b[A-Za-z_]\w*\b", mask_c_text(line)))
                if re.search(r"\[|->|\*|\w+\s*\(", line):
                    reads.add("*")
        return tuple(sorted(reads)), tuple(sorted(writes))

    def _forms(self, diff, hints):
        yield from select_forms(self.text, diff, hints)
        yield from self._local_forms()

    def local_forms(self):
        return tuple(
            Edit.model_validate(form["edits"][0]) for form in self._local_forms()
        )

    def _local_forms(self):
        for n in range(self.first, self.last + 1):
            line = self.lines[n - 1].rstrip("\r\n")
            assign = _ASSIGN.fullmatch(line)
            if not assign or assign[2] not in self.locals:
                continue
            indent, name, expr = assign.groups()
            if _MAGNITUDE.fullmatch(expr) and expr.startswith(name + " "):
                yield dict(
                    name=f"invert-magnitude-{n}",
                    edits=[
                        dict(
                            start=n,
                            end=n,
                            replacement=f"{indent}{name} = {name} < 0 ? -{name} : {name};",
                        )
                    ],
                )
                yield dict(
                    name=f"conditional-magnitude-{n}",
                    edits=[
                        dict(
                            start=n,
                            end=n,
                            replacement=f"{indent}if ({name} < 0) {{\n{indent}  {name} = -{name};\n{indent}}}",
                        )
                    ],
                )
            if n >= self.last:
                continue
            other = _ASSIGN.fullmatch(self.lines[n])
            if not other or other[2] not in self.locals or other[2] == name:
                continue
            if not all(
                re.fullmatch(r"[A-Za-z_]\w*|[0-9]+", v)
                and (v.isdigit() or v in self.locals)
                for v in (expr, other[3])
            ):
                continue
            if other[2] == expr or name == other[3] or other[1] != indent:
                continue
            yield dict(
                name=f"order-locals-{n}",
                edits=[
                    dict(
                        start=n,
                        end=n + 1,
                        replacement=self.lines[n].rstrip("\r\n") + "\n" + line,
                    )
                ],
            )

    def generate(
        self, diff: dict, hints: dict, classification: Classification, limit: int
    ) -> tuple[Proposal, ...]:
        if limit < 1 or diff["selector"] != self.evidence.baseline.selector:
            raise ValueError("invalid candidate scope")
        proposals = []
        for form in islice(self._forms(diff, hints), limit):
            edits = tuple(
                sorted(
                    (Edit.model_validate(e) for e in form["edits"]),
                    key=lambda e: e.start,
                )
            )
            family = transformation_family(form["name"])
            cause = (
                "control"
                if "magnitude" in family
                else "scheduling"
                if "order" in family
                else "width"
                if "signed" in family
                else "allocation"
            )
            targets = [
                f
                for f in classification.findings
                if cause in f.hypotheses and f.extra is None
            ]
            if not targets:
                continue
            target = targets[0]
            reads, writes = self.accesses(edits)
            proposals.append(
                Proposal(
                    family=family,
                    origin="generated",
                    edits=edits,
                    reads=reads,
                    writes=writes,
                    hypothesis=Hypothesis(
                        cause=cause,
                        target=target.target,
                        line=edits[0].start,
                        stage="emitted",
                        reason=f"{family} tests {cause} at {target.target}: {target.observed}",
                    ),
                )
            )
        return tuple(proposals)
