# analysis

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

## index

rebuild or recover the fresh cross-target query cache.

Owner: `harness.commands.index` entry `main` kind `label`.

Fields:

Request:

```json
[{"analysis index":{}}]
```

## query

query fresh indexed evidence.

Owner: `harness.commands.rev_query` entry `main` kind `label`.

Fields:
- `json`
- `allow_stale`
- `limit`
- `function`
- `pattern`
- `context`
- `target`
- `untyped`
- `detail`
- `classification`
- `exclusions`
- `unlifted`
- `include_trivial`

Request:

```json
[{"analysis query":{"json":"true"}}]
```

## readiness

bounded aggregate readiness over fresh evidence.

Owner: `harness.commands.analysis_readiness` entry `main` kind `label`.

Fields:
- `target`
- `detail`

Request:

```json
[{"analysis readiness":{"target":"exe/logo"}}]
```

## boundary

research function/global conflicts without the reverse index.

Owner: `harness.commands.boundary` entry `main` kind `label`.

Fields:
- `selectors`
- `probe_textbin`
- `json`
- `output`

Request:

```json
[{"analysis boundary":{"selectors":"value"}}]
```

## scan

scan an image for structured data.

Owner: `harness.commands.data_scan` entry `main` kind `label`.

Fields:
- `targets`
- `json`
- `all`

Request:

```json
[{"analysis scan":{"targets":"value"}}]
```

## data-labels

flag asm subsegments whose bytes are decisively data.

Owner: `harness.analysis.datalabels` entry `main` kind `label`.

Fields:
- `targets`
- `json`
- `check`

Request:

```json
[{"analysis data-labels":{"targets":"value"}}]
```

## data-candidates

rank unlifted asm ranges that look like data, not functions.

Owner: `harness.analysis.datacandidates` entry `main` kind `label`.

Fields:
- `targets`
- `json`
- `limit`

Request:

```json
[{"analysis data-candidates":{"targets":"value"}}]
```

## carve

probe a bin->asm carve in isolation (evidence only).

Owner: `harness.analysis.carve` entry `main` kind `label`.

Fields:
- `selector`
- `range`
- `name`
- `json`
- `output`

Request:

```json
[{"analysis carve":{"selector":"exe/logo@0xADDRESS","range":"value"}}]
```

## scratchpad

manage decomp.me scratchpad artifacts.

Owner: `harness.commands.scratchpad` entry `main` kind `label`.

Fields:
- `function`
- `compiler`

Request:

```json
[{"analysis scratchpad":{}}]
```

## rz-project

isolated Rizin analyze/status/open.

Owner: `harness.commands.rz_project` entry `main` kind `label`.

Fields:
- `target`
- `json`
- `execute`

Request:

```json
[{"analysis rz-project":{}}]
```

## rizin

run the pinned local Rizin analyzer.

Owner: `harness.commands.tool` entry `main` kind `fixed` name `rizin`.

Fields:
- `name`
- `arguments`

Request:

```json
[{"analysis rizin":{"name":"maspsx","arguments":"value"}}]
```

## spimdisasm

run the pinned spimdisasm disassembler.

Owner: `harness.commands.tool` entry `main` kind `fixed` name `spimdisasm`.

Fields:
- `name`
- `arguments`

Request:

```json
[{"analysis spimdisasm":{"name":"maspsx","arguments":"value"}}]
```

## machinecode

derive bounded MIPS-I leaf schedules from function bytes.

Owner: `harness.commands.analysis_machinecode` entry `main` kind `label`.

Fields:
- `source`
- `address`
- `offset`
- `length`
- `member`
- `kind`
- `json`

Request:

```json
[{"analysis machinecode":{"source":"exe/logo","address":"value"}}]
```
