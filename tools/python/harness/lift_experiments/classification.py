"""Describe observable instruction differences and competing explanations."""

from __future__ import annotations

from collections import defaultdict
import re

from harness.match.sweep_dependencies import dependency_edges

from .evidence import Evidence, Observation
from .models import Cause, Count, Structure, Text, Value

_REGISTER = re.compile(r"\b(?:zero|at|[vaskt]\d|gp|sp|fp|ra)\b")
_MEMORY = {"lb", "lbu", "lh", "lhu", "lw", "sb", "sh", "sw"}
_ARITHMETIC = {
    "addiu",
    "addu",
    "subu",
    "sll",
    "srl",
    "sra",
    "mult",
    "multu",
    "div",
    "divu",
    "mflo",
    "mfhi",
    "neg",
    "negu",
    "andi",
    "ori",
    "xor",
}


class Finding(Value):
    target: int
    extra: Count | None
    observed: Text
    hypotheses: tuple[Cause, ...]
    related: tuple[int, ...] = ()


class Classification(Value):
    observations: tuple[Observation, ...]
    findings: tuple[Finding, ...]
    gaps: tuple[Text, ...]


def _shape(text: str) -> str:
    return _REGISTER.sub("#", text)


def _relationships(stream):
    edges = defaultdict(set)
    for use, operand, producer, producer_op, use_op in dependency_edges(
        [line for _, line in stream]
    ):
        edges[stream[use][0]].add((operand, stream[producer][0], producer_op, use_op))
    return edges


def structure(evidence: Evidence, cause: Cause, target: int) -> Structure:
    center = target if target >= 0 else -target - 1
    if center > evidence.baseline.original or target == evidence.baseline.original:
        raise ValueError("target outside original range")
    code = [
        row.original
        for row in evidence.instructions
        if row.original and center - 4 <= row.boundary <= center + 4
    ]
    return Structure(
        compiler_profile=evidence.profile,
        residual=cause,
        operations=tuple(
            re.sub(r"-?(?:0x[0-9a-f]+|\d+)", "N", _shape(line)) for line in code
        ),
        dependencies=tuple(
            sorted(
                (use, operand, producer)
                for use, operand, producer, _, _ in dependency_edges(code)
            )
        ),
    )


def classify(evidence: Evidence) -> Classification:
    rows = evidence.instructions
    original = [(i, r.original) for i, r in enumerate(rows) if r.original]
    current = [(i, r.current) for i, r in enumerate(rows) if r.current]
    before, after = _relationships(original), _relationships(current)
    moved = defaultdict(list)
    for i, line in current:
        if rows[i].original != line:
            moved[_shape(line)].append(i)
    findings = []
    for i, row in enumerate(rows):
        if row.original == row.current:
            continue
        lhs = row.original or ""
        rhs = row.current or ""
        candidates = [j for j in moved[_shape(lhs)] if j != i]
        j = (
            min(candidates, key=lambda k: (rows[k].current != lhs, abs(i - k), k))
            if candidates
            else i
        )
        other = rows[j].current or ""
        causes: list[Cause] = []
        facts = [f"{lhs or 'extra'} -> {rhs or 'absent'}"]
        if i != j:
            causes.append("scheduling")
            facts.append(f"similar operation at aligned row {j}: {other}")
        if lhs and other and _shape(lhs) == _shape(other) and lhs != other:
            causes.append("allocation")
            facts.append(
                f"operands {_REGISTER.findall(lhs)} vs {_REGISTER.findall(other)}"
            )
        a, b = lhs.partition(" ")[0], rhs.partition(" ")[0]
        if a in _MEMORY and b in _MEMORY and a != b and a[0] == b[0]:
            causes.append("width")
        if {a, b} == {"sra", "srl"}:
            causes.append("width")
        if "lui" in (a, b) or (
            a in _MEMORY and b in _MEMORY and lhs.split(",")[-1] != rhs.split(",")[-1]
        ):
            causes.append("address")
        if a != b and (a in _ARITHMETIC or b in _ARITHMETIC):
            causes.append("lowering")
        if a.startswith(("b", "j")) or b.startswith(("b", "j")):
            causes.append("control")
        if lhs and other and before[i] != after[j]:
            causes.append("dependency")
            facts.append(f"producer edges {sorted(before[i])} vs {sorted(after[j])}")
            if "allocation" in causes or i != j:
                causes.append("lifetime")
        elif i != j and before[i]:
            causes.append("lifetime")
            facts.append("same producer at a different use distance")
        related = tuple(rows[k].target for k in candidates)
        findings.append(
            Finding(
                target=row.target,
                extra=row.extra,
                observed="; ".join(facts),
                hypotheses=tuple(causes or ["unknown"]),
                related=related,
            )
        )
    return Classification(
        observations=evidence.observations, findings=tuple(findings), gaps=evidence.gaps
    )
