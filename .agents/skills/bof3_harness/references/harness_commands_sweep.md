# harness.commands.sweep

Source: `tools/python/harness/commands/sweep.py`

Purpose: ``bin/harness lift sweep``: measure many clean-C candidate shapes in one call

## Call patterns

- `bin/harness lift sweep` kind `label`, entry `main`: `bin/harness lift sweep exe/logo@0xADDRESS SRC.c v1.c v2.c`

Entry contract: owner module entry is called with `argv` preserving action token policy; returns integer process exit code (0 success).

## Public module API signatures

- `def build_parser() -> argparse.ArgumentParser`
- `def main(argv: list[str] | None=None) -> int`

Return/error contract: entry result is exit status; errors map to non-zero status and stderr diagnostics through harness logging.
