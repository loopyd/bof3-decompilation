# harness.commands.index

Source: `tools/python/harness/commands/index.py`

Purpose: Rebuild the generated cross-target reverse index

## Call patterns

- `bin/harness analysis index` kind `label`, entry `main`: `bin/harness analysis index`

Entry contract: owner module entry is called with `argv` preserving action token policy; returns integer process exit code (0 success).

## Public module API signatures

- `def run(args: argparse.Namespace) -> int`
- `def build_parser() -> argparse.ArgumentParser`
- `def main(argv: list[str] | None=None) -> int`

Return/error contract: entry result is exit status; errors map to non-zero status and stderr diagnostics through harness logging.
