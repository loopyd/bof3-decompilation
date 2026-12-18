# decomp diagnose

`bin/harness decomp diagnose out/mission-request.json --expected-request-digest PIN --output out/reviews/lift-diagnosis/BEFORE`: diagnose one parent lift request

Owner: `harness.commands.agent_run` entry `main` kind `passthrough`.

## ActionInput

Pydantic v2 model `harness.config.ActionInput`:

- `argv: list[str]` required command words for JSON pipe invocation.
- `json: bool = False` parser JSON flag field.
- Extra parser fields allowed by the action input model.

JSON request:

```json
{"argv":["decomp","diagnose","out/mission-request.json","--expected-request-digest","PIN","--output","out/reviews/lift-diagnosis/BEFORE"]}
```

Parser usage:

```text
usage: bin/harness decomp diagnose [-h] --expected-request-digest EXPECTED_REQUEST_DIGEST --output OUTPUT request
```

## ActionOutput

Frozen Pydantic v2 model `harness.config.ActionOutput` fields: `exit_code: int | None = 0`, `status: str = "ok"`, `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

JSON response:

```json
{"exit_code":0,"status":"ok","detail":null,"stdout":"","stderr":"","result":null}
```

Invalid input returns `exit_code: 2` and `status: "error"`; action failures keep nonzero exit and stderr diagnostics.
