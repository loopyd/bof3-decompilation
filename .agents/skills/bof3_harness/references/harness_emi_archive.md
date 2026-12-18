# harness.emi.archive

Source: `tools/python/harness/emi/archive.py`

Purpose: ``bin/harness emi archive``: repository-owned EMI archive operations

## Call patterns

- `bin/harness emi archive` kind `label`, entry `main`: `bin/harness emi archive list archive.EMI`

Entry contract: owner module entry is called with `argv` preserving action token policy; returns integer process exit code (0 success).

## Public module API signatures

- `def main(argv: list[str] | None=None) -> int`

Return/error contract: entry result is exit status; errors map to non-zero status and stderr diagnostics through harness logging.
