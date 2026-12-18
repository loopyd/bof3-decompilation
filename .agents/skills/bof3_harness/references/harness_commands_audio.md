# harness.commands.audio

Source: `tools/python/harness/commands/audio.py`

Purpose: Build, invoke and package the Rust BOF3 audio tools

## Call patterns

- `bin/harness audio build` kind `label`, entry `build_main`: `bin/harness audio build`
- `bin/harness audio package` kind `label`, entry `package_main`: `bin/harness audio package out/bof3-audio-source.zip`
- `bin/harness audio index` kind `passthrough`, entry `main`: `bin/harness audio index --help`
- `bin/harness audio query` kind `passthrough`, entry `main`: `bin/harness audio query --help`
- `bin/harness audio map` kind `passthrough`, entry `main`: `bin/harness audio map --help`
- `bin/harness audio extract` kind `passthrough`, entry `main`: `bin/harness audio extract --help`
- `bin/harness audio render` kind `passthrough`, entry `main`: `bin/harness audio render --help`
- `bin/harness audio pack` kind `passthrough`, entry `main`: `bin/harness audio pack --help`
- `bin/harness audio compile` kind `passthrough`, entry `main`: `bin/harness audio compile --help`
- `bin/harness audio verify` kind `passthrough`, entry `main`: `bin/harness audio verify --help`

Entry contract: owner module entry is called with `argv` preserving action token policy; returns integer process exit code (0 success).

## Public module API signatures

- `def build_binary(root: Path | None=None) -> Path | None`
  - Build the host and owned guest driver with the project toolchains.
- `def run_tool(args: argparse.Namespace) -> int`
- `def run_build(args: argparse.Namespace) -> int`
- `def collect_sources(root: Path) -> list[Path]`
  - Allow only authored crate inputs, never media, binaries or build caches.
- `def write_package(root: Path, output: Path) -> None`
  - Publish a complete ZIP atomically; failures preserve an existing output.
- `def run_package(args: argparse.Namespace) -> int`
- `def build_parser() -> argparse.ArgumentParser`
- `def build_command_parser() -> argparse.ArgumentParser`
- `def package_parser() -> argparse.ArgumentParser`
- `def main(argv: list[str] | None=None) -> int`
- `def build_main(argv: list[str] | None=None) -> int`
- `def package_main(argv: list[str] | None=None) -> int`

Return/error contract: entry result is exit status; errors map to non-zero status and stderr diagnostics through harness logging.
