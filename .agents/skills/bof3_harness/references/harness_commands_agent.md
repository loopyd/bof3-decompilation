# harness.commands.agent

Source: `tools/python/harness/commands/agent.py`

Purpose: ``bin/harness agent context``: isolated bounded context emission

## Call patterns

- `bin/harness agent context` kind `label`, entry `main`: `bin/harness agent context worker`

Entry contract: owner module entry is called with `argv` preserving action token policy; returns integer process exit code (0 success).

## Public module API signatures

- `def main(argv: list[str] | None=None) -> int`

Return/error contract: entry result is exit status; errors map to non-zero status and stderr diagnostics through harness logging.
