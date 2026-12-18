# harness.commands.setup

Source: `tools/python/harness/commands/setup.py`

Purpose: Stage authorized BOF3 media and local reverse-engineering dependencies

## Call patterns

- Domain `setup` pass-through kind `passthrough`, entry `main`: `bin/harness setup --component pcsx-redux`

Entry contract: owner module entry is called with `argv` preserving action token policy; returns integer process exit code (0 success).

## Public module API signatures

- `class SetupState(HarnessRecord)`
- `def verify_setup(root: Path) -> None`
- `def run(args: argparse.Namespace) -> int`
- `def build_parser() -> argparse.ArgumentParser`
- `def main(argv: list[str] | None=None) -> int`

Return/error contract: entry result is exit status; errors map to non-zero status and stderr diagnostics through harness logging.
