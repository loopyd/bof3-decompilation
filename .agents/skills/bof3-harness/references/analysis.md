# analysis

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

## index

rebuild or recover the fresh cross-target query cache.

Owner: `harness.commands.index` entry `main` kind `label`.

Usage:
```text
usage: bin/harness analysis index [-h] [--root ROOT]
```
Fields:

Request:

```json
{"argv":["analysis","index"]}
```

## query

query fresh indexed evidence.

Owner: `harness.commands.rev_query` entry `main` kind `label`.

Usage:
```text
usage: bin/harness analysis query [-h] [--root ROOT] [--example] [--json]
                                  [--allow-stale] [--limit LIMIT]
                                  {describe,symbols,xrefs,owners,calls,call-graph,symbol-tree,variables,types,type-uses,macros,macro-uses,metrics,quick-wins,hotspots,leafs,pareto,duplicates,analyzer-candidates,status,mission}
                                  ...
```
Fields:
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

Request:

```json
{"argv":["analysis","query","symbols","func_"]}
```

## readiness

bounded aggregate readiness over fresh evidence.

Owner: `harness.commands.analysis_readiness` entry `main` kind `label`.

Usage:
```text
usage: bin/harness analysis readiness [-h] [--root ROOT]
                                      [--detail {summary,full}]
                                      [target]
```
Fields:
- `target` (positional optional)
- `--detail` -> `detail` (str choices=summary,full default="summary")

Request:

```json
{"argv":["analysis","readiness"]}
```

## boundary

research function/global conflicts without the reverse index.

Owner: `harness.commands.boundary` entry `main` kind `label`.

Usage:
```text
usage: bin/harness analysis boundary [-h] [--root ROOT] [--probe-textbin]
                                     [--json] [-o OUTPUT] [--example]
                                     [selectors ...]
```
Fields:
- `selectors` (positional optional) - TARGET conflicts or TARGET@0xADDRESS evidence; default: all targets
- `--probe-textbin` -> `probe_textbin` (flag default=False) - run isolated before/after Splat splits; never apply
- `--json` -> `json` (flag default=False)
- `-o/--output` -> `output` (str) - new report under out/ (no overwrite)

Request:

```json
{"argv":["analysis","boundary","emi/etc/commu00/00","--json"]}
```

## scan

scan an image for structured data.

Owner: `harness.commands.data_scan` entry `main` kind `label`.

Usage:
```text
usage: bin/harness analysis scan [-h] [--root ROOT] [--json] [--all]
                                 [targets ...]
```
Fields:
- `targets` (positional optional)
- `--json` -> `json` (flag default=False)
- `--all` -> `all` (flag default=False) - include unlifted functions

Request:

```json
{"argv":["analysis","scan","--all"]}
```

## data-labels

flag asm subsegments whose bytes are decisively data.

Owner: `harness.analysis.datalabels` entry `main` kind `label`.

Usage:
```text
usage: bin/harness analysis data-labels [-h] [--root ROOT] [--example]
                                        [--json] [--check]
                                        [targets ...]
```
Fields:
- `targets` (positional optional) - target ids; default is every target
- `--json` -> `json` (flag default=False)
- `--check` -> `check` (flag default=False) - exit 1 when any decisive finding remains, for use as a gate

Request:

```json
{"argv":["analysis","data-labels","emi/world00/area030/04","--check"]}
```

## data-candidates

rank unlifted asm ranges that look like data, not functions.

Owner: `harness.analysis.datacandidates` entry `main` kind `label`.

Usage:
```text
usage: bin/harness analysis data-candidates [-h] [--json] [--limit LIMIT]
                                            [--root ROOT] [--example]
                                            [targets ...]
```
Fields:
- `targets` (positional optional) - target ids (default: all)
- `--json` -> `json` (flag default=False)
- `--limit` -> `limit` (int default=200)

Request:

```json
{"argv":["analysis","data-candidates","emi/etc/shop/00","--json"]}
```

## carve

probe a bin->asm carve in isolation (evidence only).

Owner: `harness.analysis.carve` entry `main` kind `label`.

Usage:
```text
usage: bin/harness analysis carve [-h] [--name NAME] [--json] [-o OUTPUT]
                                  [--root ROOT] [--example]
                                  selector range
```
Fields:
- `selector` (positional required) - TARGET@0xADDRESS (target-qualified)
- `range` (positional required) - START:END file offsets of the carve
- `--name` -> `name` (str) - C identifier for the carved asm range
- `--json` -> `json` (flag default=False)
- `-o/--output` -> `output` (str) - new out/**/*.json report

Request:

```json
{"argv":["analysis","carve","emi/etc/shop/00@0xADDRESS","0x2C28:0x2D78","--json"]}
```

## scratchpad

manage decomp.me scratchpad artifacts.

Owner: `harness.commands.scratchpad` entry `main` kind `label`.

Usage:
```text
usage: bin/harness analysis scratchpad [-h] {share,preview} ...
```
Fields:
Subcommands:
- `share`: `-h/--help` -> `help` (flag); `function` (positional required); `--compiler` -> `compiler` (str default="gcc-2.7.2-psx")
- `preview`: `-h/--help` -> `help` (flag); `function` (positional required); `--compiler` -> `compiler` (str default="gcc-2.7.2-psx")

Request:

```json
{"argv":["analysis","scratchpad","--help"]}
```

## rz-project

isolated Rizin analyze/status/open.

Owner: `harness.commands.rz_project` entry `main` kind `label`.

Usage:
```text
usage: bin/harness analysis rz-project [-h] [--root ROOT] [--example]
                                       {open,status,analyze,query} ...
```
Fields:
Subcommands:
- `open`: `-h/--help` -> `help` (flag); `target` (positional required)
- `status`: `-h/--help` -> `help` (flag); `target` (positional required); `--json` -> `json` (flag default=False)
- `analyze`: `-h/--help` -> `help` (flag); `target` (positional required)
- `query`: `-h/--help` -> `help` (flag); `target` (positional required); `-c/--execute` -> `execute` (str required)

Request:

```json
{"argv":["analysis","rz-project","analyze","exe/logo"]}
```

## rizin

run the pinned local Rizin analyzer.

Owner: `harness.commands.tool` entry `main` kind `fixed` name `rizin`.

Usage:
```text
usage: bin/harness analysis [-h] [--root ROOT] {maspsx,rizin,spimdisasm} ...
```
Fields:
- `name` (positional required choices=maspsx,rizin,spimdisasm)
- `arguments` (positional required)
Fixed node argument: `rizin`.

Request:

```json
{"argv":["analysis","rizin","-c","axt @ 0xADDRESS"]}
```

## spimdisasm

run the pinned spimdisasm disassembler.

Owner: `harness.commands.tool` entry `main` kind `fixed` name `spimdisasm`.

Usage:
```text
usage: bin/harness analysis [-h] [--root ROOT] {maspsx,rizin,spimdisasm} ...
```
Fields:
- `name` (positional required choices=maspsx,rizin,spimdisasm)
- `arguments` (positional required)
Fixed node argument: `spimdisasm`.

Request:

```json
{"argv":["analysis","spimdisasm","--help"]}
```

## machinecode

derive bounded MIPS-I leaf schedules from function bytes.

Owner: `harness.commands.analysis_machinecode` entry `main` kind `label`.

Usage:
```text
usage: bin/harness analysis machinecode [-h] --address ADDRESS
                                        [--offset OFFSET] [--length LENGTH]
                                        [--member MEMBER]
                                        [--kind {zero-return,empty-return,byte-comparison,all}]
                                        [--json] [--example]
                                        source
```
Fields:
- `source` (positional required)
- `--address` -> `address` (_integer required)
- `--offset` -> `offset` (_integer default=0)
- `--length` -> `length` (_integer)
- `--member` -> `member` (str)
- `--kind` -> `kind` (str choices=zero-return,empty-return,byte-comparison,all default="all")
- `--json` -> `json` (flag default=False)

Request:

```json
{"argv":["analysis","machinecode","out/unit.bin","--address","0x80010000","--length","8","--json"]}
```
