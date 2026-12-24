"""Context profiles named for project agents; each resolves a self-contained prefill."""

from __future__ import annotations

import json

from .base import (
    PROFILES,
    ContextProfile,
    ContextRequest,
    ContextSection,
    _PREFILL_NOTE,
)
from .common import (
    BOF3_PATHS,
    roster_sections,
    selector_sections,
)


_DUTIES = {
    "bof3-performance": (
        "Assess parent and child history read-only. Count every tool call once by session and call ID, "
        "including fast calls, failures and retries. Separate calls from harness actions and variants. "
        "Report totals by tool, lane and attempt, cumulative time and missing timings. Compare recent "
        "and previous checkpoints. Measure calls before first native evidence, required startup, "
        "context refills, repeated reads/searches and detours. Flag avoidable round trips even below "
        "10 seconds; distinguish required checks from wandering. Reconcile sweep rows with attempt "
        "ledgers: join each result to its producer call and saved response. Exclude rereads and "
        "carried rows; report ambiguous wrappers separately. Count singleton and multi-variant "
        "batches, distinguish adaptive probes from "
        "batchable siblings and missed combinations. Identify the responsible prompt or code, "
        "example call IDs, scoped fix and verification. Never replay commands."
    ),
    "bof3-lifter": (
        "Lift the assigned selector only. Check original instructions, ABI, metadata and live bytes. "
        "Use one lift sweep action with a variants array for all ready alternatives on the same baseline. "
        "Include compatible combinations alongside their isolated controls. Split only for dependencies."
    ),
    "bof3-reviewer": "Independently review the supplied evidence, source, consumers and live gates. Do not edit.",
    "bof3-cleaner": "Follow the assigned cleanup route. Verify all members, compiler profiles and consumer coverage.",
    "bof3-namer": "Prove target-specific identity and ownership. Preserve ABI, typed aliases and native images.",
    "bof3-macro": "Review complete members, parameter mapping, evaluation and all native consumers. Similarity alone grants no edit.",
    "psx-emulator": "Use only the assigned runtime mission, inputs and bounds. Distinguish observations from inference.",
}


def role_prefill(
    profile: ContextProfile, request: ContextRequest, section: str | None
) -> str:
    role = profile.name
    paths = tuple(dict.fromkeys((*profile.paths, *(profile.stable_paths or ()))))
    if section is not None:
        if section not in paths or request.function or request.cleanup:
            raise ValueError(f"unknown or incompatible reference for {role}: {section}")
        path = request.root / section
        if (
            not path.resolve(strict=True).is_relative_to(request.root)
            or not path.is_file()
        ):
            raise ValueError(f"unowned context reference: {section}")
        return (
            ContextSection(section, path.read_text(encoding="utf-8")).render().lstrip()
        )
    if request.function is not None or request.cleanup is not None:
        return "".join(part.render() for part in profile.handler(request)).lstrip()
    missing = [name for name in paths if not (request.root / name).is_file()]
    if missing:
        raise ValueError(f"missing required context: {', '.join(missing)}")
    reference = next(
        (path for path in profile.stable_paths or () if "/references/" in path),
        paths[-1],
    )
    example = json.dumps(
        [{"context": {"role": role, "section": reference}}], separators=(",", ":")
    )
    instructions = (
        f"{role}: {_DUTIES[role]}\n{_PREFILL_NOTE}\n"
        "Reuse loaded skills. Hindsight: search before rediscovery, read relevant pages, reflect only for unresolved rationale. "
        "Verify against live inputs; memory never proves a match or grants writes. Credit used facts with "
        "'> 🧠 **From Hindsight memory (<page>)** — <facts>' (omit page for automatic recall or reflection). "
        "Sessions auto-retain. Send verified lessons and corrections to the parent for one coordinated write; "
        "only the assigned owner captures initiatives or ingests durable notes. Never store credentials.\n"
        "Stay within assigned selectors and write paths. Stop on unconfirmed cleanup.\n"
        "After startup, pipe a JSON array to bin/harness. One key per action; batch independent calls in order. "
        "Read status, exit_code, detail, stdout and stderr. No CLI probing. Use the assigned domain reference.\n"
        f"Refill only a missing or stale section, e.g. printf '%s\\n' '{example}' | bin/harness\n"
        "Available references (not preloaded):\n" + "\n".join(paths) + "\n"
    )
    return ContextSection("context prefill contract", instructions).render().lstrip()


@PROFILES.register(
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
    return selector_sections(request.root, request.function, request.mode)


@PROFILES.register(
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
    return selector_sections(request.root, request.function, request.mode)


@PROFILES.register(
    "bof3-cleaner",
    paths=(
        "AGENTS.md",
        ".agents/skills/bof3-re/SKILL.md",
        ".agents/skills/bof3-naming/SKILL.md",
        ".agents/skills/bof3-macros/SKILL.md",
        ".agents/skills/bof3-types/SKILL.md",
    ),
    stable_paths=(),
)
def cleaner_context(request: ContextRequest) -> list[ContextSection]:
    if request.cleanup is not None:
        from .bof3_cleanup import cleanup_sections

        return cleanup_sections(request.root, request.cleanup)
    return roster_sections(request.root)


@PROFILES.register(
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


@PROFILES.register(
    "bof3-performance",
    paths=("AGENTS.md", ".agents/skills/bof3-harness/SKILL.md"),
    stable_paths=(".agents/skills/bof3-re/references/tooling-contract.md",),
)
def performance_context(request: ContextRequest) -> list[ContextSection]:
    return roster_sections(request.root)


@PROFILES.register(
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


@PROFILES.register(
    "psx-emulator",
    paths=("AGENTS.md",),
    stable_paths=(".agents/skills/psx-emulator/SKILL.md",),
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
