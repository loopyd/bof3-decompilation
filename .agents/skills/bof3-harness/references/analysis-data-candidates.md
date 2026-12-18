# analysis data-candidates

`bin/harness analysis data-candidates emi/etc/shop/00 --json`: rank unlifted asm ranges that look like data, not functions

Owner: `harness.analysis.datacandidates` entry `main` kind `label`.

## ActionInput

Pydantic v2 model `harness.config.ActionInput`:

- `argv: list[str]` required command words for JSON pipe invocation.
- `json: bool = False` parser JSON flag field.
- Extra parser fields allowed by the action input model.

JSON request:

```json
{"argv":["analysis","data-candidates","emi/etc/shop/00","--json"]}
```

Parser usage:

```text
usage: bin/harness analysis data-candidates [-h] [--json] [--limit LIMIT] [--root ROOT] [--example] [targets ...]
```

## ActionOutput

Frozen Pydantic v2 model `harness.config.ActionOutput` fields: `exit_code: int | None = 0`, `status: str = "ok"`, `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

JSON response:

```json
{"exit_code":0,"status":"ok","detail":null,"stdout":"","stderr":"","result":null}
```

Invalid input returns `exit_code: 2` and `status: "error"`; action failures keep nonzero exit and stderr diagnostics.
