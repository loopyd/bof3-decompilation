# harness.commands.patch

Source: `tools/python/harness/commands/patch.py`

Purpose: Expose target-scoped patch operations through the shared harness command runner

## Call patterns

- Domain `patch` pass-through kind `passthrough`, entry `main`: `bin/harness patch check --target pcsx-redux`

Entry contract: owner module entry is called with `argv` preserving action token policy; returns integer process exit code (0 success).

## Public module API signatures

- `def build_parser() -> argparse.ArgumentParser`
- `def run_patch(args: argparse.Namespace) -> int`
- `def main(argv: list[str] | None=None) -> int`

Return/error contract: entry result is exit status; errors map to non-zero status and stderr diagnostics through harness logging.
