# text extract

`bin/harness text extract out/extracted/BIN/WORLD00/AREA000.EMI -o out/text/AREA000.json`: write one text block or raw-text instance as an editable JSON document

Owner: `harness.commands.text` entry `main` kind `passthrough`.

## ActionInput

Pydantic v2 model `harness.config.ActionInput`:

- `argv: list[str]` required command words for JSON pipe invocation.
- `json: bool = False` parser JSON flag field.
- Extra parser fields allowed by the action input model.

JSON request:

```json
{"argv":["text","extract","out/extracted/BIN/WORLD00/AREA000.EMI","-o","out/text/AREA000.json"]}
```

Parser usage:

```text
Usage: bof3-text extract [OPTIONS] --output <OUTPUT> <ARCHIVE>
```

## ActionOutput

Frozen Pydantic v2 model `harness.config.ActionOutput` fields: `exit_code: int | None = 0`, `status: str = "ok"`, `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

JSON response:

```json
{"exit_code":0,"status":"ok","detail":null,"stdout":"","stderr":"","result":null}
```

Invalid input returns `exit_code: 2` and `status: "error"`; action failures keep nonzero exit and stderr diagnostics.
