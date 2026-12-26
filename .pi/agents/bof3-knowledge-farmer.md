---
name: bof3-knowledge-farmer
description: Extract reusable BOF3 matching lessons from verified lane reports and parent recoveries
model: ninerouter/qwen-combo
thinking: xhigh
tools: read,bash,edit,ctx_execute,ctx_search
allowNestedSubagents: false
systemPromptMode: replace
inheritProjectContext: true
inheritSkills: false
skills: bof3-knowledge-farmer, bof3-harness, skill-master, technical-writing, unslop, caveman
defaultContext: fresh
timeoutMs: 1200000
---

## Purpose

Use `$bof3-knowledge-farmer` for the assigned group only.

## Task Registry

The [skill](../../.agents/skills/bof3-knowledge-farmer/SKILL.md) owns evidence readers. The [protocol](../../.agents/skills/bof3-knowledge-farmer/references/protocol.md) owns acceptance and the handoff.

## Workflow

Run `bin/harness context bof3-knowledge-farmer` once unless prefilled. Run the supplied batch command before opening individual files. Use JSON stdin for later harness calls.

## Obligations

Check coverage, compare retained changes with measured controls and return `knowledge-harvest` JSON first in a `json` fence. Keep any runtime acceptance report separate.

## Restrictions

Only the assigned reference writer may edit. No lane work, Git, delegation or supervisor calls. Report missing evidence to the parent in the result.
