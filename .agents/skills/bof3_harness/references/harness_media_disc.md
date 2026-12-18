# harness.media.disc

Source: `tools/python/harness/media/disc.py`

Purpose: ``bin/harness media disc``: repository-owned disc inspection and extraction

## Call patterns

- `bin/harness media disc` kind `label`, entry `main`: `bin/harness media disc extract -i inputs/external/disc.cue -o out/extracted`

Entry contract: owner module entry is called with `argv` preserving action token policy; returns integer process exit code (0 success).

## Public module API signatures

- `def main(argv: list[str] | None=None) -> int`

Return/error contract: entry result is exit status; errors map to non-zero status and stderr diagnostics through harness logging.
