# harness.commands.build_payload

Source: `tools/python/harness/commands/build_payload.py`

Purpose: Build a verified hybrid executable or resident EMI payload

## Call patterns

- `bin/harness build payload` kind `label`, entry `main`: `bin/harness build payload exe/logo --output-dir out/payloads/logo --json`

Entry contract: owner module entry is called with `argv` preserving action token policy; returns integer process exit code (0 success).

## Public module API signatures

- `def run(args: argparse.Namespace) -> int`
- `def build_parser() -> argparse.ArgumentParser`
- `def main(argv: list[str] | None=None) -> int`

Return/error contract: entry result is exit status; errors map to non-zero status and stderr diagnostics through harness logging.
