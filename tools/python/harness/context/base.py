"""Registration, validation, and rendering for agent context profiles."""

from __future__ import annotations

from collections.abc import Callable, Iterable
from importlib import import_module
from pathlib import Path
from threading import RLock

from harness.common.models import HarnessRecord, dataclass

from ..domain.ids import FunctionId


_PREFILL_NOTE = (
    "This command is the run's context prefill. Do not rerun it or reread an "
    "emitted path unless a named evidence gap requires newer or unbundled facts. "
    "The working directory is the repository root; use relative commands without cd."
)


@dataclass(frozen=True)
class SelectedSkill(HarnessRecord):
    """One fail-closed skill route and its direct route references."""

    name: str
    body: str
    direct_references: tuple[str, ...]


@dataclass(frozen=True)
class CleanupRequest(HarnessRecord):
    """One normalized cleanup request produced only by this parser."""

    mode: str
    target: str | None
    selector: FunctionId | None
    state: str | None
    rows: tuple[str, ...]
    arguments: tuple[str, ...]
    selected_skill: SelectedSkill
    leads: tuple[str, ...] = ()

    def as_dict(self, *, loaded_bytes: int | None = None) -> dict[str, object]:
        """Return the stable structured request rendered for the agent."""

        selected: dict[str, object] = {
            "name": self.selected_skill.name,
            "body": self.selected_skill.body,
            "direct_references": list(self.selected_skill.direct_references),
        }
        if loaded_bytes is not None:
            selected["loaded_bytes"] = loaded_bytes
        return {
            "mode": self.mode,
            "target": self.target,
            "selector": str(self.selector) if self.selector else None,
            "state": self.state,
            "rows": list(self.rows),
            "arguments": list(self.arguments),
            "leads": list(self.leads),
            "selected_skill": selected,
        }


@dataclass(frozen=True)
class ContextRequest(HarnessRecord):
    """One validated context rendering request."""

    root: Path
    role: str
    function: FunctionId | None = None
    target: str | None = None
    mode: str = "stable"
    cleanup: CleanupRequest | None = None


@dataclass(frozen=True)
class ContextSection(HarnessRecord):
    """One named, ordered block in rendered context."""

    name: str
    text: str
    leading_newline: bool = True

    def render(self) -> str:
        prefix = "\n" if self.leading_newline else ""
        return f"{prefix}===== {self.name} =====\n{self.text}"


ContextHandler = Callable[[ContextRequest], Iterable[ContextSection]]


@dataclass(frozen=True)
class ContextProfile(HarnessRecord):
    """Immutable metadata and renderer for one concrete agent role."""

    name: str
    paths: tuple[str, ...]
    accepts_selector: bool
    accepts_target: bool
    stable_paths: tuple[str, ...] | None
    handler: ContextHandler


_MODULES = (
    ("profiles", "agents"),
    ("profiles", "reverse"),
    ("profiles", "review"),
    ("bof3_cleanup", "cleanup"),
    ("profiles", "classifier"),
    ("profiles", "oracle"),
    ("profiles", "planner"),
    ("profiles", "researcher"),
    ("profiles", "reviewer"),
    ("profiles", "scout"),
    ("profiles", "worker"),
    ("agent_profiles", "bof3-cleaner"),
    ("agent_profiles", "bof3-knowledge-farmer"),
    ("agent_profiles", "bof3-lifter"),
    ("agent_profiles", "bof3-macro"),
    ("agent_profiles", "bof3-namer"),
    ("agent_profiles", "bof3-performance"),
    ("agent_profiles", "bof3-reviewer"),
    ("agent_profiles", "psx-emulator"),
)


class ProfileRegistry:
    """Discover role names without importing unrelated renderers."""

    def __init__(self, modules: Iterable[tuple[str, str]]) -> None:
        self._modules = {name: module for module, name in modules}
        self._profiles: dict[str, ContextProfile] = {}
        self._lock = RLock()

    def register(
        self,
        name: str,
        *,
        paths: Iterable[str] = (),
        accepts_selector: bool = False,
        accepts_target: bool = False,
        stable_paths: Iterable[str] | None = None,
    ) -> Callable[[ContextHandler], ContextHandler]:
        def bind(handler: ContextHandler) -> ContextHandler:
            profile = ContextProfile(
                name=name,
                paths=tuple(dict.fromkeys(paths)),
                accepts_selector=accepts_selector,
                accepts_target=accepts_target,
                stable_paths=None
                if stable_paths is None
                else tuple(dict.fromkeys(stable_paths)),
                handler=handler,
            )
            with self._lock:
                if name in self._profiles:
                    raise ValueError(f"duplicate agent context profile: {name}")
                self._profiles[name] = profile
            return handler

        return bind

    def names(self) -> tuple[str, ...]:
        with self._lock:
            return (
                *self._modules,
                *(name for name in self._profiles if name not in self._modules),
            )

    def is_project_role(self, name: str) -> bool:
        return self._modules.get(name) == "agent_profiles"

    def resolve(self, name: str) -> ContextProfile:
        module = self._modules.get(name)
        if module is not None:
            import_module(f"{__package__}.{module}")
        with self._lock:
            try:
                return self._profiles[name]
            except KeyError as error:
                raise ValueError(f"unknown agent context profile: {name}") from error


PROFILES = ProfileRegistry(_MODULES)


def _validate(profile: ContextProfile, request: ContextRequest) -> None:
    if request.cleanup is not None and not isinstance(request.cleanup, CleanupRequest):
        raise ValueError("cleanup request must be a CleanupRequest")
    if request.mode not in {"stable", "compatibility"}:
        raise ValueError(f"unknown agent context mode: {request.mode}")
    if request.cleanup is not None and profile.name not in {"cleanup", "bof3-cleaner"}:
        raise ValueError("structured cleanup request requires cleanup role")
    if (
        profile.name == "cleanup"
        and request.cleanup is None
        and request.mode != "compatibility"
    ):
        raise ValueError("stable cleanup context requires a structured request")
    # Compatibility retains selectors historically accepted and ignored by
    # workflow roles. Stable prefills reject task evidence a role cannot own.
    if (
        request.mode == "stable"
        and request.function is not None
        and not profile.accepts_selector
    ):
        raise ValueError(f"{profile.name} context does not accept a function selector")
    if request.target is not None and (
        not profile.accepts_target or request.function is not None
    ):
        raise ValueError("--target requires cleanup role and no function selector")


def _required_sections(
    profile: ContextProfile, request: ContextRequest
) -> list[ContextSection]:
    paths = (
        profile.stable_paths
        if request.mode == "stable" and profile.stable_paths is not None
        else profile.paths
    )
    missing = [path for path in paths if not (request.root / path).is_file()]
    if missing:
        raise ValueError(f"missing required context: {', '.join(missing)}")
    return [
        ContextSection(path, (request.root / path).read_text(encoding="utf-8"))
        for path in paths
    ]


def render_context(
    root: Path,
    role: str,
    selector: FunctionId | None = None,
    target: str | None = None,
    mode: str = "stable",
    cleanup: CleanupRequest | None = None,
    section: str | None = None,
) -> str:
    """Render one deterministic, read-only role prefill."""

    profile = PROFILES.resolve(role)
    request = ContextRequest(root.resolve(), role, selector, target, mode, cleanup)
    _validate(profile, request)
    if mode == "stable" and PROFILES.is_project_role(role):
        from .agent_profiles import role_prefill

        return role_prefill(profile, request, section)
    if section is not None:
        raise ValueError("section refill requires a project agent role")
    sections = _required_sections(profile, request)
    if mode == "stable":
        sections.append(
            ContextSection("context prefill contract", _PREFILL_NOTE + "\n")
        )
    sections.extend(profile.handler(request))
    if not sections:
        output = f"role {role}: no repository context required\n"
    else:
        output = "".join(section.render() for section in sections).lstrip()
    return output
