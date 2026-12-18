# build payload

`bin/harness build payload exe/logo --output-dir out/payloads/logo --json`: build a verified hybrid executable or resident EMI payload

Owner: `harness.commands.build_payload` entry `main` kind `label`.

## ActionInput

Pydantic v2 model `harness.config.ActionInput`:

- `argv: list[str]` required command words for JSON pipe invocation.
- `json: bool = False` parser JSON flag field.
- Extra parser fields allowed by the action input model.

JSON request:

```json
{"argv":["build","payload","exe/logo","--output-dir","out/payloads/logo","--json"]}
```

Parser usage:

```text
usage: bin/harness build payload [-h] --output-dir OUTPUT_DIR [--json] [--root ROOT] [--example] target
```

## ActionOutput

Frozen Pydantic v2 model `harness.config.ActionOutput` fields: `exit_code: int | None = 0`, `status: str = "ok"`, `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

JSON response:

```json
{"exit_code":0,"status":"ok","detail":null,"stdout":"","stderr":"","result":null}
```

Invalid input returns `exit_code: 2` and `status: "error"`; action failures keep nonzero exit and stderr diagnostics.
