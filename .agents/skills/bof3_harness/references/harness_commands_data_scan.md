# harness.commands.data_scan

Source: `tools/python/harness/commands/data_scan.py`

Purpose: Report unlabeled in-image data regions referenced by lifted functions

## Call patterns

- `bin/harness analysis scan` kind `label`, entry `main`: `bin/harness analysis scan --all`

Entry contract: owner module entry is called with `argv` preserving action token policy; returns integer process exit code (0 success).

## Public module API signatures

- `def run(args: argparse.Namespace) -> int`
- `def build_parser() -> argparse.ArgumentParser`
- `def main(argv: list[str] | None=None) -> int`

Return/error contract: entry result is exit status; errors map to non-zero status and stderr diagnostics through harness logging.
