# Documentation operations

Repository Markdown uses native read, search, and edit tools; the harness exposes no
Markdown transport. Read [docs/INDEX.md](../INDEX.md) first. Domain facts, change
planning, and source acceptance remain with their owners.

## Working scope

Edit existing canonical repository-relative authored `.md` files only when the
parent names them explicitly. Do not run an implicit whole-repository scan or edit by
default. Generated output, builds, installations, local inputs, scratch, sessions,
ledgers, and caches are not authored truth. Maintained guides such as
`toolchains/README.md` remain eligible when explicitly scoped. Authored skills live
in `.agents/skills/`; within `.pi/`, only authored agents qualify. Pi discovers the
same skills through `.pi/skills/` symlinks. The emulator skill is owned by the
[fork](pcsx-redux-agentic.md#skill-installation) and linked into this project. Do not
replace aliases with copied bodies. Other authored Markdown, including root and
agent files, requires explicit scope; read access is not edit approval. Preserve
unrelated dirty work, and never overwrite a concurrent change.

## Link and anchor checks

Check every local link and image destination against the containing Markdown
directory; a leading `/PATH` is repository-root-relative. Decode URL escaping and
entities; queries do not affect lookup. Check each fragment against target headings
using lowercase punctuation-stripped, space-to-hyphen slugs, plus explicit HTML IDs
and anchors. Report broken and unchecked counts; external URLs are reported but not
fetched or declared healthy. Inline links/images, reference definitions, autolinks,
and HTML `href`/`src` are in scope. Exclude fenced and indented code, code spans, and
HTML comments. Bare paths, code-path mentions, bare URLs, wiki links, and footnotes
are not inferred.

## Editing and compaction

Find each disputed fact's implementation, configuration, specification, or policy
owner before editing. Preserve historical context; analyzer prose and disposable
outputs are not reviewed truth. Follow placement and naming: game facts in
`docs/specs/`, agent/tooling contracts in `docs/agents/`, and scoped work in OpenSpec
changes.

Compact by removing redundant wording and linking to one authority, not by deleting
requirements, evidence gates, exceptions, dependencies, owners, stable IDs,
unresolved work, provenance, commands, links, or necessary examples. Read the whole
document first. A smaller byte count alone proves nothing; a justified no-op beats
information loss. Resolve affected links and index entries, run applicable existing
checks and `git diff --check`, and report actual edits, validation, and open
questions. Compact agent and skill Markdown directly without weakening contracts.

OpenSpec workflows own change artifacts and task acceptance. Ordinary Markdown
editing does not authorize task completion, source refactors, invented policy, or
domain approval.

## Ownership

`harness.context` owns role and target-qualified context profiles; shared confined
reads stay in `harness.common`. Repository Markdown is edited directly with native
tools. No Markdown transport, documentation command, or drift checker is provided;
link and anchor hygiene belongs to the editor. Markdown navigation indexes remain
the reading maps; installed Pi extensions and historical logs are not modified.

## Documentation placement and names

| Directory | Owns |
| --- | --- |
| `docs/agents/` | Agent/session policy, harness and CLI contracts, matching and evidence workflows |
| `docs/specs/` | BOF3 game knowledge: runtime behavior, binary formats, layouts and target-specific evidence |
| `openspec/changes/` | Local scoped work, dependencies and acceptance status |
| `docs/reference/` | External research and leads, with provenance and authority limits |

Use lowercase kebab-case Markdown filenames; `INDEX.md` and `README.md` are
navigation exceptions. Preserve externally sourced filenames where provenance
requires them. Update owning and root indexes plus all path references when moving a
document. Split mixed tooling/game topics rather than duplicating owners.
