# analysis data-candidates

rank unlifted asm ranges that look like data, not functions.

Owner: `harness.analysis.datacandidates` entry `main` kind `label`.

## ActionInput

`harness.config.ActionInput` (Pydantic v2) accepts `argv: list[str]` command words, `json: bool = False`, and parser-defined extra fields.

Parser usage:
```text
usage: bin/harness analysis data-candidates [-h] [--json] [--limit LIMIT]
                                            [--root ROOT] [--example]
                                            [targets ...]
```
Parsed arguments:
- `-h/--help` -> `help` (flag) - show this help message and exit
- `targets` (positional optional) - target ids (default: all)
- `--json` -> `json` (flag default=False)
- `--limit` -> `limit` (int default=200)
- `--root` -> `root` (Path default=PosixPath('/mnt/PROJECTS/repos/rebof3-simple'))
- `--example` -> `example` (flag default=False) - print a minimal invocation

Request example:

```json
{"argv":["analysis","data-candidates","emi/etc/shop/00","--json"]}
```

## ActionOutput

Frozen Pydantic v2 `harness.config.ActionOutput` envelope:

- `exit_code: int | None = 0`; `status: str = "ok"` (`error` on nonzero exit).
- `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

Invocation runs this owner handler; command output is captured on stdout/stderr, `result` is null in the JSON pipe envelope.
Invalid input or parser refusal returns `exit_code: 2` with `status: "error"` and diagnostics on stderr/stdout.
