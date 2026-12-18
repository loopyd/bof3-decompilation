"""CLI logging verbosity/quiet/color behavior through the ported Logger."""

from __future__ import annotations

from harness import cli


def test_logging_verbosity_debug_and_quiet(capsys) -> None:
    assert cli.main(["--verbosity", "debug", "skill", "generate", "--check"]) == 0
    err = capsys.readouterr().err
    assert "DEBUG" in err
    assert "dispatch --verbosity debug skill generate --check" in err

    assert (
        cli.main(["--verbosity", "debug", "--quiet", "skill", "generate", "--check"])
        == 0
    )
    quiet_err = capsys.readouterr().err
    assert "dispatch" not in quiet_err


def test_logging_no_color_removes_ansi(capsys) -> None:
    from harness.common.logging import LOG

    assert cli.main(["--verbosity", "debug", "skill", "generate", "--check"]) == 0
    assert LOG.use_color is True
    capsys.readouterr()

    assert (
        cli.main(["--verbosity", "debug", "--no-color", "skill", "generate", "--check"])
        == 0
    )
    assert LOG.use_color is False
    assert "\x1b[" not in capsys.readouterr().err
