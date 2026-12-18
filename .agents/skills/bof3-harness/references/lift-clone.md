# lift clone

`bin/harness lift clone emi/bmagic/magic003/03@0xADDRESS --from src/bof3/battle/clearSharedWorkCells.c --json`: generate a self-contained clone of a byte-identical duplicate lift

Owner: `harness.commands.clone` entry `main` kind `label`.

## ActionInput

Pydantic v2 model `harness.config.ActionInput`:

- `argv: list[str]` required command words for JSON pipe invocation.
- `json: bool = False` parser JSON flag field.
- Extra parser fields allowed by the action input model.

JSON request:

```json
{"argv":["lift","clone","emi/bmagic/magic003/03@0xADDRESS","--from","src/bof3/battle/clearSharedWorkCells.c","--json"]}
```

Parser usage:

```text
usage: bin/harness lift clone [-h] --from SOURCE [--name NAME] [--apply] [--json] [-o OUTPUT] [--root ROOT] [--example] selector
```

## ActionOutput

Frozen Pydantic v2 model `harness.config.ActionOutput` fields: `exit_code: int | None = 0`, `status: str = "ok"`, `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

JSON response:

```json
{"exit_code":0,"status":"ok","detail":null,"stdout":"","stderr":"","result":null}
```

Invalid input returns `exit_code: 2` and `status: "error"`; action failures keep nonzero exit and stderr diagnostics.
