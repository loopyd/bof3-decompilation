"""Context profiles named for project agents; each resolves a self-contained prefill."""

from __future__ import annotations

from .base import ContextRequest, ContextSection, _context_profile
from .common import (
    BOF3_PATHS,
    contract_sections,
    roster_sections,
    selector_sections,
)


def _reverse_sections(request: ContextRequest) -> list[ContextSection]:
    sections = selector_sections(request.root, request.function, request.mode)
    return (
        [*contract_sections(request.root, "reverse"), *sections]
        if request.mode == "stable"
        else sections
    )


def _review_sections(request: ContextRequest) -> list[ContextSection]:
    sections = selector_sections(request.root, request.function, request.mode)
    return (
        [*contract_sections(request.root, "review"), *sections]
        if request.mode == "stable"
        else sections
    )


@_context_profile(
    "bof3-lifter",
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
def lifter_context(request: ContextRequest) -> list[ContextSection]:
    return _reverse_sections(request)


@_context_profile(
    "bof3-reviewer",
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
def reviewer_context(request: ContextRequest) -> list[ContextSection]:
    return _review_sections(request)


@_context_profile(
    "bof3-cleaner",
    paths=(
        "AGENTS.md",
        ".agents/skills/bof3-re/SKILL.md",
        ".agents/skills/bof3-naming/SKILL.md",
        ".agents/skills/bof3-macros/SKILL.md",
        ".agents/skills/bof3-types/SKILL.md",
    ),
    stable_paths=(
        "AGENTS.md",
        ".agents/skills/bof3-re/SKILL.md",
        ".agents/skills/bof3-naming/SKILL.md",
        ".agents/skills/bof3-macros/SKILL.md",
        ".agents/skills/bof3-types/SKILL.md",
    ),
)
def cleaner_context(request: ContextRequest) -> list[ContextSection]:
    return roster_sections(request.root)


@_context_profile(
    "bof3-macro",
    paths=(
        "AGENTS.md",
        ".agents/skills/bof3-macros/SKILL.md",
        ".agents/skills/bof3-macros/references/selection.md",
        ".agents/skills/bof3-macros/references/application.md",
        ".agents/skills/bof3-macros/references/existing-abstractions.md",
    ),
    stable_paths=(
        "AGENTS.md",
        ".agents/skills/bof3-macros/SKILL.md",
        ".agents/skills/bof3-macros/references/selection.md",
        ".agents/skills/bof3-macros/references/application.md",
        ".agents/skills/bof3-macros/references/existing-abstractions.md",
    ),
)
def macro_context(request: ContextRequest) -> list[ContextSection]:
    return roster_sections(request.root)


@_context_profile(
    "bof3-namer",
    paths=(
        "AGENTS.md",
        ".agents/skills/bof3-naming/SKILL.md",
        ".agents/skills/bof3-naming/references/lane-playbook.md",
        ".agents/skills/bof3-naming/references/rules.md",
    ),
    stable_paths=(
        "AGENTS.md",
        ".agents/skills/bof3-naming/SKILL.md",
        ".agents/skills/bof3-naming/references/lane-playbook.md",
        ".agents/skills/bof3-naming/references/rules.md",
    ),
)
def namer_context(request: ContextRequest) -> list[ContextSection]:
    return roster_sections(request.root)


@_context_profile(
    "psx-emulator",
    paths=("AGENTS.md",),
    stable_paths=("AGENTS.md",),
)
def emulator_context(request: ContextRequest) -> list[ContextSection]:
    sections = []
    skill = request.root / ".agents/skills/psx-emulator/SKILL.md"
    if skill.is_file():
        sections.append(
            ContextSection(
                ".agents/skills/psx-emulator/SKILL.md",
                skill.read_text(encoding="utf-8"),
            )
        )
    return [*sections, *roster_sections(request.root)]
