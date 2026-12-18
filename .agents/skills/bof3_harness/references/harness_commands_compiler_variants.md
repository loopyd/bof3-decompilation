# harness.commands.compiler_variants

Source: `tools/python/harness/commands/compiler_variants.py`

Purpose: Compiler variant catalog inspection and lifecycle commands

## Call patterns

- `bin/harness build variants` kind `label`, entry `main`: `bin/harness build variants path gcc-2.7.2-psx`

Entry contract: owner module entry is called with `argv` preserving action token policy; returns integer process exit code (0 success).

## Public module API signatures

- `def build_parser() -> argparse.ArgumentParser`
- `def main(argv: list[str] | None=None) -> int`

Return/error contract: entry result is exit status; errors map to non-zero status and stderr diagnostics through harness logging.
