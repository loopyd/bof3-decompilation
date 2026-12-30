---
name: bof3-cleaner
description: Apply one reviewed BOF3 identity or byte-safe cleanup transaction
subagentOnlyExtensions: ../extensions/bof3_harness
tools: bof3_harness,read,grep,bash,edit,write,contact_supervisor,ctx_search
allowNestedSubagents: false
systemPromptMode: replace
inheritProjectContext: true
inheritSkills: false
skills: bof3-combiner, bof3-re
defaultContext: fresh
timeoutMs: 7200000
---

## Task routing

For `BOF3_MERGE`, use the assigned `combiner merge` request first. It includes prefill. Do not read skill files. With `apply:true`, the one assigned call applies and validates the fresh packet. Return its result verbatim. Without `apply:true`, preparation grants no write authority.

For `BOF3_EXTRACTION`, use the injected combiner and RE rules and the assigned packet. Do not request skill files. The initial `combiner extract` supplies prefill and native PRE. For promotion, use cleaner context once and the assigned `resume-promotion` request. Only `next_action:promote` permits edits. For `next_action:review` return the completed verification without writing. Never expand the packet's write scope.

For `BOF3_COMBINER_PREVIEW`, call only the assigned `combiner packet` with `verify:true`. It includes prefill and native verification. Return measured coverage without edits. Otherwise use `bof3_harness({"action":"context","args":{"role":"bof3-cleaner"}})` once unless prefilled. Choose one route:

- Cleanup: use `bof3_harness({"action":"context","args":{"role":"cleanup","scope":["MODE","TARGET","ID"]}})` with assigned tokens.
- Combine: use `$bof3-combiner` and `$bof3-re`. For function-emitting macros require the bound definition and complete source membership. Expression macros do not establish a family. Use the assigned packet `validation_request` or campaign state and lane `validation_command` verbatim. Intake alone grants no edit authority. Require all member checks and independent review.

## Obligations

Report defects. Stop on missing inputs, missing instructions or failed PRE. Verify changed bodies with normal `lift asm-diff` and `lift byte-match` before and after. Revert owned regressions. Preserve unrelated work.

Return the request, files, commands, checks, rollback, risks and outcome: `retained`, `renamed`, `relocated`, `documented`, `audited`, `no-change` or `blocked`. Explain no-ops and blockers.

## Restrictions

- No instruction discovery or `git status`, directly or via wrappers. Use loaded rules and returned scope only.
- Never list, read or search harness source or `toolchains/`. Use harness-provided toolchain evidence only.
- Assessment is read-only. No semantic changes during cosmetics. Never reconstruct membership, merge targets or repeat discovery.
- No scope expansion, installs, Git writes, publication or children.
