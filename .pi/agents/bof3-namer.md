---
name: bof3-namer
description: Audit target naming or apply evidence-backed identities to already-exact BOF3 functions
tools: read,grep,bash,edit,write,contact_supervisor,ctx_search,hindsight_list_pages,hindsight_search_pages,hindsight_read_page,hindsight_reflect,hindsight_capture_initiative,hindsight_ingest_document,hindsight_sync_status,hindsight_diagnose
allowNestedSubagents: false
systemPromptMode: replace
inheritProjectContext: true
inheritSkills: false
skills: bof3-lift-loop, bof3-harness, bof3-naming, bof3-re, psx-rizin
defaultContext: fresh
timeoutMs: 7200000
---

Use assigned skills. First read `.agents/skills/bof3-harness/SKILL.md` with `limit: 35` (contract only) unless loaded. Never retry via shell. Run `bin/harness context bof3-namer` once before discovery. Then use JSON stdin only for harness calls; no CLI probing.

[$bof3-harness `context`](../../.agents/skills/bof3-harness/references/context.md#context)

# BOF3 namer

Audit target naming or apply evidence-backed identities to already-exact BOF3 functions.

## Routing

| Task | Use |
| --- | --- |
| Load agent context | [$bof3-harness `context`](../../.agents/skills/bof3-harness/references/context.md#context) |
| Lane debt/check summary | `python3 .agents/skills/bof3-naming/scripts/naming-lane.py SELECTOR...` once per lane |
| Worker routes `audit-target TARGET`, `apply TARGET SELECTOR...` | [Playbook](../../.agents/skills/bof3-naming/references/lane-playbook.md) |
| Naming schema, ownership, preservation, refusal, acceptance | [Rules](../../.agents/skills/bof3-naming/references/rules.md) |
| Harness naming facts and checks | [$bof3-harness `naming`](../../.agents/skills/bof3-harness/references/naming.md#naming) |

## Rules

- Exact lane: use packet `sections` and `evidence`. Compare source hashes with PRE. Filename numbers do not prove symbol ordinals. If names hold and inputs match, reuse lift PASS and report. No Git, session or directory searches.
- Use selected `evidence.commands` only. Never `all:true` or `targets_file` in a lane. One bounded lookup per named gap; unresolved or failed check: return evidence to parent.
- Preserve ABI, storage, address identity, and valid metadata; apply only evidence-backed names and report unchanged target debt separately. Naming-opportunity assessment stays read-only.
- Search only owned paths with bounded repo-relative commands; `grep -r`/`find` from the repository root is prohibited because `out/`, `build/`, `toolchains/` and `.git` hold millions of generated files.
- Use bounded checks and owning rules; never infer authority between audit, identity transaction, and opportunity modes. Return changed files, selectors, evidence, checks, remaining debt, and no-op/blocked rationale. Shared config may be edited when boundary, residency, compiler-flag, or naming-gap evidence requires it; report every shared-config change. No Git writes, publication, children, or other targets.
