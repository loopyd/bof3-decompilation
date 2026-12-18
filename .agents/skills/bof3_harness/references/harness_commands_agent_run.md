# harness.commands.agent_run

Source: `tools/python/harness/commands/agent_run.py`

Purpose: Run deterministic parent-owned lift diagnosis and candidate audit tools

## Call patterns

- `bin/harness decomp diagnose` kind `passthrough`, entry `main`: `bin/harness decomp diagnose out/mission-request.json --expected-request-digest PIN --output out/reviews/lift-diagnosis/BEFORE`
- `bin/harness decomp audit` kind `passthrough`, entry `main`: `bin/harness decomp audit`

Entry contract: owner module entry is called with `argv` preserving action token policy; returns integer process exit code (0 success).

## Public module API signatures

- `def build_parser() -> argparse.ArgumentParser`
- `def main(argv: list[str] | None=None) -> int`

Return/error contract: entry result is exit status; errors map to non-zero status and stderr diagnostics through harness logging.
