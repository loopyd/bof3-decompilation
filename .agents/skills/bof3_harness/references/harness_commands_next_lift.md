# harness.commands.next_lift

Source: `tools/python/harness/commands/next_lift.py`

Purpose: Return the first liftable candidate for a target in one call

## Call patterns

- `bin/harness lift next` kind `label`, entry `main`: `bin/harness lift next emi/battle/battle/15`

Entry contract: owner module entry is called with `argv` preserving action token policy; returns integer process exit code (0 success).

## Public module API signatures

- `def main(argv: list[str] | None=None) -> int`

Return/error contract: entry result is exit status; errors map to non-zero status and stderr diagnostics through harness logging.
