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

Use this skill for harness features instead of copying CLI commands into other skills.
Pick the active node, read its reference, then invoke it.

- Direct CLI: `bin/harness <domain> [action] ...`
- JSON pipe: send one `ActionInput` JSON object to `bin/harness --json-stdin` or stdin; receive one `ActionOutput` JSON object.
- `ActionInput` fields: `argv: list[str]`, `json: bool = False`; extra parser fields are allowed.
- `ActionOutput` fields: `exit_code`, `status`, `detail`, `stdout`, `stderr`, `result`.
- Each reference details one active registry node: command example, owner, parser usage, parsed arguments, ActionInput request, and ActionOutput response.
- Invalid input returns `exit_code: 2` with `status: "error"`; action failures keep nonzero exits and stderr diagnostics.

## Active registry nodes

| Node | Reference | Purpose |
| --- | --- | --- |
| `cleanup` | [cleanup.md](references/cleanup.md) | remove stale outputs with optional history, evidence and worktree scopes |
| `pages` | [pages.md](references/pages.md) | build progress pages or install the main-push hook |
| `setup` | [setup.md](references/setup.md) | prepare repository toolchains |
| `doctor` | [doctor.md](references/doctor.md) | inspect setup health |
| `patch` | [patch.md](references/patch.md) | list, apply, check or revert target patches |
| `runtime` | [runtime.md](references/runtime.md) | inspect or execute an emulator mission |
| `agent context` | [agent-context.md](references/agent-context.md) | assemble bounded worker/cleanup/reverse/review context |
| `analysis index` | [analysis-index.md](references/analysis-index.md) | rebuild or recover the fresh cross-target query cache |
| `analysis query` | [analysis-query.md](references/analysis-query.md) | query fresh indexed evidence |
| `analysis readiness` | [analysis-readiness.md](references/analysis-readiness.md) | bounded aggregate readiness over fresh evidence |
| `analysis boundary` | [analysis-boundary.md](references/analysis-boundary.md) | research function/global conflicts without the reverse index |
| `analysis scan` | [analysis-scan.md](references/analysis-scan.md) | scan an image for structured data |
| `analysis data-labels` | [analysis-data-labels.md](references/analysis-data-labels.md) | flag asm subsegments whose bytes are decisively data |
| `analysis data-candidates` | [analysis-data-candidates.md](references/analysis-data-candidates.md) | rank unlifted asm ranges that look like data, not functions |
| `analysis carve` | [analysis-carve.md](references/analysis-carve.md) | probe a bin->asm carve in isolation (evidence only) |
| `analysis scratchpad` | [analysis-scratchpad.md](references/analysis-scratchpad.md) | manage decomp.me scratchpad artifacts |
| `analysis rz-project` | [analysis-rz-project.md](references/analysis-rz-project.md) | isolated Rizin analyze/status/open |
| `analysis rizin` | [analysis-rizin.md](references/analysis-rizin.md) | run the pinned local Rizin analyzer |
| `analysis spimdisasm` | [analysis-spimdisasm.md](references/analysis-spimdisasm.md) | run the pinned spimdisasm disassembler |
| `analysis machinecode` | [analysis-machinecode.md](references/analysis-machinecode.md) | derive bounded MIPS-I leaf schedules from function bytes |
| `audio build` | [audio-build.md](references/audio-build.md) | Cargo build; optionally run a Rust audio operation |
| `audio package` | [audio-package.md](references/audio-package.md) | package Rust sources, local crates, lockfiles and licenses |
| `audio index` | [audio-index.md](references/audio-index.md) | run Rust audio index |
| `audio query` | [audio-query.md](references/audio-query.md) | run Rust audio query |
| `audio map` | [audio-map.md](references/audio-map.md) | run Rust audio map |
| `audio extract` | [audio-extract.md](references/audio-extract.md) | run Rust audio extract |
| `audio render` | [audio-render.md](references/audio-render.md) | run Rust audio render |
| `audio pack` | [audio-pack.md](references/audio-pack.md) | run Rust audio pack |
| `audio compile` | [audio-compile.md](references/audio-compile.md) | run Rust audio compile |
| `audio verify` | [audio-verify.md](references/audio-verify.md) | run Rust audio verify |
| `build` | [build.md](references/build.md) | build all lifts, one TARGET, or one TARGET@0xADDRESS |
| `build payload` | [build-payload.md](references/build-payload.md) | build a verified hybrid executable or resident EMI payload |
| `build variants` | [build-variants.md](references/build-variants.md) | resolve and stage per-object compiler variants |
| `build object` | [build-object.md](references/build-object.md) | inspect or extract one ELF32 MIPS relocatable object |
| `build prelude` | [build-prelude.md](references/build-prelude.md) | emit or stage the explicit C89 typedef prelude |
| `combiner` | [combiner.md](references/combiner.md) | source membership, relationships and native checks |
| `decomp diagnose` | [decomp-diagnose.md](references/decomp-diagnose.md) | diagnose one parent lift request |
| `decomp audit` | [decomp-audit.md](references/decomp-audit.md) | audit retained lift candidates |
| `emi target` | [emi-target.md](references/emi-target.md) | preview or create one EMI target |
| `emi archive` | [emi-archive.md](references/emi-archive.md) | list, extract or repack EMI archives |
| `lift asm-diff` | [lift-asm-diff.md](references/lift-asm-diff.md) | compare one authored lift's assembly |
| `lift asm-compare` | [lift-asm-compare.md](references/lift-asm-compare.md) | print aligned original and current assembly |
| `lift byte-match` | [lift-byte-match.md](references/lift-byte-match.md) | compare one authored lift's bytes |
| `lift m2c` | [lift-m2c.md](references/lift-m2c.md) | emit a C seed for one function |
| `lift m2ctx` | [lift-m2ctx.md](references/lift-m2ctx.md) | emit the target context for one function |
| `lift promote` | [lift-promote.md](references/lift-promote.md) | validate a canonical candidate |
| `lift flag-search` | [lift-flag-search.md](references/lift-flag-search.md) | rank known compiler flag profiles |
| `lift permute` | [lift-permute.md](references/lift-permute.md) | source-shape search |
| `lift status` | [lift-status.md](references/lift-status.md) | audit exact/partial/invalid lifts |
| `lift companion-check` | [lift-companion-check.md](references/lift-companion-check.md) | gate a lift through a declared EMI companion call |
| `lift gate` | [lift-gate.md](references/lift-gate.md) | run the combined per-selector native gates |
| `lift clone` | [lift-clone.md](references/lift-clone.md) | generate a self-contained clone of a byte-identical duplicate lift |
| `lift sweep` | [lift-sweep.md](references/lift-sweep.md) | measure many clean-C candidate shapes in one call |
| `lift next` | [lift-next.md](references/lift-next.md) | select the next easiest lift candidate |
| `lift batch` | [lift-batch.md](references/lift-batch.md) | select disjoint lift lanes with the data-head and SDK screens |
| `lift campaign` | [lift-campaign.md](references/lift-campaign.md) | delta-based lift campaign bookkeeping |
| `macros` | [macros.md](references/macros.md) | macro facts and native consumer checks |
| `media disc` | [media-disc.md](references/media-disc.md) | inspect and extract original disc files |
| `media str` | [media-str.md](references/media-str.md) | inspect, validate or convert STR media |
| `naming` | [naming.md](references/naming.md) | list naming facts or check current identities and consumers |
| `plans` | [plans.md](references/plans.md) | persistent repository plan management |
| `psyq scan` | [psyq-scan.md](references/psyq-scan.md) | scan reused PsyQ signatures |
| `psyq calls` | [psyq-calls.md](references/psyq-calls.md) | list PsyQ signature calls |
| `psyq proposal` | [psyq-proposal.md](references/psyq-proposal.md) | emit a PsyQ signature proposal |
| `psyq import` | [psyq-import.md](references/psyq-import.md) | stage PsyQ build headers |
| `source metadata` | [source-metadata.md](references/source-metadata.md) | list authored function claims or check current native measurements |
| `source splat` | [source-splat.md](references/source-splat.md) | regenerate reviewed segment output |
| `source symbols` | [source-symbols.md](references/source-symbols.md) | map check/normalize, bindings and PsyQ import |
| `source validate` | [source-validate.md](references/source-validate.md) | validate source ownership and generated snapshots |
| `textures build` | [textures-build.md](references/textures-build.md) | build the texture component |
| `textures categories` | [textures-categories.md](references/textures-categories.md) | list graphics categories |
| `textures ranges` | [textures-ranges.md](references/textures-ranges.md) | report qualified physical graphics fields |
| `textures index` | [textures-index.md](references/textures-index.md) | index original US graphics |
| `textures query` | [textures-query.md](references/textures-query.md) | query a fresh graphics catalog |
| `textures unpack` | [textures-unpack.md](references/textures-unpack.md) | export a self-contained editable asset package |
| `textures pack` | [textures-pack.md](references/textures-pack.md) | reconstruct archives from an asset package |
| `textures frame` | [textures-frame.md](references/textures-frame.md) | publish a rectangle source-frame derivative |
| `textures verify` | [textures-verify.md](references/textures-verify.md) | report independent graphics verification properties |
| `textures coverage` | [textures-coverage.md](references/textures-coverage.md) | report complete-source and logical graphics coverage |
| `textures package` | [textures-package.md](references/textures-package.md) | export Rust sources and build instructions |
| `text coverage` | [text-coverage.md](references/text-coverage.md) | account for complete extracted inputs and unresolved text coverage |
| `text extract-corpus` | [text-extract-corpus.md](references/text-extract-corpus.md) | export supported text layouts into a new destination tree |
| `text analyze` | [text-analyze.md](references/text-analyze.md) | describe original text allocations, commands and shared references |
| `text prepare` | [text-prepare.md](references/text-prepare.md) | prepare corpus search artifacts from extracted US archives |
| `text index` | [text-index.md](references/text-index.md) | list the text subfiles of an EMI archive and their classes |
| `text extract` | [text-extract.md](references/text-extract.md) | write one text block or raw-text instance as an editable JSON document |
| `text validate` | [text-validate.md](references/text-validate.md) | check an edited dialogue text document |
| `text scan` | [text-scan.md](references/text-scan.md) | latch candidate raw-text runs in every subfile (heuristic leads) |
| `text probe` | [text-probe.md](references/text-probe.md) | probe every subfile for text-bank structure |
| `text windows` | [text-windows.md](references/text-windows.md) | build the classified-window registry |
| `text vocabulary` | [text-vocabulary.md](references/text-vocabulary.md) | derive the readability vocabulary from the verified rows |
| `text readability` | [text-readability.md](references/text-readability.md) | apply the readability rule to text (a calibration diagnostic) |
| `text payloads` | [text-payloads.md](references/text-payloads.md) | list the payloads the inventory identifies, per archive |
| `text verify` | [text-verify.md](references/text-verify.md) | round-trip every text subfile of a known class |
| `text map` | [text-map.md](references/text-map.md) | map text-versus-data roles across every archive (read-only) |
| `text build-index` | [text-build-index.md](references/text-build-index.md) | build or check the retained corpus text index |
| `text search` | [text-search.md](references/text-search.md) | search the retained corpus text index |
| `text pack` | [text-pack.md](references/text-pack.md) | repack an edited JSON document into a separate EMI output |
| `text query` | [text-query.md](references/text-query.md) | list, search or scan text; --class heuristic searches raw-text instances |
| `types` | [types.md](references/types.md) | current type declarations, uses and representation checks |
