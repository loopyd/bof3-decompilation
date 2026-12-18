# harness.commands.boundary

Source: `tools/python/harness/commands/boundary.py`

Purpose: CLI for index-independent boundary evidence and isolated textbin probes

## Call patterns

- `bin/harness analysis boundary` kind `label`, entry `main`: `bin/harness analysis boundary emi/etc/commu00/00 --json`

Entry contract: owner module entry is called with `argv` preserving action token policy; returns integer process exit code (0 success).

## Public module API signatures

- `def run(args: argparse.Namespace) -> int`
- `def build_parser() -> argparse.ArgumentParser`
- `def main(argv: list[str] | None=None) -> int`

Return/error contract: entry result is exit status; errors map to non-zero status and stderr diagnostics through harness logging.
