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

Project agents: load applicable assigned skills once. Before discovery run `bin/harness context <role>` exactly as written with your own role, once. This is the only argv exception. No `cd`, pipes, redirects, JSON or reference reads for startup. Reuse the prefill; stop and report failures.

After startup, pipe JSON to `bin/harness`. Use the linked node for missing fields only. No CLI probing, guessed options, repeated discovery or full context reloads. Refill only missing or stale evidence.

## Invocation contract

- JSON batch: send a JSON array of single-key objects to `bin/harness --json-stdin` or stdin; each key is `<domain> <command>` (or `<domain>` for passthrough), and its value is the node's ActionInput field map.
- Request array shape: `[{"<domain> <command>": {"field_name": "value"}}]`; receive an ordered JSON array of ActionOutput envelopes.
- References: one file per active domain in `references/`; link a node as `references/<domain>.md#<action>`.
- `ActionInput` (`harness.common.config.ActionInput`, Pydantic v2): parser-defined extras from node `Fields` are allowed.
  - `json: bool = False`
- `ActionOutput` (`harness.common.config.ActionOutput`, frozen Pydantic v2):
  - `exit_code: int | None = 0`
  - `status: Literal['ok', 'error'] = "ok"`
  - `detail: str | None = None`
  - `stdout: str | None = None`
  - `stderr: str | None = None`
  - `result: Any = None`
- Invalid batch input, unknown nodes or invalid field values return `exit_code: 2` with `status: "error"` and diagnostics. Action failures keep nonzero exits and stderr diagnostics.
- For nodes with `Subcommands`, set `command` to the selected subcommand and supply its fields. Opaque external CLI nodes use an `arguments` list forwarded to the owner.
- Owner `kind`: `label` runs the handler; `passthrough` forwards action token and remaining args; `fixed` forwards fixed tool `name`. Owner output is captured on stdout/stderr; JSON-pipe handlers leave `result` null.

## Active registry nodes

| Domain | Task delegation | Nodes |
| --- | --- | --- |
| `analysis` | cross-target analysis, queries and leaf inspection | [index](references/analysis.md#index), [query](references/analysis.md#query), [readiness](references/analysis.md#readiness), [boundary](references/analysis.md#boundary), [scan](references/analysis.md#scan), [data-labels](references/analysis.md#data-labels), [data-candidates](references/analysis.md#data-candidates), [carve](references/analysis.md#carve), [scratchpad](references/analysis.md#scratchpad), [rz-project](references/analysis.md#rz-project), [rizin](references/analysis.md#rizin), [spimdisasm](references/analysis.md#spimdisasm), [machinecode](references/analysis.md#machinecode) |
| `audio` | audio toolchain build and operation dispatch | [build](references/audio.md#build), [package](references/audio.md#package), [index](references/audio.md#index), [query](references/audio.md#query), [map](references/audio.md#map), [extract](references/audio.md#extract), [render](references/audio.md#render), [pack](references/audio.md#pack), [compile](references/audio.md#compile), [verify](references/audio.md#verify) |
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
| `pages` | progress page export and publishing | [pages](references/pages.md#pages) |
| `plans` | persistent repository planning | [plans](references/plans.md#plans) |
| `psyq` | PsyQ signature scanning and import | [scan](references/psyq.md#scan), [calls](references/psyq.md#calls), [proposal](references/psyq.md#proposal), [import](references/psyq.md#import) |
| `runtime` | emulator mission control and capture | [runtime](references/runtime.md#runtime) |
| `setup` | toolchain setup and component installation | [setup](references/setup.md#setup) |
| `skill` | harness skill generation and drift checking | [generate](references/skill.md#generate) |
| `source` | source metadata, splat, symbols and validation | [metadata](references/source.md#metadata), [splat](references/source.md#splat), [symbols](references/source.md#symbols), [validate](references/source.md#validate) |
| `text` | text corpus extraction, indexing, query and validation | [coverage](references/text.md#coverage), [extract-corpus](references/text.md#extract-corpus), [analyze](references/text.md#analyze), [prepare](references/text.md#prepare), [index](references/text.md#index), [extract](references/text.md#extract), [validate](references/text.md#validate), [scan](references/text.md#scan), [probe](references/text.md#probe), [windows](references/text.md#windows), [vocabulary](references/text.md#vocabulary), [readability](references/text.md#readability), [payloads](references/text.md#payloads), [verify](references/text.md#verify), [map](references/text.md#map), [build-index](references/text.md#build-index), [search](references/text.md#search), [pack](references/text.md#pack), [query](references/text.md#query) |
| `textures` | texture build, packaging, extraction and verification | [build](references/textures.md#build), [categories](references/textures.md#categories), [ranges](references/textures.md#ranges), [index](references/textures.md#index), [query](references/textures.md#query), [unpack](references/textures.md#unpack), [pack](references/textures.md#pack), [frame](references/textures.md#frame), [verify](references/textures.md#verify), [coverage](references/textures.md#coverage), [package](references/textures.md#package) |
| `types` | type declarations, usages, constraints and inference | [types](references/types.md#types) |
