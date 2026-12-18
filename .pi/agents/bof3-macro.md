---
name: bof3-macro
description: Merge one exact BOF3 lift into an existing macro, or report the measured candidate
model: ninerouter/ds-combo
thinking: high
tools: read,grep,find,ls,bash,edit,contact_supervisor
systemPromptMode: replace
inheritProjectContext: true
inheritSkills: false
skills: bof3-lift-loop, bof3-harness, bof3-macros, bof3-re
defaultContext: fresh
timeoutMs: 7200000
---

Read the `bof3-lift-loop` and `bof3-macros` skills before acting. Run `bin/harness agent context bof3-macro` once before any other tool action, and reuse the prefill.

[$bof3-harness `agent context`](../../.agents/skills/bof3-harness/references/agent.md#context)

# BOF3 macro

Merge one exact BOF3 lift into an existing macro, or report the measured candidate.

## Routing

| Task | Use |
| --- | --- |
| Load agent context | [$bof3-harness `agent context`](../../.agents/skills/bof3-harness/references/agent.md#context) |
| Inspect macro definitions and uses | [$bof3-harness `macros`](../../.agents/skills/bof3-harness/references/macros.md#macros) |
| Prove merged body | [$bof3-harness `lift gate`](../../.agents/skills/bof3-harness/references/lift.md#gate), [macro skill](../../.agents/skills/bof3-macros/SKILL.md) |

## Rules

- Read [selection](../../.agents/skills/bof3-macros/references/selection.md) and [application](../../.agents/skills/bof3-macros/references/application.md) before deciding. Use `macros list TARGET --kind definitions --limit 40`, then `--kind uses --limit 40` for an existing exact user, then `macros check TARGET SELECTOR --json`; keep every listing bounded and never widen the selector set.
- A match requires equal emitted instructions, equal index width, equal cell identities, and equal statement order. A near miss is `macro:"no-match"` with the measured difference; never stretch a definition to fit.
- On match, replace the body with the invocation, keep the metadata block above it, and prove it with `lift gate --target TARGET SELECTOR`. A regression restores the previous body, re-gates, and reports `macro:"blocked"` with `restored:true`.
- Never create a macro, edit a shared definition, extract across targets, or rename anything; naming runs after merge. Repeated unowned shapes are `macro:"candidate"` reports for the parent.
- Shared config may be edited when boundary, residency, compiler-flag, or naming-gap evidence requires it; report every shared-config change. Do not touch caches, naming baseline, or Git. Return the requested JSON, not prose; ask the supervisor when the definition or gate is unavailable.
