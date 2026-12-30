"""Source-linked compiler observations and testable native instruction predictions."""

import re
from typing import Literal

from pydantic import BaseModel, Field

from harness.match.compiler_variants import statement_rtl


class Probe(BaseModel, strict=True, extra="forbid"):
    line: int = Field(ge=0)
    stage: Literal["rtl", "cse", "emitted"]
    cause: Literal["allocation", "scheduling", "lowering", "aliasing"]
    fix: int
    why: str = Field(min_length=12, max_length=180)


_OPERATION = re.compile(
    r"(?<!\(call )(\(set )?\(mem(?:/[a-z]+)?:(\w+)"
    r"|\((ashift|ashiftrt|lshiftrt|mult|div|udiv|minus|plus|truncate|subreg|"
    r"sign_extend|zero_extend|neg|if_then_else|and|ior|xor)(?=[: ])"
)


def _operations(block):
    operations = []
    for statement in re.split(r"(?=\((?:insn|jump_insn|call_insn) )", block):
        for match in _OPERATION.finditer(statement.partition("(expr_list:")[0]):
            operations.append(match[3] or ("W" if match[1] else "R") + match[2])
    return " ".join(operations)


def compiler_observations(diff):
    passes = diff["compiler"]["passes"]
    blocks = {}
    for stage in ("rtl", "cse"):
        data = passes.get(stage, {})
        if data.get("available"):
            for line, block in statement_rtl(data, diff["source"]).items():
                if ops := _operations(block):
                    blocks.setdefault(str(line), {})[stage] = ops
    trace = {}
    for line, pair in blocks.items():
        rtl, cse = pair.get("rtl"), pair.get("cse")
        if rtl == cse:
            trace[line] = {"both": rtl[:84]}
        else:
            trace[line] = {key: value[:84] for key, value in pair.items()}
    window = diff.get("instruction_window", diff["window"])
    targets = {}
    index = 0
    for row in window["rows"]:
        if row["differs"]:
            if window["rows"][0]["index"] != 0:
                break
            key = index if row["original"] else -index - 1
            targets.setdefault(str(key), row["original"] or "remove extra instruction")
        index += row["original"] is not None
    if not targets:
        first = diff["first_mismatch"]
        key = first["original_index"]
        if key is None:
            key = -first["current_index"] - 1
        targets[str(key)] = first["original"] or "remove extra instruction"

    def priority(line):
        pair = trace[line]
        if "rtl" in pair and "cse" in pair:
            return 0
        if "both" in pair:
            return 1
        return 2

    return dict(
        trace={line: trace[line] for line in sorted(trace, key=priority)},
        targets=targets,
    )


def validate_probes(plans, evidence):
    for plan in plans:
        probe = plan.probe
        if (
            not probe
            or len(probe.why.strip()) < 12
            or str(probe.fix) not in evidence["targets"]
        ):
            raise ValueError(
                f"{plan.name}: require probe with rationale and fix from targets"
            )
        trace = evidence["trace"]
        pair = trace.get(str(probe.line))
        if not trace and probe.line == 0 and probe.stage == "emitted":
            continue
        if not pair:
            raise ValueError(f"{plan.name}: cite a source line from trace")
        if probe.stage == "rtl" and not ("rtl" in pair or "both" in pair):
            raise ValueError(f"{plan.name}: no RTL observation on cited line")
        if probe.stage == "cse" and not (
            "rtl" in pair and "cse" in pair and pair["rtl"] != pair["cse"]
        ):
            raise ValueError(
                f"{plan.name}: no observed RTL to CSE change on cited line"
            )


def prediction_result(probe, attribution):
    if attribution is None:
        return "unverified"
    return "fixed" if probe["fix"] in attribution["fixed"] else "missed"
