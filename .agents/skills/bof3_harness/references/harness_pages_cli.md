# harness.pages.cli

Source: `tools/python/harness/pages/cli.py`

Purpose: Command-line interface for progress pages and the main-push hook

## Call patterns

- Domain `pages` pass-through kind `passthrough`, entry `main`: `bin/harness pages install-hook`

Entry contract: owner module entry is called with `argv` preserving action token policy; returns integer process exit code (0 success).

## Public module API signatures

- `def build_parser() -> argparse.ArgumentParser`
- `def run(args) -> int`
- `def main(argv: list[str] | None=None) -> int`

Return/error contract: entry result is exit status; errors map to non-zero status and stderr diagnostics through harness logging.
