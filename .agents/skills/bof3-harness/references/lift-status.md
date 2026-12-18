# lift status

`bin/harness lift status exe/logo`: audit exact/partial/invalid lifts

Owner: `harness.commands.decomp_status` entry `main` kind `label`.

## ActionInput

Pydantic v2 model `harness.config.ActionInput`:

- `argv: list[str]` required command words for JSON pipe invocation.
- `json: bool = False` parser JSON flag field.
- Extra parser fields allowed by the action input model.

JSON request:

```json
{"argv":["lift","status","exe/logo"]}
```

Parser usage:

```text
usage: bin/harness lift status [-h] [--root ROOT] [--example] [--json] [--detail {minimal,normal,full}] [--no-cache] [--coverage-only] [-o OUT] [TARGET ...]
```

## ActionOutput

Frozen Pydantic v2 model `harness.config.ActionOutput` fields: `exit_code: int | None = 0`, `status: str = "ok"`, `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

JSON response:

```json
{"exit_code":0,"status":"ok","detail":null,"stdout":"","stderr":"","result":null}
```

Invalid input returns `exit_code: 2` and `status: "error"`; action failures keep nonzero exit and stderr diagnostics.
