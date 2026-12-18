# media str

inspect, validate or convert STR media.

Owner: `harness.commands.str_media` entry `main` kind `label`.

## ActionInput

`harness.config.ActionInput` (Pydantic v2) accepts `argv: list[str]` command words, `json: bool = False`, and parser-defined extra fields.

Parser usage:
```text
usage: bin/harness media str [-h] [--root ROOT] [--example]
                             {inspect,validate,convert} ...
```
Parsed arguments:
- `-h/--help` -> `help` (flag) - show this help message and exit
- `--root` -> `root` (Path default=PosixPath('/mnt/PROJECTS/repos/rebof3-simple'))
- `--example` -> `example` (flag default=False) - print a minimal invocation
Subcommands:
- `inspect`: `-h/--help` -> `help` (flag); `source` (positional required); `--output-dir` -> `output_dir` (Path); `--json` -> `json` (flag default=False)
- `validate`: `-h/--help` -> `help` (flag); `source` (positional required); `--output-dir` -> `output_dir` (Path); `--json` -> `json` (flag default=False); `--expected-fps` -> `expected_fps` (float)
- `convert`: `-h/--help` -> `help` (flag); `source` (positional required); `--output-dir` -> `output_dir` (Path); `--json` -> `json` (flag default=False); `--fps` -> `fps` (float required); `-o/--out` -> `out` (Path)

Request example:

```json
{"argv":["media","str","inspect","out/extracted/INTRO.STR"]}
```

## ActionOutput

Frozen Pydantic v2 `harness.config.ActionOutput` envelope:

- `exit_code: int | None = 0`; `status: str = "ok"` (`error` on nonzero exit).
- `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

Invocation runs this owner handler; command output is captured on stdout/stderr, `result` is null in the JSON pipe envelope.
Invalid input or parser refusal returns `exit_code: 2` with `status: "error"` and diagnostics on stderr/stdout.
