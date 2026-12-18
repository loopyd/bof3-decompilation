from __future__ import annotations

import json
import re
from pathlib import Path

import yaml

from harness.config import ActionInput, ActionOutput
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


def _slug(domain: str, action: str | None) -> str:
    return "-".join((domain, *(action.split() if action else ()))).lower()


def test_references_cover_every_active_registry_node() -> None:
    nodes = _nodes()
    files = {path.stem: path for path in REFERENCES.glob("*.md")}
    assert len(nodes) == 100
    assert set(files) == {_slug(domain, action) for domain, action, _ in nodes}
    skill_text = (SKILL / "SKILL.md").read_text()
    for domain, action_name, action in nodes:
        slug = _slug(domain, action_name)
        path = files[slug]
        text = path.read_text()
        assert f"references/{slug}.md" in skill_text
        owner = f"Owner: `{action.module}` entry `{action.entry}` kind `{action.kind}`"
        if action.name:
            owner += f" name `{action.name}`"
        assert owner + "." in text
        assert "## ActionInput" in text and "## ActionOutput" in text
        for field in ActionInput.model_fields:
            assert field in text
        for field in ActionOutput.model_fields:
            assert field in text
        assert "argv: list[str]" in text and "json: bool = False" in text
        assert "Parser usage:" in text or "Parser help:" in text
        assert "Parsed arguments:" in text or "Parser help:" in text
        assert not re.search(r"/mnt/|/home/|/Users/|[A-Za-z]:\\", text)
        match = re.search(r"Request example:\n\n```json\n(.*?)\n```", text, re.S)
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
