# runtime

inspect or execute an emulator mission.

Owner: `harness.runtime.cli` entry `main` kind `passthrough`.

## ActionInput

`harness.config.ActionInput` (Pydantic v2) accepts `argv: list[str]` command words, `json: bool = False`, and parser-defined extra fields.

Parser usage:
```text
usage: bin/harness runtime [-h] [--root ROOT] [--example]
                           {status,missions,catalog,run} ...
```
Parsed arguments:
- `-h/--help` -> `help` (flag) - show this help message and exit
- `--root` -> `root` (Path default=PosixPath('/mnt/PROJECTS/repos/rebof3-simple'))
- `--example` -> `example` (flag default=False) - print a minimal invocation
Subcommands:
- `status`: `-h/--help` -> `help` (flag)
- `missions`: `-h/--help` -> `help` (flag)
- `catalog`: `-h/--help` -> `help` (flag)
- `run`: `-h/--help` -> `help` (flag); `--bios` -> `bios` (Path required); `--output` -> `output` (Path required); `--script` -> `script` (Path); `--mission` -> `mission` (str); `--executable` -> `executable` (Path); `--audio-cold-capture` -> `audio_cold_capture` (str); `--audio-cooperative-capture` -> `audio_cooperative_capture` (str); `--origin` -> `origin` (Path); `--disc` -> `disc` (Path); `--replacement` -> `replacement` (str default=[]); `--module` -> `module` (str default=[]); +3 more

Request example:

```json
{"argv":["runtime","status"]}
```

## ActionOutput

Frozen Pydantic v2 `harness.config.ActionOutput` envelope:

- `exit_code: int | None = 0`; `status: str = "ok"` (`error` on nonzero exit).
- `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

Invocation forwards the action token and remaining arguments to this owner; owner output is captured on stdout/stderr.
Invalid input or parser refusal returns `exit_code: 2` with `status: "error"` and diagnostics on stderr/stdout.
