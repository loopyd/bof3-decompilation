# lift

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

## asm-diff

compare one authored lift's assembly.

Owner: `harness.commands.lift` entry `main` kind `passthrough`.

Fields:
- `function`
- `json`
- `image_evidence`
- `detail`

Request:

```json
[{"lift asm-diff":{"function":"exe/logo@0xADDRESS"}}]
```

## asm-compare

print aligned original and current assembly.

Owner: `harness.commands.lift` entry `main` kind `passthrough`.

Fields:
- `function`
- `context`

Request:

```json
[{"lift asm-compare":{"function":"exe/logo@0xADDRESS"}}]
```

## byte-match

compare one authored lift's bytes.

Owner: `harness.commands.lift` entry `main` kind `passthrough`.

Fields:
- `function`
- `json`
- `image_evidence`

Request:

```json
[{"lift byte-match":{"function":"exe/logo@0xADDRESS"}}]
```

## m2c

emit a C seed for one function.

Owner: `harness.commands.lift` entry `main` kind `passthrough`.

Fields:
- `function`
- `void`
- `out`
- `context`

Request:

```json
[{"lift m2c":{"function":"exe/logo@0xADDRESS"}}]
```

## m2ctx

emit the target context for one function.

Owner: `harness.commands.lift` entry `main` kind `passthrough`.

Fields:
- `function`
- `out`
- `json`

Request:

```json
[{"lift m2ctx":{"function":"exe/logo@0xADDRESS"}}]
```

## promote

validate a canonical candidate.

Owner: `harness.commands.lift` entry `main` kind `passthrough`.

Fields:
- `function`
- `candidate`
- `json`
- `detail`

Request:

```json
[{"lift promote":{"function":"exe/logo@0xADDRESS"}}]
```

## flag-search

rank known compiler flag profiles.

Owner: `harness.commands.flag_search` entry `main` kind `label`.

Fields:
- `function`
- `catalog`
- `compiler`
- `out`

Request:

```json
[{"lift flag-search":{"function":"exe/logo@0xADDRESS"}}]
```

## permute

source-shape search.

Owner: `harness.commands.permute` entry `main` kind `label`.

Fields:
- `source`
- `function`
- `directory`
- `prepare_only`
- `prepared`
- `show_errors`
- `show_timings`
- `print_diffs`
- `abort_exceptions`
- `better_only`
- `best_only`
- `best_only`
- `stop_on_zero`
- `stop_on_zero`
- `quiet`
- `quiet`
- `stack_diffs`
- `no_context_output`
- `no_ignore_branch_targets`
- `algorithm`
- `keep_prob`
- `only_if_below`
- `speed`
- `seed`
- `jobs`
- `debug`

Request:

```json
[{"lift permute":{"source":"exe/logo"}}]
```

## status

audit exact/partial/invalid lifts.

Owner: `harness.commands.decomp_status` entry `main` kind `label`.

Fields:
- `json`
- `detail`
- `no_cache`
- `coverage_only`
- `out`
- `targets`

Request:

```json
[{"lift status":{"json":"true"}}]
```

## companion-check

gate a lift through a declared EMI companion call.

Owner: `harness.commands.companion_check` entry `main` kind `label`.

Fields:
- `function`

Request:

```json
[{"lift companion-check":{"function":"exe/logo@0xADDRESS"}}]
```

## gate

run the combined per-selector native gates.

Owner: `harness.commands.gate` entry `main` kind `label`.

Fields:
- `selectors`
- `target_id`
- `naming_check`

Request:

```json
[{"lift gate":{"selectors":"value"}}]
```

## clone

generate a self-contained clone of a byte-identical duplicate lift.

Owner: `harness.commands.clone` entry `main` kind `label`.

Fields:
- `selector`
- `source`
- `name`
- `apply`
- `json`
- `output`

Request:

```json
[{"lift clone":{"selector":"exe/logo@0xADDRESS","source":"exe/logo"}}]
```

## sweep

measure many clean-C candidate shapes in one call.

Owner: `harness.commands.sweep` entry `main` kind `label`.

Fields:
- `selector`
- `source`
- `variants`
- `keep_best`
- `subprocess`

Request:

```json
[{"lift sweep":{"selector":"exe/logo@0xADDRESS","source":"exe/logo","variants":"value"}}]
```

## next

select the next easiest lift candidate.

Owner: `harness.commands.next_lift` entry `main` kind `label`.

Fields:
- `target`
- `limit`
- `json`

Request:

```json
[{"lift next":{"target":"exe/logo"}}]
```

## batch

select disjoint lift lanes with the data-head and SDK screens.

Owner: `harness.commands.lift_batch` entry `main` kind `label`.

Fields:
- `limit`
- `pool`
- `exclude`
- `json`

Request:

```json
[{"lift batch":{"limit":"1"}}]
```

## campaign

delta-based lift campaign bookkeeping.

Owner: `harness.commands.campaign` entry `main` kind `label`.

Fields:
- `action`
- `items`

Request:

```json
[{"lift campaign":{"action":"add"}}]
```
