# harness.commands.lift_batch

Source: `tools/python/harness/commands/lift_batch.py`

Purpose: Select a batch of lift lanes across targets with the measured screens

## Call patterns

- `bin/harness lift batch` kind `label`, entry `main`: `bin/harness lift batch --limit 10 --json`

Entry contract: owner module entry is called with `argv` preserving action token policy; returns integer process exit code (0 success).

## Public module API signatures

- `def main(argv: list[str] | None=None) -> int`

Return/error contract: entry result is exit status; errors map to non-zero status and stderr diagnostics through harness logging.
