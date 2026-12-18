# harness.commands.tool

Source: `tools/python/harness/commands/tool.py`

Purpose: Dispatch one repository-owned executable toolchain

## Call patterns

- `bin/harness analysis rizin` kind `fixed`, entry `main`: `bin/harness analysis rizin -c 'axt @ 0xADDRESS'`
- `bin/harness analysis spimdisasm` kind `fixed`, entry `main`: `bin/harness analysis spimdisasm --help`

Entry contract: owner module entry is called with `argv` preserving action token policy; returns integer process exit code (0 success).

## Public module API signatures

- `def run(args: argparse.Namespace) -> int`
- `def build_parser() -> argparse.ArgumentParser`
- `def main(argv: list[str] | None=None) -> int`

Return/error contract: entry result is exit status; errors map to non-zero status and stderr diagnostics through harness logging.
