# harness.commands.rz_project

Source: `tools/python/harness/commands/rz_project.py`

Purpose: ``bin/harness analysis rz-project`` command surface

## Call patterns

- `bin/harness analysis rz-project` kind `label`, entry `main`: `bin/harness analysis rz-project analyze exe/logo`

Entry contract: owner module entry is called with `argv` preserving action token policy; returns integer process exit code (0 success).

## Public module API signatures

- `def run_open(args: argparse.Namespace) -> int`
- `def run_query(args: argparse.Namespace) -> int`
- `def run_status(args: argparse.Namespace) -> int`
- `def run_analyze(args: argparse.Namespace) -> int`
- `def build_parser() -> argparse.ArgumentParser`
- `def main(argv: list[str] | None=None) -> int`

Return/error contract: entry result is exit status; errors map to non-zero status and stderr diagnostics through harness logging.
