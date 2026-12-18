# harness.commands.metadata

Source: `tools/python/harness/commands/metadata.py`

Purpose: List authored function metadata or check it against a fresh native comparison

## Call patterns

- `bin/harness source metadata` kind `label`, entry `main`: `bin/harness source metadata list exe/logo --limit 10`

Entry contract: owner module entry is called with `argv` preserving action token policy; returns integer process exit code (0 success).

## Public module API signatures

- `def run(args: argparse.Namespace) -> int`
- `def build_parser() -> argparse.ArgumentParser`
- `def main(argv: list[str] | None=None) -> int`

Return/error contract: entry result is exit status; errors map to non-zero status and stderr diagnostics through harness logging.
