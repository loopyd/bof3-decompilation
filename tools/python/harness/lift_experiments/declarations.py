"""Resolve local prototype edits against independent type and consumer evidence."""

from __future__ import annotations

from collections.abc import Callable
from hashlib import sha256
from pathlib import Path
from typing import Literal, Self

from pydantic import model_validator

from harness.common.files import read_file
from harness.domain.c_context import declaration_records
from harness.domain.claims import manifest_source_paths
from harness.domain.ids import parse_function_id
from harness.domain.manifests import load_target_manifests
from harness.domain.registry import resolve_function
from harness.familiars.calls import call_graph
from harness.familiars.consumers import SourceScan
from harness.familiars.resolution import read_facts
from harness.types.inputs import type_input_digest, type_input_rows

from .models import Baseline, Digest, Edit, Text, Value


class Consumer(Value):
    selector: Text
    source: Digest
    target_inputs: Digest
    compiler: Text
    image: Digest


class DeclarationFacts(Value):
    baseline: Digest
    owner: Text
    helper: Text
    callee: Text
    prototype: Edit
    replacement: Edit
    caller_bytes: Digest
    callee_bytes: Digest
    type_inputs: Digest
    consumers: tuple[Consumer, ...]

    @model_validator(mode="after")
    def validate_scope(self) -> Self:
        before, after = self.prototype, self.replacement
        if before == after or (before.start, before.end) != (after.start, after.end):
            raise ValueError("expected one changed prototype span")
        for edit in (before, after):
            rows = declaration_records(edit.replacement)
            if (
                len(rows) != 1
                or rows[0].kind not in {"prototype", "extern"}
                or len(rows[0].declarators) != 1
                or rows[0].declarators[0].kind != "prototype"
                or rows[0].declarators[0].diagnostic
                or rows[0].names != (self.helper,)
                or rows[0].diagnostic
                or rows[0].statement.strip() != edit.replacement.strip()
                or edit.replacement.count(";") != 1
                or "#" in edit.replacement
            ):
                raise ValueError("expected a standalone helper declaration")
        selectors = tuple(c.selector for c in self.consumers)
        if (
            not selectors
            or selectors != tuple(sorted(set(selectors)))
            or any(parse_function_id(s).target.value != self.owner for s in selectors)
        ):
            raise ValueError("incomplete or shared consumer set")
        return self


class TypeReview(Value):
    facts_digest: Digest
    reviewer: Text
    caller_evidence: Text
    callee_evidence: Text
    abi: Literal["compatible"]
    abi_evidence: Text
    expected_result: Text


class ReviewedDeclaration(Value):
    facts: DeclarationFacts
    review: TypeReview

    @model_validator(mode="after")
    def check_review(self) -> Self:
        if (
            self.facts.digest() != self.review.facts_digest
            or self.review.abi != "compatible"
        ):
            raise ValueError(
                "type review does not cover current declaration and consumers"
            )
        return self

    def require_current(self, current: DeclarationFacts) -> None:
        if self.facts != current or self.review.facts_digest != current.digest():
            raise ValueError("declaration scope changed; fresh review required")

    def check_source(self, baseline: Baseline, text: str) -> None:
        facts = self.facts
        pre = facts.prototype
        caller = next(
            (c for c in facts.consumers if c.selector == baseline.selector), None
        )
        if (
            facts.baseline != baseline.digest()
            or facts.caller_bytes != baseline.original_sha256
            or not caller
            or (caller.source, caller.target_inputs, caller.compiler)
            != (baseline.source_sha256, baseline.target_inputs, baseline.compiler)
            or sha256(text.encode()).hexdigest() != baseline.source_sha256
            or "\n".join(text.splitlines()[pre.start - 1 : pre.end]) != pre.replacement
        ):
            raise ValueError("stale declaration evidence")


class DeclarationResolver:
    def __init__(
        self,
        root: Path,
        measure: Callable[[str], Consumer],
        review: Callable[[DeclarationFacts], TypeReview | None],
    ):
        self.root = root
        self.measure = measure
        self.review = review

    def resolve(
        self, baseline: Baseline, helper: str, callee: str, replacement: Edit
    ) -> ReviewedDeclaration:
        ref = parse_function_id(baseline.selector)
        target = ref.target.value
        destination = parse_function_id(callee)
        source = self.root / baseline.source
        manifests = load_target_manifests(self.root)
        owners = [
            name
            for name, m in manifests.items()
            if source in manifest_source_paths(self.root, m)
        ]
        if owners != [target] or resolve_function(self.root, ref).source != source:
            raise ValueError("shared or ambiguous declaration: route to bof3-types")
        text = read_file(self.root, baseline.source, max_bytes=4 << 20).decode()
        pre = Edit(
            start=replacement.start,
            end=replacement.end,
            replacement="\n".join(
                text.splitlines()[replacement.start - 1 : replacement.end]
            ),
        )
        with read_facts(self.root) as facts:
            addresses = [
                s.address
                for s in facts.map(target)[0]
                if s.name == helper and not s.is_alias
            ]
            caller_image = facts.image(target).body(ref.address)
            callee_image = facts.image(destination.target.value).body(
                destination.address
            )
        if addresses != [destination.address] or not caller_image or not callee_image:
            raise ValueError(
                "unresolved helper or missing original caller/callee evidence"
            )
        calls = call_graph(self.root, baseline.selector)
        if not any(
            edge.status == "confirmed"
            and edge.destination
            and edge.destination.target == destination.target.value
            and edge.destination.address == destination.address
            for edge in calls
        ):
            raise ValueError("unconfirmed original call")
        selectors, errors = SourceScan(
            self.root, manifests=manifests, include_dependencies=True
        ).consumers(target, {helper})
        ids = sorted({str(parse_function_id(s)) for s in selectors})
        if errors or baseline.selector not in ids:
            raise ValueError("incomplete consumer coverage: route to bof3-types")
        consumers = tuple(self.measure(s) for s in ids)
        if [c.selector for c in consumers] != ids:
            raise ValueError("consumer generation missing")
        scope = DeclarationFacts(
            baseline=baseline.digest(),
            owner=target,
            helper=helper,
            callee=str(destination),
            prototype=pre,
            replacement=replacement,
            caller_bytes=sha256(caller_image).hexdigest(),
            callee_bytes=sha256(callee_image).hexdigest(),
            type_inputs=type_input_digest(
                type_input_rows(self.root, manifests[target])
            ),
            consumers=consumers,
        )
        review = self.review(scope)
        if review is None:
            raise ValueError("independent type review required")
        approved = ReviewedDeclaration(facts=scope, review=review)
        approved.check_source(baseline, text)
        return approved
