# harness.commands.rev_query

Source: `tools/python/harness/commands/rev_query.py`

Purpose: cross-target index, query and readiness evidence

## Call patterns

- `bin/harness analysis query` kind `label`, entry `main`: `bin/harness analysis query symbols func_`

Entry contract: owner module entry is called with `argv` preserving action token policy; returns integer process exit code (0 success).

## Public module API signatures

- `def run_query(args: argparse.Namespace) -> int`
- `def run_mission(args: argparse.Namespace) -> int`
  - Compose and print one function's mission brief.
- `def build_parser() -> argparse.ArgumentParser`
- `def main(argv: list[str] | None=None) -> int`

Return/error contract: entry result is exit status; errors map to non-zero status and stderr diagnostics through harness logging.
