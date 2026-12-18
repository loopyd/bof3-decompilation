# harness.commands.gate

Source: `tools/python/harness/commands/gate.py`

Purpose: Combined per-selector native and target metadata lift gates

## Call patterns

- `bin/harness lift gate` kind `label`, entry `main`: `bin/harness lift gate exe/logo@0xADDRESS`

Entry contract: owner module entry is called with `argv` preserving action token policy; returns integer process exit code (0 success).

## Public module API signatures

- `def naming_check_selectors(path: Path, target: str | None) -> tuple[str, list[str]]`
  - Read complete affected function membership from a saved naming check.
- `def build_parser() -> argparse.ArgumentParser`
- `def main(argv: list[str] | None=None) -> int`

Return/error contract: entry result is exit status; errors map to non-zero status and stderr diagnostics through harness logging.
