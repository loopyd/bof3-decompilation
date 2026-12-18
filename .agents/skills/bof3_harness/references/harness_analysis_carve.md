# harness.analysis.carve

Source: `tools/python/harness/analysis/carve.py`

Purpose: Isolated ``bin -> asm`` carve probes for mis-split code ranges (evidence only)

## Call patterns

- `bin/harness analysis carve` kind `label`, entry `main`: `bin/harness analysis carve emi/etc/shop/00@0xADDRESS 0x2C28:0x2D78 --json`

Entry contract: owner module entry is called with `argv` preserving action token policy; returns integer process exit code (0 success).

## Public module API signatures

- `def run(args: argparse.Namespace) -> int`
- `def build_parser() -> argparse.ArgumentParser`
- `def main(argv: list[str] | None=None) -> int`

Return/error contract: entry result is exit status; errors map to non-zero status and stderr diagnostics through harness logging.
