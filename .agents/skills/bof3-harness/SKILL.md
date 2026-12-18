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

Use this skill for harness features instead of copying CLI commands into other skills. Pick the active node, open its domain reference section, then invoke it.

## Invocation contract

- Direct CLI: `bin/harness <domain> [action] ...`
- JSON pipe: send one `ActionInput` object to `bin/harness --json-stdin` or stdin; receive one `ActionOutput` object.
- References: one file per active domain in `references/`; link a node as `references/<domain>.md#<action>`.
- `ActionInput` (`harness.config.ActionInput`, Pydantic v2): `argv: list[str]` required command words; `json: bool = False` parser JSON flag; extra parser fields from the node `Fields` list are allowed.
- `ActionOutput` (`harness.config.ActionOutput`, frozen Pydantic v2): `exit_code: int | None = 0`, `status: str = "ok"`, `detail: str | None`, `stdout: str | None`, `stderr: str | None`, `result: Any`.
- Invalid input or parser refusal returns `exit_code: 2` with `status: "error"` and diagnostics on stderr/stdout. Action failures keep nonzero exits and stderr diagnostics.
- Common parser fields: every argparse node supports `-h/--help` and `--example`; nodes whose usage lists `--root` accept it with repo-root default.
- Owner `kind`: `label` runs the handler; `passthrough` forwards action token and remaining args; `fixed` forwards fixed tool `name`. Owner output is captured on stdout/stderr; JSON-pipe handlers leave `result` null.

## Active registry nodes

| Domain | Nodes |
| --- | --- |
| `agent` | [context](references/agent.md#context) |
| `analysis` | [index](references/analysis.md#index), [query](references/analysis.md#query), [readiness](references/analysis.md#readiness), [boundary](references/analysis.md#boundary), [scan](references/analysis.md#scan), [data-labels](references/analysis.md#data-labels), [data-candidates](references/analysis.md#data-candidates), [carve](references/analysis.md#carve), [scratchpad](references/analysis.md#scratchpad), [rz-project](references/analysis.md#rz-project), [rizin](references/analysis.md#rizin), [spimdisasm](references/analysis.md#spimdisasm), [machinecode](references/analysis.md#machinecode) |
| `audio` | [build](references/audio.md#build), [package](references/audio.md#package), [index](references/audio.md#index), [query](references/audio.md#query), [map](references/audio.md#map), [extract](references/audio.md#extract), [render](references/audio.md#render), [pack](references/audio.md#pack), [compile](references/audio.md#compile), [verify](references/audio.md#verify) |
| `build` | [build](references/build.md#build), [payload](references/build.md#payload), [variants](references/build.md#variants), [object](references/build.md#object), [prelude](references/build.md#prelude) |
| `cleanup` | [cleanup](references/cleanup.md#cleanup) |
| `combiner` | [combiner](references/combiner.md#combiner) |
| `decomp` | [diagnose](references/decomp.md#diagnose), [audit](references/decomp.md#audit) |
| `doctor` | [doctor](references/doctor.md#doctor) |
| `emi` | [target](references/emi.md#target), [archive](references/emi.md#archive) |
| `lift` | [asm-diff](references/lift.md#asm-diff), [asm-compare](references/lift.md#asm-compare), [byte-match](references/lift.md#byte-match), [m2c](references/lift.md#m2c), [m2ctx](references/lift.md#m2ctx), [promote](references/lift.md#promote), [flag-search](references/lift.md#flag-search), [permute](references/lift.md#permute), [status](references/lift.md#status), [companion-check](references/lift.md#companion-check), [gate](references/lift.md#gate), [clone](references/lift.md#clone), [sweep](references/lift.md#sweep), [next](references/lift.md#next), [batch](references/lift.md#batch), [campaign](references/lift.md#campaign) |
| `macros` | [macros](references/macros.md#macros) |
| `media` | [disc](references/media.md#disc), [str](references/media.md#str) |
| `naming` | [naming](references/naming.md#naming) |
| `pages` | [pages](references/pages.md#pages) |
| `patch` | [patch](references/patch.md#patch) |
| `plans` | [plans](references/plans.md#plans) |
| `psyq` | [scan](references/psyq.md#scan), [calls](references/psyq.md#calls), [proposal](references/psyq.md#proposal), [import](references/psyq.md#import) |
| `runtime` | [runtime](references/runtime.md#runtime) |
| `setup` | [setup](references/setup.md#setup) |
| `source` | [metadata](references/source.md#metadata), [splat](references/source.md#splat), [symbols](references/source.md#symbols), [validate](references/source.md#validate) |
| `text` | [coverage](references/text.md#coverage), [extract-corpus](references/text.md#extract-corpus), [analyze](references/text.md#analyze), [prepare](references/text.md#prepare), [index](references/text.md#index), [extract](references/text.md#extract), [validate](references/text.md#validate), [scan](references/text.md#scan), [probe](references/text.md#probe), [windows](references/text.md#windows), [vocabulary](references/text.md#vocabulary), [readability](references/text.md#readability), [payloads](references/text.md#payloads), [verify](references/text.md#verify), [map](references/text.md#map), [build-index](references/text.md#build-index), [search](references/text.md#search), [pack](references/text.md#pack), [query](references/text.md#query) |
| `textures` | [build](references/textures.md#build), [categories](references/textures.md#categories), [ranges](references/textures.md#ranges), [index](references/textures.md#index), [query](references/textures.md#query), [unpack](references/textures.md#unpack), [pack](references/textures.md#pack), [frame](references/textures.md#frame), [verify](references/textures.md#verify), [coverage](references/textures.md#coverage), [package](references/textures.md#package) |
| `types` | [types](references/types.md#types) |
