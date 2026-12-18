# emi archive

`bin/harness emi archive list archive.EMI`: list, extract or repack EMI archives

Owner: `harness.emi.archive` entry `main` kind `label`.

## ActionInput

Pydantic v2 model `harness.config.ActionInput`:

- `argv: list[str]` required command words for JSON pipe invocation.
- `json: bool = False` parser JSON flag field.
- Extra parser fields allowed by the action input model.

JSON request:

```json
{"argv":["emi","archive","list","archive.EMI"]}
```

Parser usage:

```text
Usage: emi-ex [extract] [OPTIONS] <archive.EMI> [index] emi-ex pack -o <archive.EMI> [-J [manifest]] <folder> emi-ex pack -o <archive.EMI> [-t N] -i <files...> emi-ex list <archive.EMI> emi-ex replace-entry <archive.EMI> <index> <payload> -o <output.EMI>
```

## ActionOutput

Frozen Pydantic v2 model `harness.config.ActionOutput` fields: `exit_code: int | None = 0`, `status: str = "ok"`, `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

JSON response:

```json
{"exit_code":0,"status":"ok","detail":null,"stdout":"","stderr":"","result":null}
```

Invalid input returns `exit_code: 2` and `status: "error"`; action failures keep nonzero exit and stderr diagnostics.
