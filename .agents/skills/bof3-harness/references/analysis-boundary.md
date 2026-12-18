# analysis boundary

research function/global conflicts without the reverse index.

Owner: `harness.commands.boundary` entry `main` kind `label`.

## ActionInput

`harness.config.ActionInput` (Pydantic v2) accepts `argv: list[str]` command words, `json: bool = False`, and parser-defined extra fields.

Parser usage:
```text
usage: bin/harness analysis boundary [-h] [--root ROOT] [--probe-textbin]
                                     [--json] [-o OUTPUT] [--example]
                                     [selectors ...]
```
Parsed arguments:
- `-h/--help` -> `help` (flag) - show this help message and exit
- `--root` -> `root` (Path default=PosixPath('/mnt/PROJECTS/repos/rebof3-simple'))
- `selectors` (positional optional) - TARGET conflicts or TARGET@0xADDRESS evidence; default: all targets
- `--probe-textbin` -> `probe_textbin` (flag default=False) - run isolated before/after Splat splits; never apply
- `--json` -> `json` (flag default=False)
- `-o/--output` -> `output` (str) - new report under out/ (no overwrite)
- `--example` -> `example` (flag default=False) - print a minimal invocation

Request example:

```json
{"argv":["analysis","boundary","emi/etc/commu00/00","--json"]}
```

## ActionOutput

Frozen Pydantic v2 `harness.config.ActionOutput` envelope:

- `exit_code: int | None = 0`; `status: str = "ok"` (`error` on nonzero exit).
- `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

Invocation runs this owner handler; command output is captured on stdout/stderr, `result` is null in the JSON pipe envelope.
Invalid input or parser refusal returns `exit_code: 2` with `status: "error"` and diagnostics on stderr/stdout.
