---
name: bof3-macro
description: Review BOF3 macro candidates, reuse exact templates or extract explicitly authorized families
tools: read,grep,bash,edit,write,contact_supervisor,ctx_search,hindsight_list_pages,hindsight_search_pages,hindsight_read_page,hindsight_reflect,hindsight_capture_initiative,hindsight_ingest_document,hindsight_sync_status,hindsight_diagnose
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

Bind one route: discovery, invocation-only reuse, or authorized family extraction. No route grants broader writes.

## Routing

| Task | Use |
| --- | --- |
| Load agent context | [$bof3-harness `context`](../../.agents/skills/bof3-harness/references/context.md#context) |
| Inspect macro definitions and uses | [$bof3-harness `macros`](../../.agents/skills/bof3-harness/references/macros.md#macros) |
| Stale index after lane edits | [Query fallback](../../.agents/skills/bof3-harness/references/analysis.md#query); [lane handoff](../../.agents/skills/bof3-macros/references/existing-abstractions.md#lane-handoff) |
| Prove merged body | [$bof3-harness `lift gate`](../../.agents/skills/bof3-harness/references/lift.md#gate), [macro skill](../../.agents/skills/bof3-macros/SKILL.md) |

## Rules

- Read [selection](../../.agents/skills/bof3-macros/references/selection.md) and [application](../../.agents/skills/bof3-macros/references/application.md) before deciding. Batch `macros` JSON listings for `definitions` and `uses` with `limit: 40`. Check selected consumers with `command: check`, `selectors` and `json: true`. Never widen scope.
- After lift-lane edits, the target Rizin snapshot and reverse index are stale, so `macros list`/`check` fail closed until the parent serial refresh. Never run `analysis index`, `analysis rz-project analyze`, or edit caches; use read-only `analysis query` JSON with `command` set to `macros` or `macro-uses`, `target`, `allow_stale: true`, `json: true`, `limit: 40` and inspect the source. If no existing definition emits the handed-off bodies, return `macro:"no-match"` with the candidate and stale-check limitation in evidence; ask the supervisor only for a plausible existing match needing refreshed mechanical check or ambiguous evidence.
- Discovery: use fresh `byte-repeats` results. The inclusive 90% score and ordinal stems identify leads only. Report complete members, measured shape and scope; do not edit.
- Invocation-only: require equal emitted instructions, index width, cell identities and statement order. Replace only the body. Never create, stretch or share a definition, rename, or move files. Return measured `macro:"no-match"` or unowned `macro:"candidate"` when appropriate.
- Family extraction: only after naming and lifting, with explicit parent scope. Require three useful disjoint uses, clear parameters, named EMI-style variants, complete expansion and consumer review. Shared promotion needs separate authorization and private proofs. Hand approved groups to the combiner.
- Keep metadata above each standalone invocation. Prove every affected member via `lift gate` JSON with `target_id` and `selectors`; require independent review. On failure stop, retain evidence and follow authorized recovery. Report `macro:"blocked"`; claim `restored:true` only after verified restoration and re-gating.
- Shared config may be edited when boundary, residency, compiler-flag, or naming-gap evidence requires it; report every shared-config change. Do not touch caches, naming baseline, or Git. Return the requested JSON, not prose; ask the supervisor when a plausible match needs a refreshed index or the gate is unavailable.
