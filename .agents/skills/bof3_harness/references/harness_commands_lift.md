# harness.commands.lift

Source: `tools/python/harness/commands/lift.py`

Purpose: target-qualified one-function lifting loop

## Call patterns

- `bin/harness lift asm-diff` kind `passthrough`, entry `main`: `bin/harness lift asm-diff exe/logo@0xADDRESS`
- `bin/harness lift asm-compare` kind `passthrough`, entry `main`: `bin/harness lift asm-compare exe/logo@0xADDRESS`
- `bin/harness lift byte-match` kind `passthrough`, entry `main`: `bin/harness lift byte-match exe/logo@0xADDRESS`
- `bin/harness lift m2c` kind `passthrough`, entry `main`: `bin/harness lift m2c exe/logo@0xADDRESS -o candidate.c`
- `bin/harness lift m2ctx` kind `passthrough`, entry `main`: `bin/harness lift m2ctx exe/logo@0xADDRESS`
- `bin/harness lift promote` kind `passthrough`, entry `main`: `bin/harness lift promote exe/logo@0xADDRESS`

Entry contract: owner module entry is called with `argv` preserving action token policy; returns integer process exit code (0 success).

## Public module API signatures

- `def run_asm_diff(args: argparse.Namespace) -> int`
- `def run_asm_compare(args: argparse.Namespace) -> int`
- `def run_byte_match(args: argparse.Namespace) -> int`
- `def run_promote(args: argparse.Namespace) -> int`
- `def main(argv: list[str] | None=None) -> int`
  - Run one lift command from ``[command, *args]``.

Return/error contract: entry result is exit status; errors map to non-zero status and stderr diagnostics through harness logging.
