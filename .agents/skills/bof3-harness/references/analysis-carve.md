# analysis carve

`bin/harness analysis carve emi/etc/shop/00@0xADDRESS 0x2C28:0x2D78 --json`: probe a bin->asm carve in isolation (evidence only)

Owner: `harness.analysis.carve` entry `main` kind `label`.

## ActionInput

Pydantic v2 model `harness.config.ActionInput`:

- `argv: list[str]` required command words for JSON pipe invocation.
- `json: bool = False` parser JSON flag field.
- Extra parser fields allowed by the action input model.

JSON request:

```json
{"argv":["analysis","carve","emi/etc/shop/00@0xADDRESS","0x2C28:0x2D78","--json"]}
```

Parser usage:

```text
usage: bin/harness analysis carve [-h] [--name NAME] [--json] [-o OUTPUT] [--root ROOT] [--example] selector range
```

## ActionOutput

Frozen Pydantic v2 model `harness.config.ActionOutput` fields: `exit_code: int | None = 0`, `status: str = "ok"`, `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

JSON response:

```json
{"exit_code":0,"status":"ok","detail":null,"stdout":"","stderr":"","result":null}
```

Invalid input returns `exit_code: 2` and `status: "error"`; action failures keep nonzero exit and stderr diagnostics.
