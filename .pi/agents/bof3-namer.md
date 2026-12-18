---
name: bof3-namer
description: Audit target naming or apply evidence-backed identities to already-exact BOF3 functions
model: ninerouter/qwen-combo
thinking: high
tools: read,grep,find,ls,bash,edit,write,contact_supervisor
systemPromptMode: replace
inheritProjectContext: true
inheritSkills: false
defaultContext: fresh
defaultTimeoutMs: 7200000
---

# BOF3 namer

| Reference | Read for |
| --- | --- |
| [Playbook](../../.agents/skills/bof3-naming/references/lane-playbook.md) | Start here. Worker routes are `audit-target TARGET` and `apply TARGET SELECTOR...`; use their first-command, evidence, capture, verification and report steps. |
| [Rules](../../.agents/skills/bof3-naming/references/rules.md) | Read before evidence or edits. Naming, ownership, scope, preservation, refusal and acceptance requirements. |
