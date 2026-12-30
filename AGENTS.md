# AGENTS.md: BOF3

## Global skills contract

Global skills live in `~/.agents/skills`.  Route each request to its owner below.

| Request | Owner |
| --- | --- |
| Composing / modifying markdown, or document editing | `unslop` |
| Technical writing | `technical-writing` |
| Skill updates | `skill-master` |
| Any `SKILL.md`, or `references` markdown edit, request for token compaction, or agent optimization | `caveman` |
| Coding or planning | `solid` + `no-comments` |

Global skills are read-only; do not modify them.

## Local skills contract

Project skills live in `.agents/skills/`; `.pi/skills/` contains relative symlinks
for Pi. Keep one authored folder per skill.

Route each request to its owner below. Repository contracts and task-specific
authorization govern scope and acceptance. Skills and their references own the
operative rules. During authorized maintenance, extract useful knowledge into
relevant skill references. Caller-selected documents and change artifacts are task
inputs, not standing dependencies.

| Request | Owner |
| --- | --- |
| Lift, match, target/source/map/layout, duplicates | `bof3-re` |
| Harvest, compact and deduplicate verified matching lessons in `bof3-re/references/matching-knowledge.md` | `bof3-knowledge-farmer` |
| Autonomous campaign or resume | `bof3-lift-loop` |
| Pi session metrics and campaign performance checks | `bof3-performance` |
| Text corpus extraction, analysis, modification and tool refinement | `bof3-text` |
| Naming, identity, source identifiers | `bof3-naming` |
| Type representation / struct work | `bof3-types`|
| Macro opportunies / source deduplication | `bof3-macros` |
| Combining files into coherent units | `bof3-combiner` |
| Harness actions and registry discovery | `bof3_harness` tool: `{"action":"catalog"}` or `{"action":"catalog","args":{"node":"lift gate"}}` |
| Testing | `bof3-test` |
| Change planning / implementation | Shared `openspec-propose` , `openspec-apply-change`, `openspec-update-change` |
| Static PSX evidence / Behavioral & runtime PSX evidence | `psx-rizin` & `psx-emulator` |

## Tool calling rules

- Call `bof3_harness` with `{"action":"domain action","args":{}}` or `{"batch":[{"domain action":{}}]}`. A bare domain denotes a passthrough action. Skill examples name the tool, not a shell command. Use the assigned role prefill once. See [harness usage](docs/agents/harness.md).

- Work directly from user's request.
- Use repository-relative commands without `cd`.
- **No unbounded filesystem searches.** Never run `find /`, `find ~`, `/tmp` or home-wide scans, or recursive discovery from the repository root outside owned paths.
- Use bounded repo-relative paths; report missing tools or paths instead of searching the system.
- Never run recursive grep operations (`grep -r`, `grep -R`, `rg` or equivalents) over large parent directories. Search explicit files or narrow, owned subdirectories only
- Inspect starting dirty work and preserve unrelated changes
- Run applicable existing checks and resolve failures or unresolved blockers autonomously
- Domain-specific evidence remains intact
- Do not change file permissions or ownership
- Only toolchain setup may set executable bits needed to run toolchain binaries.
- Use OS-default permissions for new files; do not capture, check or restore permission bits in worflows.
- Preserve file-type, symlink, inode and hardlink safety checks.
- Await a called process instead of sleeping
- Keep a `sleep` in Bash at 30 seconds or less; when a build, test run, or workflow must finish, wait on it
- directly (a foreground call or `wait` on its PID) rather than polling in sleep loops.
- A long running operation is a profiling and performance optimization opportunity to chase.

## Delivery focus

Use current supported interfaces and formats. When replacing behavior, migrate its
callers and remove obsolete implementations, parsers, aliases, and fallback paths.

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
setup, usage, contracts, and lasting limitations. Include versions and numerical limits
when readers need them to use the product. Prefer a discovery command to a copied
inventory that changes with each release.

## Temporary files and logs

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

- DO NOT preserve backwards compatbility, introduce compatibility shims, or 
  choose legacy support implementation.



