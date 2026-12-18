# harness.commands.text

Source: `tools/python/harness/commands/text.py`

Purpose: text extraction, analysis, safe edits, corpus search and source coverage

## Call patterns

- `bin/harness text coverage` kind `passthrough`, entry `main`: `bin/harness text coverage --root out/extracted --strict`
- `bin/harness text extract-corpus` kind `passthrough`, entry `main`: `bin/harness text extract-corpus --root out/extracted -o out/text-export`
- `bin/harness text analyze` kind `passthrough`, entry `main`: `bin/harness text analyze out/extracted/BIN/WORLD00/AREA000.EMI`
- `bin/harness text prepare` kind `passthrough`, entry `main`: `bin/harness text prepare --root out/extracted/BIN`
- `bin/harness text index` kind `passthrough`, entry `main`: `bin/harness text index out/extracted/BIN/WORLD00/AREA000.EMI`
- `bin/harness text extract` kind `passthrough`, entry `main`: `bin/harness text extract out/extracted/BIN/WORLD00/AREA000.EMI -o out/text/AREA000.json`
- `bin/harness text validate` kind `passthrough`, entry `main`: `bin/harness text validate out/text/AREA000.json`
- `bin/harness text scan` kind `passthrough`, entry `main`: `bin/harness text scan out/extracted/BIN/WORLD00/AREA000.EMI --json`
- `bin/harness text probe` kind `passthrough`, entry `main`: `bin/harness text probe out/extracted/BIN/WORLD00/AREA000.EMI --round-trip`
- `bin/harness text windows` kind `passthrough`, entry `main`: `bin/harness text windows --root out/extracted/BIN`
- `bin/harness text vocabulary` kind `passthrough`, entry `main`: `bin/harness text vocabulary`
- `bin/harness text readability` kind `passthrough`, entry `main`: `bin/harness text readability --text 'Worker CTTTT'`
- `bin/harness text payloads` kind `passthrough`, entry `main`: `bin/harness text payloads --root out/extracted/BIN`
- `bin/harness text verify` kind `passthrough`, entry `main`: `bin/harness text verify`
- `bin/harness text map` kind `passthrough`, entry `main`: `bin/harness text map`
- `bin/harness text build-index` kind `passthrough`, entry `main`: `bin/harness text build-index`
- `bin/harness text search` kind `passthrough`, entry `main`: `bin/harness text search --grep spring`
- `bin/harness text pack` kind `passthrough`, entry `main`: `bin/harness text pack --original out/extracted/BIN/WORLD00/AREA000.EMI --text out/text/AREA000.json -o out/text/AREA000.EMI`
- `bin/harness text query` kind `passthrough`, entry `main`: `bin/harness text query out/extracted/BIN/WORLD00/AREA000.EMI --grep McNeil`

Entry contract: owner module entry is called with `argv` preserving action token policy; returns integer process exit code (0 success).

## Public module API signatures

- `def tool_binary() -> str | None`
  - The tool's binary, built or refreshed when needed; ``None`` after an actionable message.
- `def main(argv: list[str] | None=None) -> int`

Return/error contract: entry result is exit status; errors map to non-zero status and stderr diagnostics through harness logging.
