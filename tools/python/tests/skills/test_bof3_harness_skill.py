from __future__ import annotations

import json
import re
from pathlib import Path

import yaml

from harness.common.config import ActionInput, ActionOutput
from harness.registry import DOMAINS

ROOT = Path(__file__).resolve().parents[4]
SKILL = ROOT / ".agents" / "skills" / "bof3-harness"
REFERENCES = SKILL / "references"
AGENTS = ROOT / ".pi" / "agents"


def _nodes():
    nodes = []
    for domain, spec in DOMAINS.items():
        if spec.passthrough is not None:
            nodes.append((domain, None, spec.passthrough))
        for name, action in spec.actions.items():
            nodes.append((domain, name, action))
    return nodes


def _section(text: str, heading: str, level: int) -> str:
    marker = "#" * level + f" {heading}"
    lines = text.splitlines()
    start = lines.index(marker)
    higher = "#" * level
    end = len(lines)
    for index in range(start + 1, len(lines)):
        if lines[index].startswith(higher + " ") or (
            level == 2 and lines[index].startswith("# ")
        ):
            end = index
            break
    return "\n".join(lines[start:end])


def test_combined_references_cover_every_active_registry_node() -> None:
    nodes = _nodes()
    files = {path.name for path in REFERENCES.glob("*.md")}
    assert len(nodes) == 100
    assert files == {f"{domain}.md" for domain in DOMAINS}
    skill_text = (SKILL / "SKILL.md").read_text()
    for field in ActionInput.model_fields:
        assert field in skill_text
    for field in ActionOutput.model_fields:
        assert field in skill_text
    assert "argv: list[str]" in skill_text
    assert "json: bool = False" in skill_text
    assert "harness.common.config.ActionInput" in skill_text
    assert "harness.common.config.ActionOutput" in skill_text
    for domain, action_name, action in nodes:
        path = REFERENCES / f"{domain}.md"
        text = path.read_text()
        assert "## ActionInput" not in text and "## ActionOutput" not in text
        assert "Shared `ActionInput` / `ActionOutput` contract:" in text
        assert not re.search(r"/mnt/|/home/|/Users/|[A-Za-z]:\\", text)
        anchor = (action_name or domain).lower()
        assert f"references/{domain}.md#{anchor}" in skill_text
        section = _section(text, anchor, 1 if action_name is None else 2)
        assert action.help.rstrip(".") in section
        owner = f"Owner: `{action.module}` entry `{action.entry}` kind `{action.kind}`"
        if action.name:
            owner += f" name `{action.name}`"
        assert owner + "." in section
        assert "Usage:" in section and "Fields:" in section
        match = re.search(r"Request:\n\n```json\n(.*?)\n```", section, re.S)
        assert match is not None
        request = json.loads(match.group(1))
        prefix = [domain] + ([action_name] if action_name else [])
        assert request["argv"][: len(prefix)] == prefix


def test_project_agents_use_loader_timeout_frontmatter() -> None:
    expected = {
        "name",
        "description",
        "model",
        "thinking",
        "tools",
        "systemPromptMode",
        "inheritProjectContext",
        "inheritSkills",
        "defaultContext",
        "timeoutMs",
    }
    for path in sorted(AGENTS.glob("*.md")):
        frontmatter = yaml.safe_load(path.read_text().split("---", 2)[1])
        assert expected <= set(frontmatter), path.name
        assert "defaultTimeoutMs" not in frontmatter, path.name
        assert isinstance(frontmatter["timeoutMs"], int)
        assert frontmatter["timeoutMs"] > 0


def test_skill_generator_check_passes() -> None:
    from harness.commands import skill

    assert skill.main(["--check"]) == 0


def test_skill_contract_derives_from_pydantic_models() -> None:
    from harness.commands import skill

    contract = "\n".join(skill._contract_lines())
    for model in (ActionInput, ActionOutput):
        for line in skill._model_field_lines(model):
            assert line.strip() in contract


def test_skill_parser_literals_cover_non_python_clis() -> None:
    text = (REFERENCES / "text.md").read_text()
    assert "--payloads" in text and "--no-color" in text
    lift = (REFERENCES / "lift.md").read_text()
    assert "--image-evidence" in lift and "--context" in lift
    assert "emi-ex" in (REFERENCES / "emi.md").read_text()
    assert "bof3-disk" in (REFERENCES / "media.md").read_text()
