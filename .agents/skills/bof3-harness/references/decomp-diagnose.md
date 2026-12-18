# decomp diagnose

diagnose one parent lift request.

Owner: `harness.commands.agent_run` entry `main` kind `passthrough`.

## ActionInput

`harness.config.ActionInput` (Pydantic v2) accepts `argv: list[str]` command words, `json: bool = False`, and parser-defined extra fields.

Parser usage:
```text
usage: bin/harness decomp [-h] [--root ROOT] [--example] {diagnose,audit} ...
```
Parsed arguments:
- `-h/--help` -> `help` (flag) - show this help message and exit
- `--root` -> `root` (Path default=PosixPath('/mnt/PROJECTS/repos/rebof3-simple'))
- `--example` -> `example` (flag default=False) - print a minimal invocation
Subcommands:
- `diagnose`: `-h/--help` -> `help` (flag); `request` (positional required); `--expected-request-digest` -> `expected_request_digest` (str required); `--output` -> `output` (str required)
- `audit`: `-h/--help` -> `help` (flag); `diagnosis` (positional required); `proposal` (positional required); `--expected-diagnosis-digest` -> `expected_diagnosis_digest` (str required); `--expected-proposal-sha256` -> `expected_proposal_sha256` (str required); `--output` -> `output` (str required); `--proposal-format` -> `proposal_format` (str choices=mission,unmeasured default="mission")

Request example:

```json
{"argv":["decomp","diagnose","out/mission-request.json","--expected-request-digest","PIN","--output","out/reviews/lift-diagnosis/BEFORE"]}
```

## ActionOutput

Frozen Pydantic v2 `harness.config.ActionOutput` envelope:

- `exit_code: int | None = 0`; `status: str = "ok"` (`error` on nonzero exit).
- `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

Invocation forwards the action token and remaining arguments to this owner; owner output is captured on stdout/stderr.
Invalid input or parser refusal returns `exit_code: 2` with `status: "error"` and diagnostics on stderr/stdout.
