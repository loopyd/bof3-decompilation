# analysis data-labels

`bin/harness analysis data-labels emi/world00/area030/04 --check`: flag asm subsegments whose bytes are decisively data

Owner: `harness.analysis.datalabels` entry `main` kind `label`.

## ActionInput

Pydantic v2 model `harness.config.ActionInput`:

- `argv: list[str]` required command words for JSON pipe invocation.
- `json: bool = False` parser JSON flag field.
- Extra parser fields allowed by the action input model.

JSON request:

```json
{"argv":["analysis","data-labels","emi/world00/area030/04","--check"]}
```

Parser usage:

```text
usage: bin/harness analysis data-labels [-h] [--root ROOT] [--example] [--json] [--check] [targets ...]
```

## ActionOutput

Frozen Pydantic v2 model `harness.config.ActionOutput` fields: `exit_code: int | None = 0`, `status: str = "ok"`, `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

JSON response:

```json
{"exit_code":0,"status":"ok","detail":null,"stdout":"","stderr":"","result":null}
```

Invalid input returns `exit_code: 2` and `status: "error"`; action failures keep nonzero exit and stderr diagnostics.
