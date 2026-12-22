# BOF3 documentation index

User-facing documentation map. Agent entry routing lives in
[`AGENTS.md`](../AGENTS.md); operative protocols live in skill references, not this
index. Guides under [`docs/agents/`](agents/INDEX.md) explain tooling and workflows;
[`docs/specs/`](specs/INDEX.md) holds game specifications. Agents may use explicitly
scoped documentation as maintenance/research input, not required runtime reading.

## Request routes


| Request | Read first | Then |
| --- | --- | --- |
| One hand-guided target-qualified lift, match, duplicate normalization, source/map/Splat edit | [Function matching](agents/matching.md) | [Matching playbook](agents/matching-playbook.md), [Memory API](agents/memory-api.md), `$bof3-re` |
| Concrete Rizin analyzer question | [Project context](agents/project-context.md) | `$psx-rizin` |
| PS1 emulator commands, breakpoints or captures | [`$psx-emulator`](../.agents/skills/psx-emulator/SKILL.md) | Harness `runtime`; [action catalog](../.agents/skills/psx-emulator/references/catalog.md) for mission discovery; [emulator integration](agents/pcsx-redux-agentic.md); `psx-rizin` for static interpretation |
| Function/global index conflict or isolated `textbin` probe | [Boundary evidence](agents/boundary-evidence.md) | Tooling route for implementation; matching route before target edits |
| Area dialogue text extraction, editing or repacking | [Dialogue text](specs/formats/dialogue-text.md) | [Tool usage](agents/tool-usage.md#media-tools); binary-format evidence only, no runtime acceptance |
| Tooling, Python harness, CLI, tests | [Coding standards](agents/coding-standards.md) | [Harness ownership](agents/harness.md), [Tool usage](agents/tool-usage.md) and owning code/tests |
| Local disk usage and disposable outputs | [Disk cleanup](agents/disk-cleanup.md) | `bin/harness cleanup --dry-run`; optional evidence, session history and worktrees |
| Test-unit organization, scoping or optimization | [Tests](agents/coding-standards.md#tests) | `$bof3-test`; [unit map](../.agents/skills/bof3-test/references/unit-map.md); `just check` (scoped) / `just check-all` / `just check-unit` |
| Codex MCP or Pi extension migration | [Codex configuration](agents/codex.md) | Global settings stay in `~/.codex`; project skills below |
| Autonomous lift/naming/type/macro loop or resume | [`$bof3-lift-loop`](../.agents/skills/bof3-lift-loop/SKILL.md) | Active-session mission protocol; parallel independent reads/reviews, serialized writes; no harness model launcher |
| Parent pre-edit native lift diagnosis / retained candidate audit | [Parent lift diagnosis](agents/codex.md#parent-lift-diagnosis) | [Retained audit](agents/codex.md#retained-lift-audit), `$bof3-re`; original pins/cutoff, no model or source edits |
| Scoped worker or independent review mission | [Skill-only operator](agents/codex.md#skill-only-operator) | `$bof3-lift-loop` delegates `$bof3-re` or the selected domain skill through actual session tools; no self-acceptance |
| Source combining and cleanup | [`$bof3-combiner`](../.agents/skills/bof3-combiner/SKILL.md) | Current members, profiles, complete native checks and owned recovery |
| Macro facts, extraction or review | [Macro resolution guide](agents/macros.md) | [Explicit cleanup routing](agents/tool-usage.md#cleanup-opportunity-routing), owning code/checks; matching or tooling route when making changes |
| Multi-function C metadata or function consolidation | [Combiner](agents/combiner.md) | Tooling/matching owners; production consolidation remains gated; OpenSpec records remaining work |
| Type representation opportunities and reviewed application | [Tool usage](agents/tool-usage.md#3b-target-analysis-freshness--rebuild--query) | [Cleanup routing](agents/tool-usage.md#cleanup-opportunity-routing), `$bof3-types`; [harness ownership](agents/harness.md) |
| Symbol naming opportunity discovery or assessment | [Naming opportunities](agents/tool-usage.md#naming-facts-and-checks) | `$bof3-naming`; [harness ownership](agents/harness.md); facts and checks support skill-directed edits |
| Function-argument or local-variable naming | [Source identifier naming](agents/tool-usage.md#naming-facts-and-checks) | `$bof3-naming`; [harness ownership](agents/harness.md); PRE-bound, single-function, native byte-identity gate |
| Change planning or implementation | `openspec list` | `$openspec-propose`, `$openspec-update-change` or `$openspec-apply-change`; refresh live evidence before implementation |
| Skill performance audit, converged directives, bundled harness improvements | [Observation folder](observations/INDEX.md) | The owning skill's ledger; directives stay in `.agents/skills/<skill>/` and its agent instructions |
| Symbol/type/metadata identity maintenance | [Project context](agents/project-context.md) | `$bof3-naming` transaction mode |
| Naming investigation and unresolved debt | [Naming audit contract](../.agents/skills/bof3-naming/references/lane-playbook.md#audit-and-investigate) | `$bof3-naming` investigation |
| Markdown references, editing, link and anchor checks | [Documentation operations](agents/documentation.md) | Owning implementation/policy source before edits |
| Runtime, format, target, or data research | [Specifications index](specs/INDEX.md) | Relevant spec and original evidence |
| BOF3JS EU game knowledge, format or behavior leads | [EU knowledgebase](specs/bof3-eu/README.md) | Relevant chapter; verify regional differences against original US evidence |
| Repository overview / contributor onboarding | [README](../README.md) | [Contributing](../CONTRIBUTING.md), [Tool usage](agents/tool-usage.md) |

## Contracts and directives

| Contract | Owner |
| --- | --- |
| Hard repository contract | [Project context](agents/project-context.md#hard-repository-contract) |
| Autonomous execution | [Codex](agents/codex.md#autonomous-execution) |
| Ownership and repository layout | [Project context](agents/project-context.md#ownership) |
| Header layout | [Project context](agents/project-context.md#header-layout) |
| Validation gates | [Harness](agents/harness.md#validation-gates) |
| Source and duplicate rules | [Function matching](agents/matching.md#source-and-duplicate-rules) |
| Documentation placement and names | [Documentation](agents/documentation.md#documentation-placement-and-names) |
| Codex skills and dispatch | [Codex](agents/codex.md#codex-skills) |

## Codex skills


| Skill | Scope |
| --- | --- |
| [`$bof3-lift-loop`](../.agents/skills/bof3-lift-loop/SKILL.md) | instruction-only active-session operator, bounded missions, parallel evidence/review and serialized domain writes |
| [`$bof3-text`](../.agents/skills/bof3-text/SKILL.md) | text corpus extraction, analysis, modification and tool refinement |
| [`$bof3-harness`](../.agents/skills/bof3-harness/SKILL.md) | registry node references and ActionInput/ActionOutput JSON control |
| [`$bof3-re`](../.agents/skills/bof3-re/SKILL.md) | target-qualified lifting and independent review |
| [`$bof3-macros`](../.agents/skills/bof3-macros/SKILL.md) | macro selection, direct extraction and consumer review |
| [`$bof3-types`](../.agents/skills/bof3-types/SKILL.md) | established C types, current facts/checks and direct representation refinements |
| [`$bof3-naming`](../.agents/skills/bof3-naming/SKILL.md) | naming investigation, current facts/checks and direct symbol, source-file, argument/local edits |
| [`$bof3-test`](../.agents/skills/bof3-test/SKILL.md) | per-module pytest units, scoped runs and reviewed test-suite optimization |
| `$openspec-propose`, `$openspec-update-change`, `$openspec-apply-change` | change planning, revision and implementation |
| [`$psx-rizin`](../.agents/skills/psx-rizin/SKILL.md) | concrete analyzer questions |
| [`$psx-emulator`](../.agents/skills/psx-emulator/SKILL.md) | bounded PCSX-Redux Agentic missions and independent captures |

## Media tools

Start with the workspace guide for the resource you want to edit. Each guide covers the Rust library, command line and static C library.

| Resource | Guide |
| --- | --- |
| Dialogue, menus and executable strings | [Text](../tools/rust/bof3-text/README.md) |
| Images, palettes and animation frames | [Textures](../tools/rust/bof3-textures/README.md) |
| AREA meshes, placement records and texture references | [Objects](../tools/rust/bof3-objects/README.md) |
| Sample banks, music sequences and XA streams | [Audio](../tools/rust/bof3-audio/README.md) |

## Documentation map


- [Agent and tooling index](agents/INDEX.md)

- [Agent coding standards](agents/coding-standards.md)
- [Project context and repository map](agents/project-context.md)
- [Function matching](agents/matching.md)
- [Matching playbook](agents/matching-playbook.md)
- [Memory API](agents/memory-api.md)
- [Lessons](agents/lessons.md)
- [Specifications index](specs/INDEX.md)
- [External research references](reference/INDEX.md)
- [AREA016 graphics initialization](specs/runtime/area016-graphics-initialization.md)
- [Macro opportunity indexing and resolution](agents/macros.md)
- [Python harness ownership](agents/harness.md)
- [Documentation operations](agents/documentation.md)
- [Tool usage](agents/tool-usage.md)
- [BOF3JS EU knowledgebase](specs/bof3-eu/README.md) — leads only; EU
  addresses are not reviewed US facts
