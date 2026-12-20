"""Registered agent context profiles."""

from __future__ import annotations

from .base import PROFILES, ContextRequest, ContextSection
from .common import (
    BOF3_PATHS,
    FULL_PATHS,
    contract_sections,
    roster_sections,
    selector_sections,
)


@PROFILES.register("agents", paths=FULL_PATHS, stable_paths=())
def agents_context(request: ContextRequest) -> list[ContextSection]:
    return roster_sections(request.root) + selector_sections(
        request.root, request.function, request.mode
    )


@PROFILES.register(
    "reverse",
    paths=(
        *BOF3_PATHS,
        ".agents/skills/bof3-re/references/reverse/mission-protocol.md",
        ".agents/skills/bof3-re/references/regional-leads.md",
    ),
    accepts_selector=True,
    stable_paths=(
        ".agents/skills/bof3-re/SKILL.md",
        ".agents/skills/bof3-re/references/reverse/mission-protocol.md",
    ),
)
def reverse_context(request: ContextRequest) -> list[ContextSection]:
    sections = selector_sections(request.root, request.function, request.mode)
    return (
        [*contract_sections(request.root, request.role), *sections]
        if request.mode == "stable"
        else sections
    )


@PROFILES.register(
    "review",
    paths=(
        *BOF3_PATHS,
        ".agents/skills/bof3-re/references/review/review-checklist.md",
        ".agents/skills/bof3-re/references/review/sharing-nonmatches.md",
    ),
    accepts_selector=True,
    stable_paths=(
        ".agents/skills/bof3-re/SKILL.md",
        ".agents/skills/bof3-re/references/review/review-checklist.md",
        ".agents/skills/bof3-re/references/review/sharing-nonmatches.md",
    ),
)
def review_context(request: ContextRequest) -> list[ContextSection]:
    sections = selector_sections(request.root, request.function, request.mode)
    return (
        [*contract_sections(request.root, request.role), *sections]
        if request.mode == "stable"
        else sections
    )


PROFILES.register("classifier")(lambda request: ())
PROFILES.register("oracle", paths=("AGENTS.md",), stable_paths=())(lambda request: ())
PROFILES.register(
    "planner",
    paths=("AGENTS.md", ".agents/skills/bof3-re/references/target-contract.md"),
    stable_paths=(".agents/skills/bof3-re/references/target-contract.md",),
)(lambda request: ())
PROFILES.register(
    "researcher", paths=(".agents/skills/bof3-re/references/target-contract.md",)
)(lambda request: ())
PROFILES.register("reviewer", paths=("AGENTS.md",), stable_paths=())(lambda request: ())
PROFILES.register(
    "scout", paths=(".agents/skills/bof3-re/references/target-contract.md",)
)(lambda request: ())
PROFILES.register(
    "worker",
    paths=(
        "AGENTS.md",
        ".agents/skills/bof3-re/references/tooling-contract.md",
        ".agents/skills/bof3-re/references/target-contract.md",
    ),
    stable_paths=(".agents/skills/bof3-re/references/tooling-contract.md",),
)(lambda request: ())
