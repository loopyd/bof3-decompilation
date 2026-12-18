# harness.commands.permute

Source: `tools/python/harness/commands/permute.py`

Purpose: Prepare and run the repository's explicitly configured decomp-permuter

## Call patterns

- `bin/harness lift permute` kind `label`, entry `main`: `bin/harness lift permute exe/logo@0xADDRESS`

Entry contract: owner module entry is called with `argv` preserving action token policy; returns integer process exit code (0 success).

## Public module API signatures

- `def require_inside_root(path: Path, description: str, root: Path) -> None`
- `def resolve_function_name(source: Path, explicit: str | None, root: Path) -> str`
  - Return the compiled symbol name for the permuter workspace.
- `def default_directory(source: Path, root: Path) -> Path`
- `def assembly_path(source: Path, function: str, root: Path) -> Path`
- `def ensure_target_assembly(source: Path, function: str, directory: Path, root: Path) -> None`
- `def validate(args: argparse.Namespace, root: Path) -> tuple[Path, str, Path]`
- `def permuter_arguments(args: argparse.Namespace) -> list[str]`
- `def run(args: argparse.Namespace) -> int`
- `def build_parser() -> argparse.ArgumentParser`
- `def main(argv: list[str] | None=None) -> int`

Return/error contract: entry result is exit status; errors map to non-zero status and stderr diagnostics through harness logging.
