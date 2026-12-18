# harness.commands.textures

Source: `tools/python/harness/commands/textures.py`

Purpose: index, query, verify, unpack, and pack BOF3 graphics

## Call patterns

- `bin/harness textures build` kind `label`, entry `build_main`: `bin/harness textures build`
- `bin/harness textures categories` kind `passthrough`, entry `main`: `bin/harness textures categories --json`
- `bin/harness textures ranges` kind `passthrough`, entry `main`: `bin/harness textures ranges out/extracted/SLUS_004.22 --json`
- `bin/harness textures index` kind `passthrough`, entry `main`: `bin/harness textures index out/extracted --output out/textures/index.json`
- `bin/harness textures query` kind `passthrough`, entry `main`: `bin/harness textures query out/textures/index.json --category font --json`
- `bin/harness textures unpack` kind `passthrough`, entry `main`: `bin/harness textures unpack out/extracted/BIN/ETC/FIRST.EMI --output out/textures/first`
- `bin/harness textures pack` kind `passthrough`, entry `main`: `bin/harness textures pack out/textures/first --output out/textures/packed --json`
- `bin/harness textures frame` kind `passthrough`, entry `main`: `bin/harness textures frame EDIT_PACKAGE --asset RESOURCE_ID --context CONTEXT.json --output NEW_DIRECTORY`
- `bin/harness textures verify` kind `passthrough`, entry `main`: `bin/harness textures verify out/extracted --json`
- `bin/harness textures coverage` kind `passthrough`, entry `main`: `bin/harness textures coverage out/extracted --strict --json`
- `bin/harness textures package` kind `passthrough`, entry `main`: `bin/harness textures package out/textures/sources.zip`

Entry contract: owner module entry is called with `argv` preserving action token policy; returns integer process exit code (0 success).

## Public module API signatures

- `def build_binary(layout: RepoLayout) -> Path`
- `def diagnose(layout: RepoLayout) -> str`
- `def run_tool(args: argparse.Namespace) -> int`
- `def run_build(args: argparse.Namespace) -> int`
- `def build_parser() -> argparse.ArgumentParser`
- `def build_command_parser() -> argparse.ArgumentParser`
- `def main(argv: list[str] | None=None) -> int`
- `def build_main(argv: list[str] | None=None) -> int`

Return/error contract: entry result is exit status; errors map to non-zero status and stderr diagnostics through harness logging.
