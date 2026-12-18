# harness.naming.cli

Source: `tools/python/harness/naming/cli.py`

Purpose: List current naming facts, check their consistency or rename one spelling

## Call patterns

- Domain `naming` pass-through kind `passthrough`, entry `main`: `bin/harness naming list emi/battle/battle/15 --limit 10`

Entry contract: owner module entry is called with `argv` preserving action token policy; returns integer process exit code (0 success).

## Public module API signatures

- `def read_plan(argument: str) -> list[dict]`
  - Read a batch plan: JSON rows, or one `TARGET OLD NEW` line per row.
- `def require_preview(args: argparse.Namespace, current: dict) -> tuple[dict, dict]`
  - Bind an apply to the saved dry run's identities and planned write paths.
- `def attach_pre_capture(args: argparse.Namespace, result: dict) -> None`
  - Keep evidence failures readable and fail before any naming mutation.
- `def check_in_parallel(root, targets: list[str], jobs: int) -> list[dict]`
  - Check independent targets in worker processes, each with one catalog.
- `def read_targets(path) -> list[str]`
- `def default_jobs() -> int`
  - A repository sweep is compile-bound; split it over a bounded worker set.
- `def all_targets(root) -> list[str]`
- `def emit_receipt(args: argparse.Namespace, result: dict) -> None`
  - Write the exact result to an exclusively reserved receipt and stdout.
- `def run(args: argparse.Namespace) -> int`
- `def run_operation(args: argparse.Namespace) -> int`
- `def build_parser() -> argparse.ArgumentParser`
- `def main(argv: list[str] | None=None) -> int`

Return/error contract: entry result is exit status; errors map to non-zero status and stderr diagnostics through harness logging.
