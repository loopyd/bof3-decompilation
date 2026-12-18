# harness.commands.clone

Source: `tools/python/harness/commands/clone.py`

Purpose: ``bin/harness lift clone``: generate a self-contained clone of a duplicate lift

## Call patterns

- `bin/harness lift clone` kind `label`, entry `main`: `bin/harness lift clone emi/bmagic/magic003/03@0xADDRESS --from src/bof3/battle/clearSharedWorkCells.c --json`

Entry contract: owner module entry is called with `argv` preserving action token policy; returns integer process exit code (0 success).

## Public module API signatures

- `def run(args: argparse.Namespace) -> int`
- `def build_parser() -> argparse.ArgumentParser`
- `def main(argv: list[str] | None=None) -> int`

Return/error contract: entry result is exit status; errors map to non-zero status and stderr diagnostics through harness logging.
