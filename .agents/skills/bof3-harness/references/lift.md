# lift

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

## asm-diff

compare one authored lift's assembly.

Owner: `harness.commands.lift` entry `main` kind `passthrough`.

Fields:
- forwarded arguments.

Request:

```json
{"argv":["lift","asm-diff","exe/logo@0xADDRESS"]}
```

## asm-compare

print aligned original and current assembly.

Owner: `harness.commands.lift` entry `main` kind `passthrough`.

Fields:
- forwarded arguments.

Request:

```json
{"argv":["lift","asm-compare","exe/logo@0xADDRESS"]}
```

## byte-match

compare one authored lift's bytes.

Owner: `harness.commands.lift` entry `main` kind `passthrough`.

Fields:
- forwarded arguments.

Request:

```json
{"argv":["lift","byte-match","exe/logo@0xADDRESS"]}
```

## m2c

emit a C seed for one function.

Owner: `harness.commands.lift` entry `main` kind `passthrough`.

Fields:
- forwarded arguments.

Request:

```json
{"argv":["lift","m2c","exe/logo@0xADDRESS","-o","candidate.c"]}
```

## m2ctx

emit the target context for one function.

Owner: `harness.commands.lift` entry `main` kind `passthrough`.

Fields:
- forwarded arguments.

Request:

```json
{"argv":["lift","m2ctx","exe/logo@0xADDRESS"]}
```

## promote

validate a canonical candidate.

Owner: `harness.commands.lift` entry `main` kind `passthrough`.

Fields:
- forwarded arguments.

Request:

```json
{"argv":["lift","promote","exe/logo@0xADDRESS"]}
```

## flag-search

rank known compiler flag profiles.

Owner: `harness.commands.flag_search` entry `main` kind `label`.

Fields:
- `function` (positional required) - TARGET@0xADDRESS; EMI targets may use BIN/FAMILY/ARCHIVE.EMI#INDEX@0xADDRESS
- `--catalog` -> `catalog` (Path)
- `--compiler` -> `compiler` (str) - catalog ID for a historical GCC variant
- `-o/--out` -> `out` (Path)

Request:

```json
{"argv":["lift","flag-search","exe/logo@0xADDRESS"]}
```

## permute

source-shape search.

Owner: `harness.commands.permute` entry `main` kind `label`.

Fields:
- `source` (positional optional) - TARGET@0xADDRESS (preferred) or an existing lift source path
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

Request:

```json
{"argv":["lift","permute","exe/logo@0xADDRESS"]}
```

## status

audit exact/partial/invalid lifts.

Owner: `harness.commands.decomp_status` entry `main` kind `label`.

Fields:
- `--json` -> `json` (flag default=False) - print JSON; complete unless --detail projects it
- `--detail` -> `detail` (str choices=minimal,normal,full) - output detail; defaults to normal text or full JSON
- `--no-cache` -> `no_cache` (flag default=False) - recompute every lift instead of reusing disposable audit summaries
- `--coverage-only` -> `coverage_only` (flag default=False) - report original coverage without builds or writes
- `-o/--out` -> `out` (Path) - write the complete JSON report
- `targets` (positional optional) - target IDs to check

Request:

```json
{"argv":["lift","status","exe/logo"]}
```

## companion-check

gate a lift through a declared EMI companion call.

Owner: `harness.commands.companion_check` entry `main` kind `label`.

Fields:
- `function` (positional required) - TARGET@0xADDRESS; EMI targets may use BIN/FAMILY/ARCHIVE.EMI#INDEX@0xADDRESS

Request:

```json
{"argv":["lift","companion-check","exe/logo@0xADDRESS"]}
```

## gate

run the combined per-selector native gates.

Owner: `harness.commands.gate` entry `main` kind `label`.

Fields:
- `selectors` (positional optional) - TARGET@0xADDRESS selectors; the legacy form appends the target id
- `--target` -> `target_id` (str) - target id; required for multiple selectors so target stages run once
- `--naming-check` -> `naming_check` (Path) - use every affected function record from this saved naming check, including discovered callers

Request:

```json
{"argv":["lift","gate","exe/logo@0xADDRESS"]}
```

## clone

generate a self-contained clone of a byte-identical duplicate lift.

Owner: `harness.commands.clone` entry `main` kind `label`.

Fields:
- `selector` (positional required) - clone selector TARGET@0xADDRESS
- `--from` -> `source` (str required) - representative lifted source or TARGET@0xADDRESS; grouped sources require the selector
- `--name` -> `name` (str) - clone function name (default func_<ADDR>)
- `--apply` -> `apply` (flag default=False) - write the wiring and keep it only on a gate PASS
- `--json` -> `json` (flag default=False)
- `-o/--output` -> `output` (str) - write the generated source here

Request:

```json
{"argv":["lift","clone","emi/bmagic/magic003/03@0xADDRESS","--from","src/bof3/battle/clearSharedWorkCells.c","--json"]}
```

## sweep

measure many clean-C candidate shapes in one call.

Owner: `harness.commands.sweep` entry `main` kind `label`.

Fields:
- `selector` (positional required) - TARGET@0xADDRESS
- `source` (positional required) - source file the variants replace
- `variants` (positional required) - candidate clean-C files
- `--keep-best` -> `keep_best` (flag default=False) - leave the best variant installed
- `--subprocess` -> `subprocess` (flag default=False) - force the legacy per-variant subprocess measurement route

Request:

```json
{"argv":["lift","sweep","exe/logo@0xADDRESS","SRC.c","v1.c","v2.c"]}
```

## next

select the next easiest lift candidate.

Owner: `harness.commands.next_lift` entry `main` kind `label`.

Fields:
- forwarded arguments.

Request:

```json
{"argv":["lift","next","emi/battle/battle/15"]}
```

## batch

select disjoint lift lanes with the data-head and SDK screens.

Owner: `harness.commands.lift_batch` entry `main` kind `label`.

Fields:
- forwarded arguments.

Request:

```json
{"argv":["lift","batch","--limit","10","--json"]}
```

## campaign

delta-based lift campaign bookkeeping.

Owner: `harness.commands.campaign` entry `main` kind `label`.

Fields:
- `action` (positional optional choices=add,sync default="sync")
- `items` (positional optional) - SELECTOR STATUS pairs for add

Request:

```json
{"argv":["lift","campaign","sync"]}
```
