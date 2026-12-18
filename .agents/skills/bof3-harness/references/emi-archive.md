# emi archive

list, extract or repack EMI archives.

Owner: `harness.emi.archive` entry `main` kind `label`.

## ActionInput

`harness.config.ActionInput` (Pydantic v2) accepts `argv: list[str]` command words, `json: bool = False`, and parser-defined extra fields.

Parser help:
```text
Usage: emi-ex [extract] [OPTIONS] <archive.EMI> [index]
       emi-ex pack -o <archive.EMI> [-J [manifest]] <folder>
       emi-ex pack -o <archive.EMI> [-t N] -i <files...>
       emi-ex list <archive.EMI>
       emi-ex replace-entry <archive.EMI> <index> <payload> -o <output.EMI>
```

Request example:

```json
{"argv":["emi","archive","list","archive.EMI"]}
```

## ActionOutput

Frozen Pydantic v2 `harness.config.ActionOutput` envelope:

- `exit_code: int | None = 0`; `status: str = "ok"` (`error` on nonzero exit).
- `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

Invocation runs this owner handler; command output is captured on stdout/stderr, `result` is null in the JSON pipe envelope.
Invalid input or parser refusal returns `exit_code: 2` with `status: "error"` and diagnostics on stderr/stdout.
