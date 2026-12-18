# lift asm-diff

compare one authored lift's assembly.

Owner: `harness.commands.lift` entry `main` kind `passthrough`.

## ActionInput

`harness.config.ActionInput` (Pydantic v2) accepts `argv: list[str]` command words, `json: bool = False`, and parser-defined extra fields.

Parser help:
```text
usage: bin/harness lift asm-diff [-h] [--example] [--json] [--image-evidence]
                                 [--detail {minimal,normal,full}]
                                 [function]

positional arguments:
  function              TARGET@0xADDRESS; EMI targets may use
                        BIN/FAMILY/ARCHIVE.EMI#INDEX@0xADDRESS

options:
  -h, --help            show this help message and exit
  --example             print a minimal invocation
  --json
  --image-evidence      include original and freshly linked function-image
                        hashes in full JSON
  --detail {minimal,normal,full}
                        output detail; defaults to normal text or full JSON
```

Request example:

```json
{"argv":["lift","asm-diff","exe/logo@0xADDRESS"]}
```

## ActionOutput

Frozen Pydantic v2 `harness.config.ActionOutput` envelope:

- `exit_code: int | None = 0`; `status: str = "ok"` (`error` on nonzero exit).
- `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

Invocation forwards the action token and remaining arguments to this owner; owner output is captured on stdout/stderr.
Invalid input or parser refusal returns `exit_code: 2` with `status: "error"` and diagnostics on stderr/stdout.
