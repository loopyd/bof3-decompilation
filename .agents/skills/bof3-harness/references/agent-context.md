# agent context

`bin/harness agent context worker`: assemble bounded worker/cleanup/reverse/review context

Owner: `harness.commands.agent` entry `main` kind `label`.

## ActionInput

Pydantic v2 model `harness.config.ActionInput`:

- `argv: list[str]` required command words for JSON pipe invocation.
- `json: bool = False` parser JSON flag field.
- Extra parser fields allowed by the action input model.

JSON request:

```json
{"argv":["agent","context","worker"]}
```

Parser usage:

```text
usage: bin/harness agent context [-h] [--lead SELECTOR] [-> NEW] [--mode {stable,compatibility}] [--root ROOT] [{agents,classifier,cleanup,oracle,planner,researcher,reverse,review,reviewer,scout,worker}] [SCOPE ...]
```

## ActionOutput

Frozen Pydantic v2 model `harness.config.ActionOutput` fields: `exit_code: int | None = 0`, `status: str = "ok"`, `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

JSON response:

```json
{"exit_code":0,"status":"ok","detail":null,"stdout":"","stderr":"","result":null}
```

Invalid input returns `exit_code: 2` and `status: "error"`; action failures keep nonzero exit and stderr diagnostics.
