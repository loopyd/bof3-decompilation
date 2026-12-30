"""CLI logging verbosity/quiet/color behavior through the ported Logger."""

from __future__ import annotations

import json

from harness import cli


def test_logging_verbosity_debug_and_quiet(capsys) -> None:
    assert cli.main(["--verbosity", "debug", "catalog", "--node", "context"]) == 0
    logs = json.loads(capsys.readouterr().out)["logs"]
    assert any(row["level"] == "debug" and "dispatch" in row["message"] for row in logs)

    assert (
        cli.main(["--verbosity", "debug", "--quiet", "catalog", "--node", "context"])
        == 0
    )
    assert not json.loads(capsys.readouterr().out).get("logs")


def test_logging_no_color_removes_ansi(capsys) -> None:
    from harness.common.logging import LOG

    assert cli.main(["--verbosity", "debug", "catalog", "--node", "context"]) == 0
    assert "\x1b[" not in capsys.readouterr().out

    assert (
        cli.main(["--verbosity", "debug", "--no-color", "catalog", "--node", "context"])
        == 0
    )
    assert LOG.use_color is False
    assert "\x1b[" not in capsys.readouterr().out
