"""Screen rendered candidates before assigning native work."""

from __future__ import annotations

from collections.abc import Callable, Iterable
from hashlib import sha256
import re

from harness.common.lexicon import c_preprocessing_tokens, mask_c_text
from harness.domain.functions import select_function_record
from harness.domain.policy import validate_matching_text
from harness.match.sweep_receipts import token_fingerprint

from .declarations import ReviewedDeclaration
from .models import Digest, Proposal, Text, Value
from .transformations import Transformations, _LOCAL


def _access_types(block: str, widths: tuple[tuple[str, str, str], ...]):
    local_names = {name for name, _, _ in widths}
    lines = []
    for line in block.splitlines():
        match = _LOCAL.fullmatch(line)
        if match and match["name"] in local_names:
            line = f"local_integer {match['name']};"
        lines.append(line)
    text = "\n".join(lines)
    types = re.findall(
        r"\b(?:const|volatile|restrict|[su](?:8|16|32|64)|short|long|char|int|unsigned|signed)\b|\(\s*[A-Za-z_]\w*\s*\*+\s*\)",
        text,
    )
    accesses = tuple(
        c_preprocessing_tokens(m.group())
        for m in re.finditer(r"\(\s*[^;()]*\*\s*\)|\bFIELD_REF\s*\(\s*\w+\s*,", text)
    )
    return types, accesses


class Eligible(Value):
    identity: Digest
    source: Digest
    proposals: tuple[Proposal, ...]
    declaration: Digest | None


class Rejection(Value):
    proposal: Digest
    reason: Text


class BodyReview(Value):
    baseline: Digest
    candidate: Digest
    reviewer: Text
    arithmetic: Text
    accesses: Text
    control_flow: Text
    ranges: tuple[tuple[Text, Text], ...] = ()


class ReviewNeeded(ValueError):
    pass


class Screening(Value):
    eligible: tuple[Eligible, ...]
    rejected: tuple[Rejection, ...]
    pending: tuple[Proposal, ...] = ()


class Eligibility:
    def __init__(
        self,
        forms: Transformations,
        *,
        prior: Callable[[bytes], bool],
        declaration: ReviewedDeclaration | None = None,
        review: Callable[[str, bytes], BodyReview | None] | None = None,
    ):
        self.forms = forms
        self.review = review
        self.local_edits = frozenset(forms.local_forms())
        self.prior = prior
        self.declaration = declaration
        self.targets = {
            i.target for i in forms.evidence.instructions if i.original != i.current
        }
        self.trace = {o.line: o for o in forms.evidence.observations}

    def _check(self, proposal: Proposal) -> tuple[bytes, Proposal]:
        forms = self.forms
        hypothesis = proposal.hypothesis
        if hypothesis.target not in self.targets:
            raise ValueError("prediction does not target a mismatch")
        observation = self.trace.get(hypothesis.line)
        if hypothesis.stage != "emitted" and (
            not observation
            or not observation.rtl
            or (
                hypothesis.stage == "cse"
                and (not observation.cse or observation.rtl == observation.cse)
            )
        ):
            raise ValueError("unsupported compiler observation")
        text = forms.render(proposal.edits, self.declaration)
        validate_matching_text(text)
        record = select_function_record(text, forms.evidence.baseline.start)
        if record.kind != "function":
            raise ValueError("expected an ordinary member")
        body_edits = tuple(
            e
            for e in proposal.edits
            if not self.declaration or e != self.declaration.facts.replacement
        )
        widths = forms.local_widths(text)
        needs_review = bool(widths)
        for edit in body_edits:
            before = "".join(forms.lines[edit.start - 1 : edit.end]).rstrip("\r\n")
            after = edit.replacement
            if "#" in after or "\\" in after or mask_c_text(after) != after:
                raise ValueError("unsupported directive, splice or comment")
            if _access_types(before, widths) != _access_types(after, widths):
                raise ValueError("unsupported memory width, cast or qualifier change")
            if before == after or edit in self.local_edits:
                continue
            if self._external_events(before, widths) != self._external_events(
                after, widths
            ):
                raise ValueError("changed call or observable access order")
            needs_review = True
        if needs_review:
            baseline = forms.evidence.baseline.digest()
            review = self.review(baseline, text.encode()) if self.review else None
            if (
                not review
                or review.baseline != baseline
                or review.candidate != sha256(text.encode()).hexdigest()
            ):
                raise ReviewNeeded("independent semantic review required")
            if widths and tuple(name for name, _ in review.ranges) != tuple(
                name for name, _, _ in widths
            ):
                raise ValueError(
                    "independent range evidence required for each changed local"
                )
        reads, writes = forms.accesses(body_edits)
        return text.encode(), proposal.model_copy(
            update={"reads": reads, "writes": writes}
        )

    def _external_events(self, block: str, widths=()) -> tuple[str, ...]:
        events = []
        if widths:
            names = {name for name, _, _ in widths}
            block = "\n".join(
                line
                for line in block.splitlines()
                if not ((m := _LOCAL.fullmatch(line)) and m["name"] in names)
            )
        for match in re.finditer(
            r"\b([A-Za-z_]\w*)\b\s*(\(|\[|->|\.|\+\+|--|[+*/-]?=(?!=))?",
            mask_c_text(block),
        ):
            name, op = match.groups()
            if name in {"if", "else", "return", "while", "for", "sizeof"}:
                continue
            if name not in self.forms.locals or op in {"(", "[", "->", "."}:
                events.append(name + (op or ""))
        return tuple(events)

    def screen(self, proposals: Iterable[Proposal]) -> Screening:
        grouped = {}
        rejected = []
        pending = []
        context = self.declaration.digest() if self.declaration else None
        for proposal in sorted(proposals, key=lambda p: p.digest()):
            try:
                content, checked = self._check(proposal)
            except ReviewNeeded:
                content = self.forms.render(proposal.edits, self.declaration).encode()
                if self.prior(content):
                    rejected.append(
                        Rejection(
                            proposal=proposal.digest(),
                            reason="previously measured source",
                        )
                    )
                else:
                    pending.append(proposal)
                continue
            except ValueError as error:
                rejected.append(
                    Rejection(proposal=proposal.digest(), reason=str(error))
                )
                continue
            source = sha256(content).hexdigest()
            key = token_fingerprint(content.decode()) or source
            if source == self.forms.evidence.baseline.source_sha256 or self.prior(
                content
            ):
                rejected.append(
                    Rejection(
                        proposal=proposal.digest(),
                        reason="baseline or previously measured source",
                    )
                )
                continue
            if key in grouped:
                rejected.append(
                    Rejection(
                        proposal=proposal.digest(),
                        reason="duplicate rendered candidate",
                    )
                )
                grouped[key][1].append(checked)
            else:
                grouped[key] = (source, [checked])
        eligible = []
        for key, (source, items) in grouped.items():
            identity = sha256(
                f"{self.forms.evidence.baseline.digest()}:{context}:{key}".encode()
            ).hexdigest()
            eligible.append(
                Eligible(
                    identity=identity,
                    source=source,
                    proposals=tuple(items),
                    declaration=context,
                )
            )
        return Screening(
            eligible=tuple(eligible), rejected=tuple(rejected), pending=tuple(pending)
        )
