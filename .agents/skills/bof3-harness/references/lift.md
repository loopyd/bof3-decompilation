# lift

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

## asm-diff

compare one authored lift's assembly.

Owner: `harness.commands.lift` entry `main` kind `passthrough`.

Fields:
- `selectors` (list[str])
- `passes` (flag)
- `limit` (int, default=64)
- `offset` (int, default=0)
- `function` (str)
- `json` (flag)
- `image_evidence` (flag)
- `context` (int)
- `detail` (str, choices=minimal,normal,full)

Request:

```json
[{"lift asm-diff":{"selectors":["exe/logo@0x801CE758"]}}]
```

## asm-compare

print aligned original and current assembly.

Owner: `harness.commands.lift` entry `main` kind `passthrough`.

Fields:
- `selectors` (list[str])
- `passes` (flag)
- `limit` (int, default=64)
- `offset` (int, default=0)
- `json` (flag)
- `function` (str)
- `context` (int)

Request:

```json
[{"lift asm-compare":{"selectors":["exe/logo@0x801CE758"]}}]
```

## byte-match

compare one authored lift's bytes.

Owner: `harness.commands.lift` entry `main` kind `passthrough`.

Fields:
- `function` (str)
- `json` (flag)
- `image_evidence` (flag)

Request:

```json
[{"lift byte-match":{"function":"exe/logo@0x801CE758"}}]
```

## m2c

emit a C seed for one function.

Owner: `harness.commands.lift` entry `main` kind `passthrough`.

Fields:
- `function` (str)
- `void` (flag)
- `out` (str)
- `context` (list[str], default=[])

Request:

```json
[{"lift m2c":{"function":"exe/logo@0x801CE758"}}]
```

## m2ctx

emit the target context for one function.

Owner: `harness.commands.lift` entry `main` kind `passthrough`.

Fields:
- `function` (str)
- `out` (str)
- `json` (flag)

Request:

```json
[{"lift m2ctx":{"function":"exe/logo@0x801CE758"}}]
```

## promote

validate a canonical candidate.

Owner: `harness.commands.lift` entry `main` kind `passthrough`.

Fields:
- `function` (str)
- `candidate` (str)
- `json` (flag)
- `detail` (str, choices=minimal,normal,full)

Request:

```json
[{"lift promote":{"function":"exe/logo@0x801CE758","candidate":"src/bof3/boot/noopHandler.c"}}]
```

## flag-search

rank known compiler flag profiles.

Owner: `harness.commands.flag_search` entry `main` kind `label`.

Fields:
- `function` (str, required)
- `catalog` (Path)
- `compiler` (str)
- `out` (Path)

Request:

```json
[{"lift flag-search":{"function":"exe/logo@0x801CE758"}}]
```

## permute

source-shape search.

Owner: `harness.commands.permute` entry `main` kind `label`.

Fields:
- `source` (Path)
- `function` (str)
- `directory` (Path)
- `prepare_only` (flag)
- `prepared` (flag)
- `show_errors` (flag)
- `show_timings` (flag)
- `print_diffs` (flag)
- `abort_exceptions` (flag)
- `better_only` (flag)
- `best_only` (flag)
- `best_only` (flag)
- `stop_on_zero` (flag)
- `stop_on_zero` (flag)
- `quiet` (flag)
- `quiet` (flag)
- `stack_diffs` (flag)
- `no_context_output` (flag)
- `no_ignore_branch_targets` (flag)
- `algorithm` (str, choices=difflib,levenshtein)
- `keep_prob` (str)
- `only_if_below` (int)
- `speed` (int)
- `seed` (str)
- `jobs` (int)
- `debug` (flag)

Request:

```json
[{"lift permute":{"source":"exe/logo@0x801CE758"}}]
```

## status

audit exact/partial/invalid lifts.

Owner: `harness.commands.decomp_status` entry `main` kind `label`.

Fields:
- `json` (flag)
- `detail` (str, choices=minimal,normal,full)
- `state` (str, choices=exact,partial,invalid)
- `limit` (int)
- `cursor` (str)
- `no_cache` (flag)
- `coverage_only` (flag)
- `out` (Path)
- `targets` (list[str])

Request:

```json
[{"lift status":{"targets":["exe/logo"],"json":true}}]
```

## companion-check

gate a lift through a declared EMI companion call.

Owner: `harness.commands.companion_check` entry `main` kind `label`.

Fields:
- `function` (str, required)

Request:

```json
[{"lift companion-check":{"function":"exe/logo@0x801CE758"}}]
```

## gate

run the combined per-selector native gates.

Owner: `harness.commands.gate` entry `main` kind `label`.

Fields:
- `selectors` (list[str])
- `target_id` (str)
- `naming_check` (Path)
- `json` (flag)
- `generation_only` (flag)
- `generation` (flag)

Request:

```json
[{"lift gate":{"target_id":"exe/logo","selectors":["exe/logo@0x801CE758"]}}]
```

## clone

generate a self-contained clone of a byte-identical duplicate lift.

Owner: `harness.commands.clone` entry `main` kind `label`.

Fields:
- `selector` (str, required)
- `source` (str, required)
- `name` (str)
- `apply` (flag)
- `json` (flag)
- `output` (str)

Request:

```json
[{"lift clone":{"selector":"exe/logo@0x801CE758","source":"exe/logo@0x801CE758"}}]
```

## sweep

measure many clean-C candidate shapes in one call.

Owner: `harness.commands.sweep` entry `main` kind `label`.

Fields:
- `selector` (str, required)
- `source` (Path, required)
- `variants` (list[str], required)
- `baseline_sha256` (str)
- `batch_id` (str)
- `probe_deadline` (int)
- `keep_best` (flag)
- `subprocess` (flag)

Request:

```json
[{"lift sweep":{"selector":"exe/logo@0x801CE758","source":"src/bof3/boot/noopHandler.c","variants":["out/candidate.c"]}}]
```

## next

select the next easiest lift candidate.

Owner: `harness.commands.next_lift` entry `main` kind `label`.

Fields:
- `target` (str, required)
- `limit` (int, default=12)
- `json` (flag)

Request:

```json
[{"lift next":{"target":"exe/logo"}}]
```

## batch

select disjoint lift lanes with the data-head and SDK screens.

Owner: `harness.commands.lift_batch` entry `main` kind `label`.

Fields:
- `limit` (int, default=10)
- `pool` (int, default=400)
- `exclude` (list[str], default=[])
- `json` (flag)

Request:

```json
[{"lift batch":{"limit":1}}]
```

## campaign

delta-based lift campaign bookkeeping.

Owner: `harness.commands.campaign` entry `main` kind `label`.

Fields:
- `action` (str, choices=add,sync, default='sync')
- `items` (list[str])

Request:

```json
[{"lift campaign":{"action":"sync"}}]
```
