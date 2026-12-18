# media disc

`bin/harness media disc extract -i inputs/external/disc.cue -o out/extracted`: inspect and extract original disc files

Owner: `harness.media.disc` entry `main` kind `label`.

## ActionInput

Pydantic v2 model `harness.config.ActionInput`:

- `argv: list[str]` required command words for JSON pipe invocation.
- `json: bool = False` parser JSON flag field.
- Extra parser fields allowed by the action input model.

JSON request:

```json
{"argv":["media","disc","extract","-i","inputs/external/disc.cue","-o","out/extracted"]}
```

Parser usage:

```text
Usage: bof3-disk <extract|rebuild|replace|lba-json|checksum|verify> [options] -i input  -o output  -x extract-dir  -p project.xml  -r raw-root -c cue    -l log     -q quiet        -v verbose replace: -i image -o new-image --path ISO-file --replacement file
```

## ActionOutput

Frozen Pydantic v2 model `harness.config.ActionOutput` fields: `exit_code: int | None = 0`, `status: str = "ok"`, `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

JSON response:

```json
{"exit_code":0,"status":"ok","detail":null,"stdout":"","stderr":"","result":null}
```

Invalid input returns `exit_code: 2` and `status: "error"`; action failures keep nonzero exit and stderr diagnostics.
