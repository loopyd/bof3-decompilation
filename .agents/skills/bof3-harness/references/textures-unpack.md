# textures unpack

export a self-contained editable asset package.

Owner: `harness.commands.textures` entry `main` kind `passthrough`.

## ActionInput

`harness.config.ActionInput` (Pydantic v2) accepts `argv: list[str]` command words, `json: bool = False`, and parser-defined extra fields.

Parser usage:
```text
usage: bin/harness textures [--example]
                            {categories,index,query,unpack,pack,frame,verify,coverage,ranges,package}
                            ...
```
Parsed arguments:
- `--example` -> `example` (flag default=False) - print a minimal invocation
- `operation` (positional required choices=categories,index,query,unpack,pack,frame,verify,coverage,ranges,package)
- `arguments` (positional required)

Request example:

```json
{"argv":["textures","unpack","out/extracted/BIN/ETC/FIRST.EMI","--output","out/textures/first"]}
```

## ActionOutput

Frozen Pydantic v2 `harness.config.ActionOutput` envelope:

- `exit_code: int | None = 0`; `status: str = "ok"` (`error` on nonzero exit).
- `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

Invocation forwards the action token and remaining arguments to this owner; owner output is captured on stdout/stderr.
Invalid input or parser refusal returns `exit_code: 2` with `status: "error"` and diagnostics on stderr/stdout.
