from __future__ import annotations

import json
from pathlib import Path
import re

import yaml

from harness.commands import catalog
from harness.common.config import ActionInput, ActionOutput
from harness.registry import DOMAINS

ROOT = Path(__file__).resolve().parents[4]
AGENTS = ROOT / ".pi" / "agents"


def test_catalog_covers_every_active_registry_node() -> None:
    domains = catalog.catalog()["domains"]
    assert set(domains) == set(DOMAINS)
    assert set(domains["pi"]["actions"]) == {"pi ledger", "pi search", "pi aggregate"}
    for domain, spec in DOMAINS.items():
        assert domains[domain]["purpose"] == spec.task_delegation
        entries = {f"{domain} {key}": value for key, value in spec.actions.items()}
        if spec.passthrough:
            entries[domain] = spec.passthrough
        assert set(domains[domain]["actions"]) == set(entries)
        for node, action in entries.items():
            result = catalog.catalog(node)
            assert result["help"] == action.help
            assert result["owner"] == action.module
            assert result["entry"] == action.entry
            assert result["kind"] == action.kind
            assert result["name"] == action.name
            assert result["fields"][0] == "Fields:"
            assert not re.search(
                r"/mnt/|/home/|/Users/|[A-Za-z]:\\", json.dumps(result)
            )
            assert result["example"]["action"] == node
            assert isinstance(result["example"]["args"], dict)


def test_project_agents_use_loader_timeout_frontmatter() -> None:
    expected = {
        "name",
        "description",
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


def test_catalog_command_passes() -> None:
    assert catalog.main(["--node", "context"]) == 0


def test_catalog_contract_derives_from_pydantic_models() -> None:
    contract = catalog.catalog()["contract"]
    for model in (ActionInput, ActionOutput):
        assert contract[model.__name__] == model.model_json_schema()
    assert "json" not in contract["ActionInput"]["properties"]


def test_catalog_fields_are_canonical_json_names() -> None:
    naming = "\n".join(catalog.catalog("naming")["fields"])
    assert "`command`" in naming and "Subcommands:" in naming and "`list`:" in naming
    for domain in ("text", "media", "emi"):
        nodes = catalog.catalog()["domains"][domain]["actions"]
        body = "\n".join(str(catalog.catalog(node)) for node in nodes)
        assert "`arguments`" in body
        if domain == "text":
            assert "extract-corpus" in body
        if domain == "media":
            assert "`command`" in body and "Subcommands:" in body
        if domain == "emi":
            assert "archive.EMI" in body
