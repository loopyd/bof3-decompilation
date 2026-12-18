# harness.commands.psyq

Source: `tools/python/harness/commands/psyq.py`

Purpose: Narrow compatibility surface for Psy-Q signature evidence

## Call patterns

- `bin/harness psyq scan` kind `passthrough`, entry `main`: `bin/harness psyq scan --all`
- `bin/harness psyq calls` kind `passthrough`, entry `main`: `bin/harness psyq calls --all`
- `bin/harness psyq proposal` kind `passthrough`, entry `main`: `bin/harness psyq proposal --all`

Entry contract: owner module entry is called with `argv` preserving action token policy; returns integer process exit code (0 success).

## Public module API signatures

- `def run_scan(args: argparse.Namespace) -> int`
- `def run_calls(args: argparse.Namespace) -> int`
- `def run_proposal(args: argparse.Namespace) -> int`
- `def build_parser() -> argparse.ArgumentParser`
- `def main(argv: list[str] | None=None) -> int`

Return/error contract: entry result is exit status; errors map to non-zero status and stderr diagnostics through harness logging.
