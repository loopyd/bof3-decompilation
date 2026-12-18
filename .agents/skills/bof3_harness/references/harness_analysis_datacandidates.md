# harness.analysis.datacandidates

Source: `tools/python/harness/analysis/datacandidates.py`

Purpose: Rank unlifted ``asm`` ranges that look like data rather than functions

## Call patterns

- `bin/harness analysis data-candidates` kind `label`, entry `main`: `bin/harness analysis data-candidates emi/etc/shop/00 --json`

Entry contract: owner module entry is called with `argv` preserving action token policy; returns integer process exit code (0 success).

## Public module API signatures

- `def collect_data_candidates(root: Path, target_ids: list[str], *, limit: int=200) -> dict`
  - Return ranked non-function ``asm`` ranges across the selected targets.
- `def run(args) -> int`
  - CLI entry point: rank unlifted ``asm`` ranges that look like data.
- `def build_parser() -> 'argparse.ArgumentParser'`
- `def main(argv=None) -> int`

Return/error contract: entry result is exit status; errors map to non-zero status and stderr diagnostics through harness logging.
