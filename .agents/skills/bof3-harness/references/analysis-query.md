# analysis query

`bin/harness analysis query symbols func_`: query fresh indexed evidence

Owner: `harness.commands.rev_query` entry `main` kind `label`.

## ActionInput

Pydantic v2 model `harness.config.ActionInput`:

- `argv: list[str]` required command words for JSON pipe invocation.
- `json: bool = False` parser JSON flag field.
- Extra parser fields allowed by the action input model.

JSON request:

```json
{"argv":["analysis","query","symbols","func_"]}
```

Parser usage:

```text
usage: bin/harness analysis query [-h] [--root ROOT] [--example] [--json] [--allow-stale] [--limit LIMIT] {describe,symbols,xrefs,owners,calls,call-graph,symbol-tree,variables,types,type-uses,macros,macro-uses,metrics,quick-wins,hotspots,leafs,pareto,duplicates,analyzer-candidates,status,mission} ...
```

## ActionOutput

Frozen Pydantic v2 model `harness.config.ActionOutput` fields: `exit_code: int | None = 0`, `status: str = "ok"`, `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

JSON response:

```json
{"exit_code":0,"status":"ok","detail":null,"stdout":"","stderr":"","result":null}
```

Invalid input returns `exit_code: 2` and `status: "error"`; action failures keep nonzero exit and stderr diagnostics.
