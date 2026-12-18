# harness.commands.psyq_import

Source: `tools/python/harness/commands/psyq_import.py`

Purpose: PsyQ signature evidence and build header staging

## Call patterns

- `bin/harness psyq import` kind `label`, entry `main`: `bin/harness psyq import --archive inputs/external/psyq-4.7.zip`

Entry contract: owner module entry is called with `argv` preserving action token policy; returns integer process exit code (0 success).

## Public module API signatures

- `def run(args: argparse.Namespace) -> int`
- `def build_parser() -> argparse.ArgumentParser`
- `def main(argv: list[str] | None=None) -> int`

Return/error contract: entry result is exit status; errors map to non-zero status and stderr diagnostics through harness logging.
