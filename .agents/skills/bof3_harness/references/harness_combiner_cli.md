# harness.combiner.cli

Source: `tools/python/harness/combiner/cli.py`

Purpose: List current combiner facts or check their mechanical consistency

## Call patterns

- Domain `combiner` pass-through kind `passthrough`, entry `main`: `bin/harness combiner list exe/logo --limit 10`

Entry contract: owner module entry is called with `argv` preserving action token policy; returns integer process exit code (0 success).

## Public module API signatures

- `def run(args: argparse.Namespace) -> int`
- `def build_parser() -> argparse.ArgumentParser`
- `def main(argv: list[str] | None=None) -> int`

Return/error contract: entry result is exit status; errors map to non-zero status and stderr diagnostics through harness logging.
