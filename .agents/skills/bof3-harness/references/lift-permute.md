# lift permute

`bin/harness lift permute exe/logo@0xADDRESS`: source-shape search

Owner: `harness.commands.permute` entry `main` kind `label`.

## ActionInput

Pydantic v2 model `harness.config.ActionInput`:

- `argv: list[str]` required command words for JSON pipe invocation.
- `json: bool = False` parser JSON flag field.
- Extra parser fields allowed by the action input model.

JSON request:

```json
{"argv":["lift","permute","exe/logo@0xADDRESS"]}
```

Parser usage:

```text
usage: bin/harness lift permute [-h] [--root ROOT] [--example] [--prepare-only] [--prepared] [--show-errors] [--show-timings] [--print-diffs] [--abort-exceptions] [--better-only] [--best-only] [--all-improvements] [--stop-on-zero] [--no-stop-on-zero] [--quiet] [--verbose] [--stack-diffs] [--no-context-output] [--no-ignore-branch-targets] [--algorithm {difflib,levenshtein}] [--keep-prob KEEP_PROB] [--only-if-below ONLY_IF_BELOW] [--speed [SPEED]] [--seed SEED] [-j JOBS] [--debug] [source] [function] [directory]
```

## ActionOutput

Frozen Pydantic v2 model `harness.config.ActionOutput` fields: `exit_code: int | None = 0`, `status: str = "ok"`, `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

JSON response:

```json
{"exit_code":0,"status":"ok","detail":null,"stdout":"","stderr":"","result":null}
```

Invalid input returns `exit_code: 2` and `status: "error"`; action failures keep nonzero exit and stderr diagnostics.
