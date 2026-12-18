# agent context

assemble bounded worker/cleanup/reverse/review context.

Owner: `harness.commands.agent` entry `main` kind `label`.

## ActionInput

`harness.config.ActionInput` (Pydantic v2) accepts `argv: list[str]` command words, `json: bool = False`, and parser-defined extra fields.

Parser usage:
```text
usage: bin/harness agent context [-h] [--lead SELECTOR] [-> NEW]
                                 [--mode {stable,compatibility}] [--root ROOT]
                                 [{agents,classifier,cleanup,oracle,planner,researcher,reverse,review,reviewer,scout,worker}]
                                 [SCOPE ...]
```
Parsed arguments:
- `-h/--help` -> `help` (flag) - show this help message and exit
- `role` (positional optional choices=agents,classifier,cleanup,oracle,planner,researcher,reverse,review,reviewer,scout,worker default="agents")
- `scope` (positional optional) - cleanup request tokens or TARGET@0xADDRESS; EMI targets may use BIN/FAMILY/ARCHIVE.EMI#INDEX@0xADDRESS
- `--lead` -> `lead` (str default=[]) - explicit canonical source lead for cleanup naming-lane; never reads its payload
- `->/--rename-to` -> `rename_to` (str) - shell-safe transport for cleanup symbol/type OLD -> NEW
- `--mode` -> `mode` (str choices=stable,compatibility default="stable") - bounded tracked prefill (default) or legacy-compatible full context
- `--root` -> `root` (Path default=PosixPath('/mnt/PROJECTS/repos/rebof3-simple'))
- `--example` -> `example` (flag default=False) - ==SUPPRESS==

Request example:

```json
{"argv":["agent","context","worker"]}
```

## ActionOutput

Frozen Pydantic v2 `harness.config.ActionOutput` envelope:

- `exit_code: int | None = 0`; `status: str = "ok"` (`error` on nonzero exit).
- `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

Invocation runs this owner handler; command output is captured on stdout/stderr, `result` is null in the JSON pipe envelope.
Invalid input or parser refusal returns `exit_code: 2` with `status: "error"` and diagnostics on stderr/stdout.
