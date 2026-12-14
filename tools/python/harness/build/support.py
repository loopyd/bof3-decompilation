"""Capture fresh configured objects for support-unit comparison."""

from __future__ import annotations

from pathlib import Path

from harness.build.compilation import configured_command
from harness.build.dispatch import close_dispatch, prepare_dispatch
from harness.build.driver import execute_compiler, validate_dispatch


def compile_support(root: Path, source: Path, output: Path) -> tuple[dict, list[str]]:
    """Compile one unannotated unit through the guarded native adapter."""
    if source.suffix == ".c":
        argv, _ = configured_command(root, source, output, allow_grouped=True)
        arguments, configured = argv[1:], True
    elif source.suffix in {".s", ".S"}:
        arguments = ["-Wa,-G0,-EL,-mips1", "-c", str(source), "-o", str(output)]
        configured = False
    else:
        raise ValueError(f"unsupported support source: {source}")
    dispatch = prepare_dispatch(root, arguments, configured=configured)
    try:
        code, evidence = execute_compiler(root, arguments, dispatch=dispatch)
        if code != 0 or evidence is None:
            raise RuntimeError(f"support object build failed: {source}")
        validate_dispatch(dispatch)
        return dispatch.programs.describe(), arguments[:-2]
    finally:
        close_dispatch(dispatch)
