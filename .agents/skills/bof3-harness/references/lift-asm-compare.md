# lift asm-compare

`bin/harness lift asm-compare exe/logo@0xADDRESS`: print aligned original and current assembly

Owner: `harness.commands.lift` entry `main` kind `passthrough`.

## ActionInput

Pydantic v2 model `harness.config.ActionInput`:

- `argv: list[str]` required command words for JSON pipe invocation.
- `json: bool = False` parser JSON flag field.
- Extra parser fields allowed by the action input model.

JSON request:

```json
{"argv":["lift","asm-compare","exe/logo@0xADDRESS"]}
```

Parser usage:

```text
usage: bin/harness lift asm-compare [-h] [--example] [--context CONTEXT] [function]
```

## ActionOutput

Frozen Pydantic v2 model `harness.config.ActionOutput` fields: `exit_code: int | None = 0`, `status: str = "ok"`, `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

JSON response:

```json
{"exit_code":0,"status":"ok","detail":null,"stdout":"","stderr":"","result":null}
```

Invalid input returns `exit_code: 2` and `status: "error"`; action failures keep nonzero exit and stderr diagnostics.
