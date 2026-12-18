# analysis query

query fresh indexed evidence.

Owner: `harness.commands.rev_query` entry `main` kind `label`.

## ActionInput

`harness.config.ActionInput` (Pydantic v2) accepts `argv: list[str]` command words, `json: bool = False`, and parser-defined extra fields.

Parser usage:
```text
usage: bin/harness analysis query [-h] [--root ROOT] [--example] [--json]
                                  [--allow-stale] [--limit LIMIT]
                                  {describe,symbols,xrefs,owners,calls,call-graph,symbol-tree,variables,types,type-uses,macros,macro-uses,metrics,quick-wins,hotspots,leafs,pareto,duplicates,analyzer-candidates,status,mission}
                                  ...
```
Parsed arguments:
- `-h/--help` -> `help` (flag) - show this help message and exit
- `--root` -> `root` (Path default=PosixPath('/mnt/PROJECTS/repos/rebof3-simple'))
- `--example` -> `example` (flag default=False) - print a minimal invocation
- `--json` -> `json` (flag default=False)
- `--allow-stale` -> `allow_stale` (flag default=False) - use the cached index without revalidating target snapshots (ranking only)
- `--limit` -> `limit` (nonnegative default=20) - maximum rows; 0 means all
Subcommands:
- `describe`: `-h/--help` -> `help` (flag); `function` (positional required)
- `symbols`: `-h/--help` -> `help` (flag); `pattern` (positional optional)
- `xrefs`: `-h/--help` -> `help` (flag); `function` (positional required)
- `owners`: `-h/--help` -> `help` (flag); `function` (positional required)
- `calls`: `-h/--help` -> `help` (flag); `function` (positional required)
- `call-graph`: `-h/--help` -> `help` (flag); `function` (positional required); `--context` -> `context` (str)
- `symbol-tree`: `-h/--help` -> `help` (flag); `function` (positional required)
- `variables`: `-h/--help` -> `help` (flag); `pattern` (positional optional)
- `types`: `-h/--help` -> `help` (flag); `pattern` (positional optional); `--target` -> `target` (str); `--untyped` -> `untyped` (flag default=False); `--detail` -> `detail` (str choices=minimal,normal,full)
- `type-uses`: `-h/--help` -> `help` (flag); `pattern` (positional optional); `--target` -> `target` (str); `--detail` -> `detail` (str choices=minimal,normal,full)
- `macros`: `-h/--help` -> `help` (flag); `pattern` (positional optional); `--target` -> `target` (str); `--classification` -> `classification` (str)
- `macro-uses`: `-h/--help` -> `help` (flag); `pattern` (positional optional); `--target` -> `target` (str)
- `metrics`: `-h/--help` -> `help` (flag); `--json` -> `json` (flag); `--limit` -> `limit` (nonnegative); `--detail` -> `detail` (str choices=minimal,normal,full); `--target` -> `target` (str); `--exclusions` -> `exclusions` (flag default=False); `--unlifted` -> `unlifted` (flag default=False); `--include-trivial` -> `include_trivial` (flag default=False); `function` (positional optional)
- `quick-wins`: `-h/--help` -> `help` (flag); `--json` -> `json` (flag); `--limit` -> `limit` (nonnegative); `--detail` -> `detail` (str choices=minimal,normal,full); `--target` -> `target` (str); `--exclusions` -> `exclusions` (flag default=False); `--unlifted` -> `unlifted` (flag default=False); `--include-trivial` -> `include_trivial` (flag default=False)
- `hotspots`: `-h/--help` -> `help` (flag); `--json` -> `json` (flag); `--limit` -> `limit` (nonnegative); `--detail` -> `detail` (str choices=minimal,normal,full); `--target` -> `target` (str); `--exclusions` -> `exclusions` (flag default=False); `--unlifted` -> `unlifted` (flag default=False); `--include-trivial` -> `include_trivial` (flag default=False)
- `leafs`: `-h/--help` -> `help` (flag); `--json` -> `json` (flag); `--limit` -> `limit` (nonnegative); `--detail` -> `detail` (str choices=minimal,normal,full); `--target` -> `target` (str); `--exclusions` -> `exclusions` (flag default=False); `--unlifted` -> `unlifted` (flag default=False); `--include-trivial` -> `include_trivial` (flag default=False)
- `pareto`: `-h/--help` -> `help` (flag); `--json` -> `json` (flag); `--limit` -> `limit` (nonnegative); `--detail` -> `detail` (str choices=minimal,normal,full); `--target` -> `target` (str); `--exclusions` -> `exclusions` (flag default=False); `--unlifted` -> `unlifted` (flag default=False); `--include-trivial` -> `include_trivial` (flag default=False)
- `duplicates`: `-h/--help` -> `help` (flag); `--json` -> `json` (flag); `--limit` -> `limit` (nonnegative); `--detail` -> `detail` (str choices=minimal,normal,full); `--target` -> `target` (str); `--unlifted` -> `unlifted` (flag default=False); `--include-trivial` -> `include_trivial` (flag default=False); `function` (positional optional)
- `analyzer-candidates`: `-h/--help` -> `help` (flag); `--json` -> `json` (flag); `--limit` -> `limit` (nonnegative); `--detail` -> `detail` (str choices=minimal,normal,full); `--target` -> `target` (str); `--unlifted` -> `unlifted` (flag default=False); `--include-trivial` -> `include_trivial` (flag default=False); `function` (positional optional)
- `status`: `-h/--help` -> `help` (flag)
- `mission`: `-h/--help` -> `help` (flag); `function` (positional required); `--json` -> `json` (flag)

Request example:

```json
{"argv":["analysis","query","symbols","func_"]}
```

## ActionOutput

Frozen Pydantic v2 `harness.config.ActionOutput` envelope:

- `exit_code: int | None = 0`; `status: str = "ok"` (`error` on nonzero exit).
- `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

Invocation runs this owner handler; command output is captured on stdout/stderr, `result` is null in the JSON pipe envelope.
Invalid input or parser refusal returns `exit_code: 2` with `status: "error"` and diagnostics on stderr/stdout.
