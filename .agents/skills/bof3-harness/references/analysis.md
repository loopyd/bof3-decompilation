# analysis

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

## index

rebuild or recover the fresh cross-target query cache.

Owner: `harness.commands.index` entry `main` kind `label`.

Fields:

Request:

```json
[{"analysis index":{"json":"true"}}]
```

## query

query fresh indexed evidence.

Owner: `harness.commands.rev_query` entry `main` kind `label`.

Fields:
- `json` (flag)
- `allow_stale` (flag)
- `limit` (nonnegative, default=20)
- `command` (str, required, choices=describe,symbols,xrefs,owners,calls,call-graph,symbol-tree,variables,types,type-uses,macros,macro-uses,metrics,quick-wins,hotspots,leafs,pareto,duplicates,analyzer-candidates,status,mission)
Subcommands:
- `describe`:
  - `function` (str, required)
- `symbols`:
  - `pattern` (str)
- `xrefs`:
  - `function` (str, required)
- `owners`:
  - `function` (str, required)
- `calls`:
  - `function` (str, required)
- `call-graph`:
  - `function` (str, required)
  - `context` (str)
- `symbol-tree`:
  - `function` (str, required)
- `variables`:
  - `pattern` (str)
- `types`:
  - `pattern` (str)
  - `target` (str)
  - `untyped` (flag)
  - `detail` (str, choices=minimal,normal,full)
- `type-uses`:
  - `pattern` (str)
  - `target` (str)
  - `detail` (str, choices=minimal,normal,full)
- `macros`:
  - `pattern` (str)
  - `target` (str)
  - `classification` (str)
- `macro-uses`:
  - `pattern` (str)
  - `target` (str)
- `metrics`:
  - `json` (flag)
  - `limit` (nonnegative)
  - `detail` (str, choices=minimal,normal,full)
  - `target` (str)
  - `exclusions` (flag)
  - `unlifted` (flag)
  - `include_trivial` (flag)
  - `function` (str)
- `quick-wins`:
  - `json` (flag)
  - `limit` (nonnegative)
  - `detail` (str, choices=minimal,normal,full)
  - `target` (str)
  - `exclusions` (flag)
  - `unlifted` (flag)
  - `include_trivial` (flag)
- `hotspots`:
  - `json` (flag)
  - `limit` (nonnegative)
  - `detail` (str, choices=minimal,normal,full)
  - `target` (str)
  - `exclusions` (flag)
  - `unlifted` (flag)
  - `include_trivial` (flag)
- `leafs`:
  - `json` (flag)
  - `limit` (nonnegative)
  - `detail` (str, choices=minimal,normal,full)
  - `target` (str)
  - `exclusions` (flag)
  - `unlifted` (flag)
  - `include_trivial` (flag)
- `pareto`:
  - `json` (flag)
  - `limit` (nonnegative)
  - `detail` (str, choices=minimal,normal,full)
  - `target` (str)
  - `exclusions` (flag)
  - `unlifted` (flag)
  - `include_trivial` (flag)
- `duplicates`:
  - `json` (flag)
  - `limit` (nonnegative)
  - `detail` (str, choices=minimal,normal,full)
  - `target` (str)
  - `unlifted` (flag)
  - `include_trivial` (flag)
  - `function` (str)
- `analyzer-candidates`:
  - `json` (flag)
  - `limit` (nonnegative)
  - `detail` (str, choices=minimal,normal,full)
  - `target` (str)
  - `unlifted` (flag)
  - `include_trivial` (flag)
  - `function` (str)
- `status`:
  - no fields
- `mission`:
  - `function` (str, required)
  - `json` (flag)

Request:

```json
[{"analysis query":{"command":"describe","function":"exe/logo@0xADDRESS"}}]
```

## readiness

bounded aggregate readiness over fresh evidence.

Owner: `harness.commands.analysis_readiness` entry `main` kind `label`.

Fields:
- `target` (str)
- `detail` (str, choices=summary,full, default='summary')

Request:

```json
[{"analysis readiness":{"target":"exe/logo"}}]
```

## boundary

research function/global conflicts without the reverse index.

Owner: `harness.commands.boundary` entry `main` kind `label`.

Fields:
- `selectors` (str)
- `probe_textbin` (flag)
- `json` (flag)
- `output` (str)

Request:

```json
[{"analysis boundary":{"selectors":"value"}}]
```

## scan

scan an image for structured data.

Owner: `harness.commands.data_scan` entry `main` kind `label`.

Fields:
- `targets` (str)
- `json` (flag)
- `all` (flag)

Request:

```json
[{"analysis scan":{"targets":"value"}}]
```

## data-labels

flag asm subsegments whose bytes are decisively data.

Owner: `harness.analysis.datalabels` entry `main` kind `label`.

Fields:
- `targets` (str)
- `json` (flag)
- `check` (flag)

Request:

```json
[{"analysis data-labels":{"targets":"value"}}]
```

## data-candidates

rank unlifted asm ranges that look like data, not functions.

Owner: `harness.analysis.datacandidates` entry `main` kind `label`.

Fields:
- `targets` (str)
- `json` (flag)
- `limit` (int, default=200)

Request:

```json
[{"analysis data-candidates":{"targets":"value"}}]
```

## carve

probe a bin->asm carve in isolation (evidence only).

Owner: `harness.analysis.carve` entry `main` kind `label`.

Fields:
- `selector` (str, required)
- `range` (str, required)
- `name` (str)
- `json` (flag)
- `output` (str)

Request:

```json
[{"analysis carve":{"selector":"exe/logo@0xADDRESS","range":"value"}}]
```

## scratchpad

manage decomp.me scratchpad artifacts.

Owner: `harness.commands.scratchpad` entry `main` kind `label`.

Fields:
- `command` (str, required, choices=share,preview)
Subcommands:
- `share`:
  - `function` (str, required)
  - `compiler` (str, default='gcc-2.7.2-psx')
- `preview`:
  - `function` (str, required)
  - `compiler` (str, default='gcc-2.7.2-psx')

Request:

```json
[{"analysis scratchpad":{"command":"share","function":"exe/logo@0xADDRESS"}}]
```

## rz-project

isolated Rizin analyze/status/open.

Owner: `harness.commands.rz_project` entry `main` kind `label`.

Fields:
- `command` (str, required, choices=open,status,analyze,query)
Subcommands:
- `open`:
  - `target` (str, required)
- `status`:
  - `target` (str, required)
  - `json` (flag)
- `analyze`:
  - `target` (str, required)
- `query`:
  - `target` (str, required)
  - `execute` (str, required)

Request:

```json
[{"analysis rz-project":{"command":"open","target":"exe/logo"}}]
```

## rizin

run the pinned local Rizin analyzer.

Owner: `harness.commands.tool` entry `main` kind `fixed` name `rizin`.

Fields:
- `name` (str, required, choices=maspsx,rizin,spimdisasm)
- `arguments` (str, required)

Request:

```json
[{"analysis rizin":{"name":"maspsx","arguments":"value"}}]
```

## spimdisasm

run the pinned spimdisasm disassembler.

Owner: `harness.commands.tool` entry `main` kind `fixed` name `spimdisasm`.

Fields:
- `name` (str, required, choices=maspsx,rizin,spimdisasm)
- `arguments` (str, required)

Request:

```json
[{"analysis spimdisasm":{"name":"maspsx","arguments":"value"}}]
```

## machinecode

derive bounded MIPS-I leaf schedules from function bytes.

Owner: `harness.commands.analysis_machinecode` entry `main` kind `label`.

Fields:
- `source` (Path, required)
- `address` (_integer, required)
- `offset` (_integer, default=0)
- `length` (_integer)
- `member` (str)
- `kind` (str, choices=zero-return,empty-return,byte-comparison,all, default='all')
- `json` (flag)

Request:

```json
[{"analysis machinecode":{"source":"exe/logo","address":"value"}}]
```
