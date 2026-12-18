# media disc

inspect and extract original disc files.

Owner: `harness.media.disc` entry `main` kind `label`.

## ActionInput

`harness.config.ActionInput` (Pydantic v2) accepts `argv: list[str]` command words, `json: bool = False`, and parser-defined extra fields.

Parser help:
```text
Usage: bof3-disk <extract|rebuild|replace|lba-json|checksum|verify> [options]
  -i input  -o output  -x extract-dir  -p project.xml  -r raw-root
  -c cue    -l log     -q quiet        -v verbose
  replace: -i image -o new-image --path ISO-file --replacement file
```

Request example:

```json
{"argv":["media","disc","extract","-i","inputs/external/disc.cue","-o","out/extracted"]}
```

## ActionOutput

Frozen Pydantic v2 `harness.config.ActionOutput` envelope:

- `exit_code: int | None = 0`; `status: str = "ok"` (`error` on nonzero exit).
- `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

Invocation runs this owner handler; command output is captured on stdout/stderr, `result` is null in the JSON pipe envelope.
Invalid input or parser refusal returns `exit_code: 2` with `status: "error"` and diagnostics on stderr/stdout.
