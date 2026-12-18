# lift permute

source-shape search.

Owner: `harness.commands.permute` entry `main` kind `label`.

## ActionInput

`harness.config.ActionInput` (Pydantic v2) accepts `argv: list[str]` command words, `json: bool = False`, and parser-defined extra fields.

Parser usage:
```text
usage: bin/harness lift permute [-h] [--root ROOT] [--example]
                                [--prepare-only] [--prepared] [--show-errors]
                                [--show-timings] [--print-diffs]
                                [--abort-exceptions] [--better-only]
                                [--best-only] [--all-improvements]
                                [--stop-on-zero] [--no-stop-on-zero] [--quiet]
                                [--verbose] [--stack-diffs]
                                [--no-context-output]
                                [--no-ignore-branch-targets]
                                [--algorithm {difflib,levenshtein}]
                                [--keep-prob KEEP_PROB]
                                [--only-if-below ONLY_IF_BELOW]
                                [--speed [SPEED]] [--seed SEED] [-j JOBS]
                                [--debug]
                                [source] [function] [directory]
```
Parsed arguments:
- `-h/--help` -> `help` (flag) - show this help message and exit
- `--root` -> `root` (Path default=PosixPath('/mnt/PROJECTS/repos/rebof3-simple'))
- `source` (positional optional) - TARGET@0xADDRESS (preferred) or an existing lift source path
- `--example` -> `example` (flag default=False) - print a minimal invocation
- `function` (positional optional) - function name; defaults to the compiled map symbol
- `directory` (positional optional) - existing permuter directory; defaults under out/permuter/
- `--prepare-only` -> `prepare_only` (flag default=False)
- `--prepared` -> `prepared` (flag default=False) - run the existing workspace without regenerating base.c or target.o
- `--show-errors` -> `show_errors` (flag default=False)
- `--show-timings` -> `show_timings` (flag default=False)
- `--print-diffs` -> `print_diffs` (flag default=False)
- `--abort-exceptions` -> `abort_exceptions` (flag default=False)
- `--better-only` -> `better_only` (flag default=False)
- `--best-only` -> `best_only` (flag default=True)
- `--all-improvements` -> `best_only` (flag default=True) - report every candidate no worse than the base
- `--stop-on-zero` -> `stop_on_zero` (flag default=True) - stop as soon as a perfect (score 0) match is found (default)
- `--no-stop-on-zero` -> `stop_on_zero` (flag default=True) - keep running after a perfect match is found
- `--quiet` -> `quiet` (flag default=False) - hide iteration progress
- `--verbose` -> `quiet` (flag default=False) - show decomp-permuter iteration progress
- `--stack-diffs` -> `stack_diffs` (flag default=False)
- `--no-context-output` -> `no_context_output` (flag default=False)
- `--no-ignore-branch-targets` -> `no_ignore_branch_targets` (flag default=False)
- `--algorithm` -> `algorithm` (str choices=difflib,levenshtein)
- `--keep-prob` -> `keep_prob` (str)
- `--only-if-below` -> `only_if_below` (int)
- `--speed` -> `speed` (int)
- `--seed` -> `seed` (str)
- `-j/--jobs` -> `jobs` (int)
- `--debug` -> `debug` (flag default=False)

Request example:

```json
{"argv":["lift","permute","exe/logo@0xADDRESS"]}
```

## ActionOutput

Frozen Pydantic v2 `harness.config.ActionOutput` envelope:

- `exit_code: int | None = 0`; `status: str = "ok"` (`error` on nonzero exit).
- `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.

Invocation runs this owner handler; command output is captured on stdout/stderr, `result` is null in the JSON pipe envelope.
Invalid input or parser refusal returns `exit_code: 2` with `status: "error"` and diagnostics on stderr/stdout.
