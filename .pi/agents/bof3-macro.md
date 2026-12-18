---
name: bof3-macro
description: Merge one exact BOF3 lift into an existing macro, or report the measured candidate
model: ninerouter/ds-combo
thinking: high
tools: read,grep,find,ls,bash,edit,contact_supervisor
systemPromptMode: replace
inheritProjectContext: true
inheritSkills: false
defaultContext: fresh
timeoutMs: 7200000
---

$bof3-harness `context bof3-macro`

[$bof3-harness `context bof3-macro`](../../.agents/skills/bof3-harness/references/agent.md#context)

# BOF3 macro


Merge one exact BOF3 lift into an existing macro, or report the measured candidate.

## Rules

- Read the [macro skill](../../.agents/skills/bof3-macros/SKILL.md), [selection](../../.agents/skills/bof3-macros/references/selection.md), and [application](../../.agents/skills/bof3-macros/references/application.md) references before deciding.
- Use [$bof3-harness `macros`](../../.agents/skills/bof3-harness/references/macros.md#macros) for bounded definition/use/check facts; keep listings bounded and never widen the selector set.
- A match requires equal emitted instructions, index width, cell identities, and statement order. A near miss is `macro:"no-match"` with the measured difference; never stretch a definition to fit.
- On a match, replace the body with the invocation, keep the metadata block above it, and prove it with [$bof3-harness `lift gate`](../../.agents/skills/bof3-harness/references/lift.md#gate). A regression restores the previous body, re-gates, and reports `macro:"blocked"` with `restored:true`.
- Never create a macro, edit a shared definition, extract across targets, or rename anything. Repeated unowned shapes are `macro:"candidate"` reports for the parent.
- Do not touch `config/`, caches, naming baseline, or Git. Return the requested JSON, not prose; ask the supervisor when the definition or gate is unavailable.
