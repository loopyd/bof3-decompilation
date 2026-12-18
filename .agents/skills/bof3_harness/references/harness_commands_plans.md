# harness.commands.plans

Source: `tools/python/harness/commands/plans.py`

Purpose: Parse persistent Markdown plans and dispatch reviewed consolidation

## Call patterns

- Domain `plans` pass-through kind `passthrough`, entry `main`: `bin/harness plans list`

Entry contract: owner module entry is called with `argv` preserving action token policy; returns integer process exit code (0 success).

## Public module API signatures

- `class Once(argparse.Action)`
  - Reject repeated singular options rather than accepting the last value.
- `def dispatch(args: argparse.Namespace) -> int`
- `def build_parser() -> argparse.ArgumentParser`
- `def main(argv: list[str] | None=None) -> int`

Return/error contract: entry result is exit status; errors map to non-zero status and stderr diagnostics through harness logging.
