# harness.commands.doctor

Source: `tools/python/harness/commands/doctor.py`

Purpose: Validate that the local reverse-engineering setup is ready to use

## Call patterns

- Domain `doctor` pass-through kind `passthrough`, entry `main`: `bin/harness doctor`

Entry contract: owner module entry is called with `argv` preserving action token policy; returns integer process exit code (0 success).

## Public module API signatures

- `def run(args: argparse.Namespace) -> int`
- `def build_parser() -> argparse.ArgumentParser`
- `def main(argv: list[str] | None=None) -> int`

Return/error contract: entry result is exit status; errors map to non-zero status and stderr diagnostics through harness logging.
