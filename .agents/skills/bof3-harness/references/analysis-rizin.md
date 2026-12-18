# analysis rizin

run the pinned local Rizin analyzer.

Owner: `harness.commands.tool` entry `main` kind `fixed` name `rizin`.

## ActionInput

`harness.config.ActionInput` (Pydantic v2) accepts `argv: list[str]` command words, `json: bool = False`, and parser-defined extra fields.

Parser usage:
```text
usage: bin/harness analysis [-h] [--root ROOT] {maspsx,rizin,spimdisasm} ...
```
Parsed arguments:
- `-h/--help` -> `help` (flag) - show this help message and exit
- `--root` -> `root` (Path default=PosixPath('/mnt/PROJECTS/repos/rebof3-simple'))
- `name` (positional required choices=maspsx,rizin,spimdisasm)
- `arguments` (positional required)
Fixed node argument: `rizin`.

Request example:

```json
{"argv":["analysis","rizin","-c","axt @ 0xADDRESS"]}
```

## ActionOutput

Frozen Pydantic v2 `harness.config.ActionOutput` envelope:

- `exit_code: int | None = 0`; `status: str = "ok"` (`error` on nonzero exit).
- `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

Invocation forwards to fixed tool `rizin`; tool stdout/stderr stay in the envelope output streams.
Invalid input or parser refusal returns `exit_code: 2` with `status: "error"` and diagnostics on stderr/stdout.
