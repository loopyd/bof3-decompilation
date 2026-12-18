# textures unpack

`bin/harness textures unpack out/extracted/BIN/ETC/FIRST.EMI --output out/textures/first`: export a self-contained editable asset package

Owner: `harness.commands.textures` entry `main` kind `passthrough`.

## ActionInput

Pydantic v2 model `harness.config.ActionInput`:

- `argv: list[str]` required command words for JSON pipe invocation.
- `json: bool = False` parser JSON flag field.
- Extra parser fields allowed by the action input model.

JSON request:

```json
{"argv":["textures","unpack","out/extracted/BIN/ETC/FIRST.EMI","--output","out/textures/first"]}
```

Parser usage:

```text
Usage: bof3-textures unpack [OPTIONS] --output <OUTPUT> <INPUT>
```

## ActionOutput

Frozen Pydantic v2 model `harness.config.ActionOutput` fields: `exit_code: int | None = 0`, `status: str = "ok"`, `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

JSON response:

```json
{"exit_code":0,"status":"ok","detail":null,"stdout":"","stderr":"","result":null}
```

Invalid input returns `exit_code: 2` and `status: "error"`; action failures keep nonzero exit and stderr diagnostics.
