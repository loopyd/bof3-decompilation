# harness.config
Purpose: Pydantic v2 request/response contracts for CLI and JSON pipe control.

## ActionInput(HarnessModel)
Fields: `json: bool = False`; `argv: list[str] = []`; extra parsed action fields allowed (`extra="allow"`, `arbitrary_types_allowed=True`).
Use: normal `run_main` validates argparse namespace into ActionInput; JSON pipe validates one request object.
## ActionOutput(HarnessModel)
Frozen fields: `exit_code: int|None = 0`, `status: str = "ok"`, `detail: str|None = None`, `stdout: str|None = None`, `stderr: str|None = None`, `result: Any = None`.
Pipe response: exactly one JSON object; exit 0 -> status ok; non-zero/validation errors -> status error, exit_code 2 for invalid ActionInput.
Example: `printf '%s' '{"argv":["--example"]}' | bin/harness`.
