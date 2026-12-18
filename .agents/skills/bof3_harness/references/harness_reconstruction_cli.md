# harness.reconstruction.cli

Source: `tools/python/harness/reconstruction/cli.py`

Purpose: Adapt reconstruction arguments to preparation, generation and reporting

## Call patterns

- Domain `reconstruction` pass-through kind `passthrough`, entry `main`: `bin/harness reconstruction prepare --help`

Entry contract: owner module entry is called with `argv` preserving action token policy; returns integer process exit code (0 success).

## Public module API signatures

- `def build_parser() -> argparse.ArgumentParser`
- `def render_text(command: dict) -> None`
  - Print every field of the command document in text form.
- `def run_prepare(args: argparse.Namespace) -> int`
- `def run_native(args: argparse.Namespace) -> int`
- `def main(argv: list[str] | None=None) -> int`
- `def run_supplied(args: argparse.Namespace) -> int`
- `def run_reporting(args: argparse.Namespace) -> int`
- `def run_ledger(args: argparse.Namespace) -> int`

Return/error contract: entry result is exit status; errors map to non-zero status and stderr diagnostics through harness logging.
