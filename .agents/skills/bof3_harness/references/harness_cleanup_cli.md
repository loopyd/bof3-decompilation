# harness.cleanup.cli

Source: `tools/python/harness/cleanup/cli.py`

Purpose: Assess or remove known disposable repository outputs

## Call patterns

- Domain `cleanup` pass-through kind `passthrough`, entry `main`: `bin/harness cleanup --dry-run`

Entry contract: owner module entry is called with `argv` preserving action token policy; returns integer process exit code (0 success).

## Public module API signatures

- `def build_parser() -> argparse.ArgumentParser`
- `def space(value: int) -> str`
- `def run(args: argparse.Namespace) -> int`
- `def main(argv: list[str] | None=None) -> int`

Return/error contract: entry result is exit status; errors map to non-zero status and stderr diagnostics through harness logging.
