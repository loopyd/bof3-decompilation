---
name: bof3-harness
description: Operate the BOF3 Python harness through active registry domain/action nodes and ActionInput/ActionOutput JSON control. Use when a skill or task needs harness CLI/JSON invocation, node parameters, module behavior, cache, logging, or registry routing.
metadata:
  compatibility: "Codex and Pi; BOF3 repository harness; Python 3.10+"
  author: BOF3
  version: "1.0.0"
  invocation: "$bof3-harness"
  platform: BOF3
---

# BOF3 harness

Load applicable assigned skills once. Startup is not discovery: run `bin/harness context <role>` once with your own role, no `cd`, redirects or pipes. This is the only argv exception. Stop and report startup failures.
## Invocation contract
After startup use JSON stdin only. No CLI probing, guessed options or repeated discovery. Refill only missing or stale evidence.
Use `domain action` keys (`domain` for passthrough). Pipe one item or batch independent actions:
```sh
printf '%s\n' '[{"build prelude":{"json":true}}]' | bin/harness
printf '%s\n' '[{"skill generate":{"check":true}},{"build prelude":{"json":true}}]' | bin/harness
```
- Use the linked reference and verified inputs. Examples grant no write or publication authority.
- Search Hindsight before rediscovery. Verify and credit relevant facts. Coordinate durable corrections with the parent; never store secrets.
- `ActionInput` (`harness.common.config.ActionInput`, Pydantic v2): parser-defined extras from node `Fields` are allowed.
  - `json: bool = False`
- `ActionOutput` (`harness.common.config.ActionOutput`, frozen Pydantic v2):
  - `exit_code: int | None = 0`
  - `status: Literal['ok', 'error'] = "ok"`
  - `detail: str | None = None`
  - `stdout: str | None = None`
  - `stderr: str | None = None`
  - `result: Any = None`
- Invalid request, duplicate keys, unknown nodes or field-shape errors return one error object, exit 2, no execution. Inspect each ordered envelope and stderr.
- Set `decode_json: true` on any node emitting one JSON value. Harness moves valid stdout into `result` even on failure. Check exit status separately. Invalid output keeps stdout and existing failure or returns error 2 after execution. Native flags stay separate.
- First failure sets exit. Interruption or uncertain cleanup stops later items. Never blindly replay. Use `command` for subcommands, `arguments` arrays for opaque tools and booleans for flags.

## Batched evidence

Set `BOF3_HARNESS_PROFILE=1` for a `harness.profile/v1` JSON line on stderr. Compare caller wall time separately. Nested work and concurrent child times overlap; missing counters are not proof of zero work.

Use `decode_json: true` with these requests. Keep `lift gate` for live acceptance; diagnostics and lexical references do not prove a match or binding.

- `analysis query`: `mission-batch` accepts 1–64 same-target selectors. `symbol-batch` accepts 1–64 qualified selectors; follow `next_offset` per member. `naming list` with `selectors` restricts this lookup to one target.
- `byte-windows`: 1–32 selectors, `width` 1/2/4 bytes, optional `signed`, `byte_order`, `stride` ≥ width, `count` per selector. For windows and symbols use `limit` 1–256. Repeat the selection with `cursor` from `next_cursor` for windows.
- `lift status`: `json: true`, optional `state` and `limit` 1–1000. Repeat the same request with `cursor` from `next_cursor`. Totals and exit status cover the entire selection; `out` writes the full report.
- `lift asm-compare` and `lift asm-diff`: `selectors` 1–64, `context` 0–32, `limit` 1–256, `offset` per window. `passes: true` adds RTL/CSE excerpts from a separate diagnostic compile. Check member errors and `next_offset`.

```json
[{"analysis query":{"command":"byte-windows","selectors":["exe/logo@0x801CE758"],"width":4,"count":2,"decode_json":true}},{"analysis query":{"command":"symbol-batch","selectors":["exe/logo@0x801CE758"],"decode_json":true}}]
```

## Active registry nodes

| Domain | Task delegation | Nodes |
| --- | --- | --- |
| `analysis` | cross-target analysis, queries and leaf inspection | [index](references/analysis.md#index), [query](references/analysis.md#query), [readiness](references/analysis.md#readiness), [boundary](references/analysis.md#boundary), [scan](references/analysis.md#scan), [data-labels](references/analysis.md#data-labels), [data-candidates](references/analysis.md#data-candidates), [carve](references/analysis.md#carve), [scratchpad](references/analysis.md#scratchpad), [rz-project](references/analysis.md#rz-project), [rizin](references/analysis.md#rizin), [spimdisasm](references/analysis.md#spimdisasm), [machinecode](references/analysis.md#machinecode) |
| `audio` | audio toolchain build and operation dispatch | [build](references/audio.md#build), [export-driver](references/audio.md#export-driver), [package](references/audio.md#package), [doctor](references/audio.md#doctor), [index](references/audio.md#index), [query](references/audio.md#query), [map](references/audio.md#map), [extract](references/audio.md#extract), [render](references/audio.md#render), [pack](references/audio.md#pack), [compile](references/audio.md#compile), [verify](references/audio.md#verify) |
| `build` | compilation, payloads, variants, object inspection and prelude | [build](references/build.md#build), [payload](references/build.md#payload), [variants](references/build.md#variants), [object](references/build.md#object), [prelude](references/build.md#prelude) |
| `cleanup` | repository output cleanup and workspace hygiene | [cleanup](references/cleanup.md#cleanup) |
| `combiner` | source grouping, membership and native checks | [combiner](references/combiner.md#combiner) |
| `context` | one role prefill and targeted evidence refill | [context](references/context.md#context) |
| `decomp` | decompilation diagnosis and audit | [diagnose](references/decomp.md#diagnose), [audit](references/decomp.md#audit) |
| `doctor` | environment and prerequisite diagnostics | [doctor](references/doctor.md#doctor) |
| `emi` | EMI target and archive operations | [target](references/emi.md#target), [archive](references/emi.md#archive) |
| `lift` | lifting, matching, promotion and campaign selection | [asm-diff](references/lift.md#asm-diff), [asm-compare](references/lift.md#asm-compare), [byte-match](references/lift.md#byte-match), [m2c](references/lift.md#m2c), [m2ctx](references/lift.md#m2ctx), [promote](references/lift.md#promote), [flag-search](references/lift.md#flag-search), [permute](references/lift.md#permute), [status](references/lift.md#status), [companion-check](references/lift.md#companion-check), [gate](references/lift.md#gate), [clone](references/lift.md#clone), [sweep](references/lift.md#sweep), [next](references/lift.md#next), [batch](references/lift.md#batch), [campaign](references/lift.md#campaign) |
| `macros` | macro facts, templates and consumer checks | [macros](references/macros.md#macros) |
| `media` | disc and STR media operations | [disc](references/media.md#disc), [str](references/media.md#str) |
| `naming` | function and symbol identity naming | [naming](references/naming.md#naming) |
| `objects` | object catalog, reconstruction and verification | [build](references/objects.md#build), [index](references/objects.md#index), [query](references/objects.md#query), [export](references/objects.md#export), [import](references/objects.md#import), [verify](references/objects.md#verify), [package](references/objects.md#package) |
| `pages` | progress page export and publishing | [pages](references/pages.md#pages) |
| `plans` | persistent repository planning | [plans](references/plans.md#plans) |
| `psyq` | PsyQ signature scanning and import | [scan](references/psyq.md#scan), [calls](references/psyq.md#calls), [proposal](references/psyq.md#proposal), [import](references/psyq.md#import) |
| `runtime` | emulator mission control and capture | [runtime](references/runtime.md#runtime) |
| `setup` | toolchain setup and component installation | [setup](references/setup.md#setup) |
| `skill` | harness skill generation and drift checking | [generate](references/skill.md#generate) |
| `source` | source metadata, splat, symbols and validation | [metadata](references/source.md#metadata), [splat](references/source.md#splat), [symbols](references/source.md#symbols), [validate](references/source.md#validate) |
| `text` | text builds, packaging, corpus extraction, indexing, query and validation | [build](references/text.md#build), [package](references/text.md#package), [coverage](references/text.md#coverage), [extract-corpus](references/text.md#extract-corpus), [analyze](references/text.md#analyze), [prepare](references/text.md#prepare), [index](references/text.md#index), [extract](references/text.md#extract), [validate](references/text.md#validate), [scan](references/text.md#scan), [probe](references/text.md#probe), [windows](references/text.md#windows), [vocabulary](references/text.md#vocabulary), [readability](references/text.md#readability), [payloads](references/text.md#payloads), [verify](references/text.md#verify), [map](references/text.md#map), [build-index](references/text.md#build-index), [search](references/text.md#search), [pack](references/text.md#pack), [query](references/text.md#query) |
| `textures` | texture build, packaging, extraction and verification | [build](references/textures.md#build), [categories](references/textures.md#categories), [ranges](references/textures.md#ranges), [index](references/textures.md#index), [query](references/textures.md#query), [unpack](references/textures.md#unpack), [pack](references/textures.md#pack), [frame](references/textures.md#frame), [verify](references/textures.md#verify), [coverage](references/textures.md#coverage), [package](references/textures.md#package) |
| `types` | type declarations, usages, constraints and inference | [types](references/types.md#types) |
