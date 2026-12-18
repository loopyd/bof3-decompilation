# harness.commands.decomp_status

Source: `tools/python/harness/commands/decomp_status.py`

Purpose: Report the live matching status of every tracked C lift

## Call patterns

- `bin/harness lift status` kind `label`, entry `main`: `bin/harness lift status exe/logo`

Entry contract: owner module entry is called with `argv` preserving action token policy; returns integer process exit code (0 success).

## Public module API signatures

- `def run(args: argparse.Namespace) -> int`
- `def build_parser() -> argparse.ArgumentParser`
- `def main(argv: list[str] | None=None) -> int`

Return/error contract: entry result is exit status; errors map to non-zero status and stderr diagnostics through harness logging.
