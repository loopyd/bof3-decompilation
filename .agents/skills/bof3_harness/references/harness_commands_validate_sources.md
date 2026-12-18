# harness.commands.validate_sources

Source: `tools/python/harness/commands/validate_sources.py`

Purpose: Validate every tracked lift has required metadata and a linked diff

## Call patterns

- `bin/harness source validate` kind `label`, entry `main`: `bin/harness source validate`

Entry contract: owner module entry is called with `argv` preserving action token policy; returns integer process exit code (0 success).

## Public module API signatures

- `def run(args: argparse.Namespace) -> int`
- `def build_parser() -> argparse.ArgumentParser`
- `def main(argv: list[str] | None=None) -> int`

Return/error contract: entry result is exit status; errors map to non-zero status and stderr diagnostics through harness logging.
