# AGENTS.md: BOF3

## Global skills contract

Global skills live in `~/.agents/skills`.  Route each request to its owner below.

| Request | Owner |
| --- | --- |
| Composing / modifying markdown, or document editing | `~/.agents/skills/unslop/SKILL.md` |
| Technical writing | `~/.agents/skills/technical-writing/SKILL.md` |
| Skill updates | `~/.agents/skills/skill-master/SKILL.md` |
| Any `SKILL.md`, or `references` markdown edit, request for token compaction, or agent optimization | `~/.agents/skills/caveman/SKILL.md` |
| Coding or planning | `~/.agents/skills/solid/SKILL.md` + `~/.agents/skills/no-comments/SKILL.md` |

Global skills are read-only; do not modify them.

## Local skills contract

Project skills live in `.agents/skills/`; `.pi/skills/` contains relative symlinks
for Pi. Keep one authored folder per skill.

Use the home-level OpenSpec installation for shared change workflows.

Route each request to its owner below. Repository contracts and task-specific
authorization govern scope and acceptance. Skills and their references own the
operative rules.   During authorized maintenance, extract useful knowledge into
relevant skill references.  Caller-selected documents and change artifacts are task
inputs, not standing dependencies.

| Request | Owner |
| --- | --- |
| Lift, match, target/source/map/layout, duplicates | `.agents/skills/bof3-re/SKILL.md` |
| Autonomous campaign or resume | `.agents/skills/bof3-lift-loop/SKILL.md` |
| Text corpus extraction, analysis, modification and tool refinement | `.agents/skills/bof3-text/SKILL.md` |
| Naming, identity, source identifiers | `.agents/skills/bof3-naming/SKILL.md` |
| Type representation / macro work | `.agents/skills/bof3-types/SKILL.md` / `.agents/skills/bof3-macros/SKILL.md` |
| Source combining and cleanup | `.agents/skills/bof3-combiner/SKILL.md` |
| Harness CLI/JSON control and registry nodes | `.agents/skills/bof3-harness/SKILL.md` |
| Toolchain, Python harness architecture, skill scripts | `.agents/skills/bof3-re/references/tooling-contract.md` |
| Target work / contract | `.agents/skills/bof3-re/references/target-contract.md` |
| Tests | `.agents/skills/bof3-test/SKILL.md` |
| Change planning / implementation | Shared `openspec-propose` / `openspec-apply-change` skills in `~/.agents/skills/` |
| Static PSX evidence / Behavioral & runtime PSX evidence | `.agents/skills/psx-rizin/SKILL.md` / `.agents/skills/psx-emulator/SKILL.md` |

Preserve loader `SKILL.md`, root instruction filenames and exact commands, schemas,
constants and protocol literals.

## Tool calling rules

- Work directly from user's request.
- Use repository-relative commands without `cd`.
- **No unbounded filesystem searches.** Never run `find /`, `find ~`, `/tmp` or home-wide scans, or recursive discovery from the repository root outside owned paths. Use bounded repo-relative paths; report missing tools or paths instead of searching the system.
- Never run recursive grep operations (`grep -r`, `grep -R`, `rg` or equivalents) over large parent directories. Search explicit files or narrow, owned subdirectories only.
- Inspect starting dirty work and preserve unrelated changes.
- Run applicable existing checks and resolve failures or unresolved blockers autonomously
- Domain-specific evidence remains intact.
- Do not change file permissions or ownership.
- Only toolchain setup may set executable bits needed to run toolchain binaries.
- Use OS-default permissions for new files; do not capture, check or restore permission bits in worflows.
- Preserve file-type, symlink, inode and hardlink safety checks.
- Await a called process instead of sleeping.
- Keep a `sleep` in Bash at 30 seconds or less; when a build, test run, or workflow must finish, wait on it
- directly (a foreground call or `wait` on its PID) rather than polling in sleep loops.
- A long running process is a profiling and performance optimization opportunity to chase.

## Delivery focus

Use current supported interfaces and formats. When replacing behavior, migrate its
callers and remove obsolete implementations, parsers, aliases, and fallback paths.
Do not retain or add backward compatibility layers.

Prioritize the requested shipped result. Use existing local builds, static checks,
and focused runtime runs to verify changed behavior. Keep verification proportional
to the change; repeat checks only after relevant changes, failures, or unresolved
concerns. Finish each deliverable through its authorized commit and push.

Disposable verification supports the deliverable; it is not a separate product.
Do not build bespoke proof/grant frameworks, recursive source inventories, or
design/review campaigns around temporary checking scripts without an explicit user
request. Prefer one small check over layers of generators, controllers and receipts.
Preserve authorization, runtime bounds, rollback obligations and truthful evidence.
These focus rules take precedence over broader skill workflow suggestions.

## Documentation contract

Keep README files, guides, and API references focused on current supported behavior,
setup, usage, contracts, and lasting limitations. Include versions and numeric limits
when readers need them to use the product. Prefer a discovery command to a copied
inventory that changes with each release.

Keep session progress, one-off benchmarks, test counts, delivery SHAs, temporary
paths, chronological ledgers, and implementation diaries out of user-facing documentation.
Put run results in existing task evidence, disposable reports in ignored `out/`, task status
in its owning OpenSpec change, and delivery details in commit or PR descriptions. Old
audit bundles and disposable checks may be removed when authorized. Preserve
current corpus inputs, requested deliverables and existing release history.

## Key restraints

- DO NOT modify installed Pi extensions, global skills or add or install dependencies
  without specific user authorization. Task execution, troubleshooting, and workflow
  recovery do not imply authorization.

- DO NOT add regression tests unless the user requests expanded test coverage.
  Running existing checks does not authorize adding tests.

- After project agent or skill Markdown edits, compact the changed text directly
  without weakening its contracts and run applicable existing checks.
