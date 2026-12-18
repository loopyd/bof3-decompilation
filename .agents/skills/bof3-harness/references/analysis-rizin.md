# analysis rizin

`bin/harness analysis rizin -c 'axt @ 0xADDRESS'`: run the pinned local Rizin analyzer

Owner: `harness.commands.tool` entry `main` kind `fixed`.

## ActionInput

Pydantic v2 model `harness.config.ActionInput`:

- `argv: list[str]` required command words for JSON pipe invocation.
- `json: bool = False` parser JSON flag field.
- Extra parser fields allowed by the action input model.

JSON request:

```json
{"argv":["analysis","rizin","-c","axt @ 0xADDRESS"]}
```

## ActionOutput

Frozen Pydantic v2 model `harness.config.ActionOutput` fields: `exit_code: int | None = 0`, `status: str = "ok"`, `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

JSON response:

```json
{"exit_code":0,"status":"ok","detail":null,"stdout":"","stderr":"","result":null}
```

Invalid input returns `exit_code: 2` and `status: "error"`; action failures keep nonzero exit and stderr diagnostics.

Parser note: `analysis rizin` is a fixed node; arguments after the node pass directly to the pinned Rizin command, and `--help` belongs to Rizin itself.

Parser note: `analysis rizin` is a fixed node; arguments after the node pass directly to the pinned Rizin command, and `--help` belongs to Rizin itself.
