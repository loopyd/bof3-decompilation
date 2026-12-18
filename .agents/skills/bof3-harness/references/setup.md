# setup

`bin/harness setup --component pcsx-redux`: prepare repository toolchains

Owner: `harness.commands.setup` entry `main` kind `passthrough`.

## ActionInput

Pydantic v2 model `harness.config.ActionInput`:

- `argv: list[str]` required command words for JSON pipe invocation.
- `json: bool = False` parser JSON flag field.
- Extra parser fields allowed by the action input model.

JSON request:

```json
{"argv":["setup","--component","pcsx-redux"]}
```

Parser usage:

```text
usage: setup [-h] [--root ROOT] [--component {all,bios,pcsx-redux,psyqo,rz-psxdec,decomp-permuter,textures,audio}] [--psyq-archive PSYQ_ARCHIVE] [--psyq-url PSYQ_URL] [--force]
```

## ActionOutput

Frozen Pydantic v2 model `harness.config.ActionOutput` fields: `exit_code: int | None = 0`, `status: str = "ok"`, `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

JSON response:

```json
{"exit_code":0,"status":"ok","detail":null,"stdout":"","stderr":"","result":null}
```

Invalid input returns `exit_code: 2` and `status: "error"`; action failures keep nonzero exit and stderr diagnostics.
