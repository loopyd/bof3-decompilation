# harness.runtime.cli

Source: `tools/python/harness/runtime/cli.py`

Purpose: Command transport for isolated PCSX-Redux evidence missions

## Call patterns

- Domain `runtime` pass-through kind `passthrough`, entry `main`: `bin/harness runtime status`

Entry contract: owner module entry is called with `argv` preserving action token policy; returns integer process exit code (0 success).

## Public module API signatures

- `def build_parser() -> argparse.ArgumentParser`
- `def run_runtime(args: argparse.Namespace) -> int`
- `def main(argv: list[str] | None=None) -> int`

Return/error contract: entry result is exit status; errors map to non-zero status and stderr diagnostics through harness logging.
