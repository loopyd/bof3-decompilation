# harness.commands.campaign

Source: `tools/python/harness/commands/campaign.py`

Purpose: ``bin/harness lift campaign``: delta-based lift campaign bookkeeping

## Call patterns

- `bin/harness lift campaign` kind `label`, entry `main`: `bin/harness lift campaign sync`

Entry contract: owner module entry is called with `argv` preserving action token policy; returns integer process exit code (0 success).

## Public module API signatures

- `def build_parser() -> argparse.ArgumentParser`
- `def main(argv: list[str] | None=None) -> int`

Return/error contract: entry result is exit status; errors map to non-zero status and stderr diagnostics through harness logging.
