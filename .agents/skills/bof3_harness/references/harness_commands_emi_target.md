# harness.commands.emi_target

Source: `tools/python/harness/commands/emi_target.py`

Purpose: Preview or create one conservative EMI analysis target

## Call patterns

- `bin/harness emi target` kind `label`, entry `main`: `bin/harness emi target BIN/BATTLE/BATL_END.EMI#0`

Entry contract: owner module entry is called with `argv` preserving action token policy; returns integer process exit code (0 success).

## Public module API signatures

- `def run(args: argparse.Namespace) -> int`
- `def build_parser() -> argparse.ArgumentParser`
- `def main(argv: list[str] | None=None) -> int`

Return/error contract: entry result is exit status; errors map to non-zero status and stderr diagnostics through harness logging.
