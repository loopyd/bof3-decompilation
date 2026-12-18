# harness.analysis.datalabels

Source: `tools/python/harness/analysis/datalabels.py`

Purpose: Flag ranges that Splat still labels ``asm`` although their bytes are data

## Call patterns

- `bin/harness analysis data-labels` kind `label`, entry `main`: `bin/harness analysis data-labels emi/world00/area030/04 --check`

Entry contract: owner module entry is called with `argv` preserving action token policy; returns integer process exit code (0 success).

## Public module API signatures

- `def collect_label_findings(root: Path, target_ids: list[str]) -> dict`
  - Return ``asm`` sub-ranges whose bytes are decisively data.
- `def run(args: argparse.Namespace) -> int`
- `def build_parser() -> argparse.ArgumentParser`
- `def main(argv: list[str] | None=None) -> int`

Return/error contract: entry result is exit status; errors map to non-zero status and stderr diagnostics through harness logging.
