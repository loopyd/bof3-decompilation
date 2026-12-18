# harness.commands.symbols

Source: `tools/python/harness/commands/symbols.py`

Purpose: generated split/symbol inputs and source validation

## Call patterns

- `bin/harness source symbols` kind `label`, entry `main`: `bin/harness source symbols normalize exe/logo --write`

Entry contract: owner module entry is called with `argv` preserving action token policy; returns integer process exit code (0 success).

## Public module API signatures

- `def run_normalize(args: argparse.Namespace) -> int`
- `def run_check(args: argparse.Namespace) -> int`
- `def run_bindings(args: argparse.Namespace) -> int`
- `def run_baseline(args: argparse.Namespace) -> int`
- `def build_parser() -> argparse.ArgumentParser`
- `def main(argv: list[str] | None=None) -> int`

Return/error contract: entry result is exit status; errors map to non-zero status and stderr diagnostics through harness logging.
