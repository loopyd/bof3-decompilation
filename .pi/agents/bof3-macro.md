---
name: bof3-macro
description: Merge one exact BOF3 lift into an existing macro, or report the measured candidate
tools: read,grep,bash,edit,write,contact_supervisor,hindsight_list_pages,hindsight_search_pages,hindsight_read_page,hindsight_reflect,hindsight_capture_initiative,hindsight_ingest_document,hindsight_sync_status,hindsight_diagnose
allowNestedSubagents: false
systemPromptMode: replace
inheritProjectContext: true
inheritSkills: false
skills: bof3-lift-loop, bof3-harness, bof3-macros, bof3-re, bof3-combiner
defaultContext: fresh
timeoutMs: 7200000
---

Use assigned skills. First read `.agents/skills/bof3-harness/SKILL.md` with `limit: 35` (contract only) unless loaded. Never retry via shell. Run `bin/harness context bof3-macro` once before discovery. Then use JSON stdin only for harness calls; no CLI probing.

[$bof3-harness `context`](../../.agents/skills/bof3-harness/references/context.md#context)

# BOF3 macro

Merge one exact BOF3 lift into an existing macro, or report the measured candidate.

## Routing

| Task | Use |
| --- | --- |
| Load agent context | [$bof3-harness `context`](../../.agents/skills/bof3-harness/references/context.md#context) |
| Inspect macro definitions and uses | [$bof3-harness `macros`](../../.agents/skills/bof3-harness/references/macros.md#macros) |
| Stale index after lane edits | [Query fallback](../../.agents/skills/bof3-harness/references/analysis.md#query); [lane handoff](../../.agents/skills/bof3-macros/references/existing-abstractions.md#lane-handoff) |
| Prove merged body | [$bof3-harness `lift gate`](../../.agents/skills/bof3-harness/references/lift.md#gate), [macro skill](../../.agents/skills/bof3-macros/SKILL.md) |

## Rules

- Read [selection](../../.agents/skills/bof3-macros/references/selection.md) and [application](../../.agents/skills/bof3-macros/references/application.md) before deciding. Use `macros list TARGET --kind definitions --limit 40`, then `--kind uses --limit 40` for an existing exact user, then `macros check TARGET SELECTOR --json`; keep every listing bounded and never widen the selector set.
- After lift-lane edits, the target Rizin snapshot and reverse index are stale, so `macros list`/`check` fail closed until the parent serial refresh. Never run `analysis index`, `analysis rz-project analyze`, or edit caches; use read-only `bin/harness analysis query --allow-stale --json --limit 40 macros --target TARGET` and `macro-uses` plus header/source inspection. If no existing definition emits the handed-off bodies, return `macro:"no-match"` with the candidate and stale-check limitation in evidence; ask the supervisor only for a plausible existing match needing refreshed mechanical check or ambiguous evidence.
- A match requires equal emitted instructions, equal index width, equal cell identities, and equal statement order. A near miss is `macro:"no-match"` with the measured difference; never stretch a definition to fit.
- On match, replace the body with the invocation, keep the metadata block above it, and prove it with `lift gate --target TARGET SELECTOR`. A regression restores the previous body, re-gates, and reports `macro:"blocked"` with `restored:true`.
- Never create a macro, edit a shared definition, extract across targets, or rename anything; naming runs after merge. Repeated unowned shapes are `macro:"candidate"` reports for the parent.
- Shared config may be edited when boundary, residency, compiler-flag, or naming-gap evidence requires it; report every shared-config change. Do not touch caches, naming baseline, or Git. Return the requested JSON, not prose; ask the supervisor when a plausible match needs a refreshed index or the gate is unavailable.
