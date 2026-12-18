# analysis data-labels

flag asm subsegments whose bytes are decisively data.

Owner: `harness.analysis.datalabels` entry `main` kind `label`.

## ActionInput

`harness.config.ActionInput` (Pydantic v2) accepts `argv: list[str]` command words, `json: bool = False`, and parser-defined extra fields.

Parser usage:
```text
usage: bin/harness analysis data-labels [-h] [--root ROOT] [--example]
                                        [--json] [--check]
                                        [targets ...]
```
Parsed arguments:
- `-h/--help` -> `help` (flag) - show this help message and exit
- `--root` -> `root` (Path default=PosixPath('/mnt/PROJECTS/repos/rebof3-simple'))
- `--example` -> `example` (flag default=False) - print a minimal invocation
- `targets` (positional optional) - target ids; default is every target
- `--json` -> `json` (flag default=False)
- `--check` -> `check` (flag default=False) - exit 1 when any decisive finding remains, for use as a gate

Request example:

```json
{"argv":["analysis","data-labels","emi/world00/area030/04","--check"]}
```

## ActionOutput

Frozen Pydantic v2 `harness.config.ActionOutput` envelope:

- `exit_code: int | None = 0`; `status: str = "ok"` (`error` on nonzero exit).
- `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

Invocation runs this owner handler; command output is captured on stdout/stderr, `result` is null in the JSON pipe envelope.
Invalid input or parser refusal returns `exit_code: 2` with `status: "error"` and diagnostics on stderr/stdout.
