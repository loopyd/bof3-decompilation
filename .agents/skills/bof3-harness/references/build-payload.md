# build payload

build a verified hybrid executable or resident EMI payload.

Owner: `harness.commands.build_payload` entry `main` kind `label`.

## ActionInput

`harness.config.ActionInput` (Pydantic v2) accepts `argv: list[str]` command words, `json: bool = False`, and parser-defined extra fields.

Parser usage:
```text
usage: bin/harness build payload [-h] --output-dir OUTPUT_DIR [--json]
                                 [--root ROOT] [--example]
                                 target
```
Parsed arguments:
- `-h/--help` -> `help` (flag) - show this help message and exit
- `target` (positional required)
- `--output-dir` -> `output_dir` (Path required)
- `--json` -> `json` (flag default=False) - emit the payload report as JSON
- `--root` -> `root` (Path default=PosixPath('/mnt/PROJECTS/repos/rebof3-simple'))
- `--example` -> `example` (flag default=False) - print a minimal invocation

Request example:

```json
{"argv":["build","payload","exe/logo","--output-dir","out/payloads/logo","--json"]}
```

## ActionOutput

Frozen Pydantic v2 `harness.config.ActionOutput` envelope:

- `exit_code: int | None = 0`; `status: str = "ok"` (`error` on nonzero exit).
- `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

Invocation runs this owner handler; command output is captured on stdout/stderr, `result` is null in the JSON pipe envelope.
Invalid input or parser refusal returns `exit_code: 2` with `status: "error"` and diagnostics on stderr/stdout.
