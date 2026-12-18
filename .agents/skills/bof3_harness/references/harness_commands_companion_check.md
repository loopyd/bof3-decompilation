# harness.commands.companion_check

Source: `tools/python/harness/commands/companion_check.py`

Purpose: Evidence gate CLI for a caller's declared EMI companion static calls

## Call patterns

- `bin/harness lift companion-check` kind `label`, entry `main`: `bin/harness lift companion-check exe/logo@0xADDRESS`

Entry contract: owner module entry is called with `argv` preserving action token policy; returns integer process exit code (0 success).

## Public module API signatures

- `def run(args: argparse.Namespace) -> int`
- `def build_parser() -> argparse.ArgumentParser`
- `def main(argv: list[str] | None=None) -> int`

Return/error contract: entry result is exit status; errors map to non-zero status and stderr diagnostics through harness logging.
