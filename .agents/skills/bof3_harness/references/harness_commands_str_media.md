# harness.commands.str_media

Source: `tools/python/harness/commands/str_media.py`

Purpose: Inspect, validate, or convert one extracted STR stream

## Call patterns

- `bin/harness media str` kind `label`, entry `main`: `bin/harness media str inspect out/extracted/INTRO.STR`

Entry contract: owner module entry is called with `argv` preserving action token policy; returns integer process exit code (0 success).

## Public module API signatures

- `def run_inspect(args: argparse.Namespace) -> int`
- `def run_validate(args: argparse.Namespace) -> int`
- `def run_convert(args: argparse.Namespace) -> int`
- `def build_parser() -> argparse.ArgumentParser`
- `def main(argv: list[str] | None=None) -> int`

Return/error contract: entry result is exit status; errors map to non-zero status and stderr diagnostics through harness logging.
