# Harness ownership

The harness lists current facts, checks mechanical consistency and runs bounded
native tools. Concern skills investigate, edit and review source, maps, layouts
and metadata directly. Start with the [documentation index](../INDEX.md) for the
skill and contract that own a request.

## Pi tool

Open Pi in this trusted repository. Pi discovers `.pi/extensions/bof3_harness/index.ts`. Use `/reload` after extension changes. Call `bof3_harness` directly. The examples below are tool arguments, not shell commands.

| Task | Arguments |
| --- | --- |
| List registry actions | `{"action":"catalog"}` |
| Inspect one action without running it | `{"action":"catalog","args":{"node":"lift gate"}}` |
| Prefill an assigned role once | `{"action":"context","args":{"role":"bof3-lifter"}}` |
| Query partials | `{"action":"lift status","args":{"state":"partial","limit":10}}` |
| Batch independent actions | `{"batch":[{"catalog":{"node":"naming"}},{"catalog":{"node":"macros"}}]}` |

Use one exact registry key per request. Passthrough nodes take `command` or `arguments` as shown by `catalog`. The Python dispatcher validates the ordered batch before execution. The tool returns one compact `ActionOutput` object for a single action and an ordered array for batches. Read `status`, `exit_code`, `result` and optional `error` and `logs`. A rejected batch returns one `invalid_request` error before running any action. Format switches are not accepted. Check errors and partial results before retrying; never replay a batch blindly. `details.output` retains the complete response if the text preview is clipped. Use selectors, pagination or an action's output file for large requests.

Project agents declare `subagentOnlyExtensions: ../extensions/bof3_harness` once. The entry point registers the tool and one `tool_call` hook through `policy.ts`. The hook selects policies by the leading `<active_agent>` tag from `pi-subagents`, not the requested context role. Pass additional `AgentPolicy` objects to `registerPolicies(pi, ...)` in `index.ts`. The lift boundary runs first. Each matching policy returns `undefined` to continue or a reason to block. The first denial wins. Lift, naming, macro, cleanup and review agents receive the lift policy. The writer can run authorized delivery checks but not Git status or push. Other roles skip the lift boundary. Untagged sessions, including the parent, skip all agent policies. Lift denials start with `[lift-policy]`. This checks tool inputs, not every subprocess operation. Recheck the tag after `pi-subagents` upgrades.

For ordinary single-selector partials the workflow supplies a `BOF3_PACKET_FIRST` assignment. Its `lift packet` call includes the role prefill, selector, snapshot directory and deadline. The child uses only `bof3_harness` for measurement. `source_text` omits comments; `source_page` reads bounded lines from the pinned source. A byte match enables `read` for the exact candidate and assigned source and `edit` for that source. Better nonmatching candidates stay in scratch unless the parent enables `retainImprovement:true` and a reviewed same-size improvement is selected through `findings.variant`. Recovery and multi-selector lanes retain their separate preflight rules. Pass its `sweep` request to `bof3_harness` with `args.variants` such as `[{"name":"ordering","edits":[{"start":8,"end":9,"replacement":"    sum = a + b;"}]}]`. Ranges are inclusive, one-based and refer to the original pinned lines. Review `suggested_variants` against the original instructions and source before measuring them. Compiler evidence suggests a probe, not semantic equivalence. `lift family` screens observable accesses and arithmetic and checks C89 syntax before native measurement. Inspect `preflight_rejections` separately from submitted native variants. To finish, use the returned `final_gate` request with `args.findings` for automatic reporting. Inspect the returned native verdict: a successfully measured partial is still a nonmatch.

The tool grants no extra authority. Keep assigned selectors, write boundaries, runtime limits, recovery and verification requirements. Use native `lift gate` evidence for matches. Role-specific skills own judgment and acceptance.

## Native first pass

For a partial campaign, call `lift batch` with `partial` (an array of unique selectors), `limit` and `probe_deadline`. Selection runs the native screen and returns workflow-ready `lanes`, `blocked` inputs and a `model_dispatches` count. Review blocked inputs separately. For a single partial, call `lift first-pass` with `selector` and a future Unix `probe_deadline`. Supply the result as the lane's `firstPass`. The harness tests supported variants without installing them. `exhausted` skips the model and leaves the selector unresolved. `review` requires independent verification of a measured improvement or existing exact. `needs-model` is actionable only for unsupported, rejected or novel probes; resolve input or deadline failures before dispatch. Keep each probe tied to the assigned selector’s current compiler evidence. Stop when the gate verifies a match or the lane reaches its limit. A useful residual must improve the pinned mismatch without worsening other aligned sites, size or matching counts.

`lift family` accepts `compose:true` with the previously measured `variants` after one complete batch. It compiles at most four independent pairs, not a second copy of each original probe. Incomplete instruction evidence is unknown, not zero. A native exact candidate goes to read-only review with pinned source, packet, response, report and candidate. Review does not install the candidate or count as acceptance.

Scratch screening uses one generation-pinned gate measurement for both status and instruction alignment. Use `lift asm-diff` with `function` and `stage_name: "diagnose"` to inspect a single unresolved selector. It compares `combine`, `greg` and `sched2` and returns hypotheses with instruction IDs and dump lines. An empty list means no supported pattern, not a match.

For a later compiler dump, use `lift asm-diff` with `function` and `stage_name` (for example, `combine`, `greg` or `sched2`). Follow `next_offset` for additional lines. Scratch packets retain the full instruction alignment for functions with at most 256 instructions per side without widening the model summary. `review_dispatches` counts native exact reviews within `model_dispatches`.

Use `lift batch` with `jobs` set to 2–4 to parallelize screening for up to 64 distinct targets with separate authored units. The default is serial.

`lift first-pass` and `lift batch` accept `budget` (1–64 proposals per selector), `explore_rate` (0–1, default 0) and `seed`. Without a budget the harness keeps the full original candidate set. With two or more slots the highest-ranked eligible proposal runs first. Other slots can sample a non-leading proposal without replacement. A single slot can explore instead of exploiting. The default keeps compiler-ranked order. Set a positive rate only for an explicit sampling experiment. Reproduce a draw with the recorded selector seed and identical eligible list. Batch seeds derive independent selector seeds. A batch reports work left by the budget in `pending`; a deferred candidate is not a failure.

`audit:true` authorizes one extra native measurement from eligible proposals deferred by the budget, when available. Compare `evidence.audit.score` with `best_selected` to check for a missed improvement. For periodic checks, use `lift batch` with `audit_every:N` instead of `audit:true`. Every Nth input selector gets one audit opportunity, regardless of worker order. Resume with `audit_offset` set to the previous `audit_next_offset`. The summary separates scheduled, selected and scored audits.

## Pi session queries

Supply only authorized paths under `.pi/sessions/`. Use timezone-qualified bounds, with `since` inclusive and `until` exclusive.

- `{"action":"pi ledger","args":{"parents":[".pi/sessions/PARENT.jsonl"],"until":"2026-12-28T00:00:00Z"}}` returns metrics for the parent and its children. Use `run` with child UUIDs to narrow the children, `children_only:true` to skip the parent, or `details:true` for individual sessions and the summary. Check `gaps` before comparing totals.
- `{"action":"pi search","args":{"parent":".pi/sessions/PARENT.jsonl","keyword":["lift","packet"],"limit":5}}` searches event metadata in the parent. Supply `run` to search only those children. Keywords match on the same ledger line. Use `match:"any"` for alternatives, `offset` to page. Exact and substring matches rank above approximate matches. Results identify files and line numbers, not conversation text.

- `pi aggregate` uses the `pi ledger` time window and requires explicit child `run` IDs. Use `children_only:true` to exclude the parent. Omit `group_by` for all dimensions, or select `agent`, `lane`, `selector`, `model`, `error_classification` or `campaign`. `campaign` labels the requested runs for this query only. Each session contributes once per dimension. Mixed values remain separate. Summed session spans are not concurrent wall time. `operations` reports per-operation counts, missing durations and nearest-rank p50/p95. `cache.hit_rate` measures session reuse, while `metrics.cache_read_rate` measures prompt token reuse. To compare two groups of children, set `children_only:true` and provide disjoint `run` and `baseline_run` lists within the same window. Deltas are current minus baseline.

`out/index/reverse.sqlite` is the only persistent harness database. It holds the analysis index, Pi event terms and metrics, status measurements, rename receipts and fingerprinted compiler outcomes. Rebuilding analysis replaces only its tables in a transaction. Do not delete the database to refresh analysis: that would discard the other domains' evidence. Compiler inspections use bounded lossless zlib compression. Unchanged files reuse indexed terms. Metrics also require an unchanged time window. A cache hit is not authorization to widen the session scope.

## Database maintenance

Run `just maintenance` or `{"action":"database maintenance","args":{}}` for a read-only report. Use `details:true` to include clean tables. For one model, use `database prune` with `model` set to the table name, or discover its `database prune-…` action through `catalog`. An uninitialized model scans zero tables.

For growth advice, pass the last report's `advice.logical_bytes` as `--previous-bytes`. The report flags growth of at least 25% and 16 MiB, recommends reviewing compaction when at least 10% and 16 MiB are free, and prioritizes pruning when at least 10% of any table is eligible. These thresholds are advisory. They never authorize changes.

Review the findings before applying. Request `vacuum:true` in the report to reclaim free pages. Select test namespaces or unregistered test tables explicitly with `test_target` or `test_table` arrays. The report lists candidates but never selects them by name alone. Keep all options unchanged and add `apply:true` and the returned `plan`. For example:

```sh
just maintenance --vacuum
just maintenance --vacuum --apply --plan TOKEN
```

A changed plan requires a new report. The command backs up the central store under `out/maintenance/`, removes exact duplicate rows and confirmed orphans, then checks integrity before committing. It preserves distinct histories and does not infer ownership from arbitrary filesystem paths. A scoped prune cannot silently cascade into another model. Compaction runs after commit. If `optimization_error` is present, check the report before retrying: the deletion already committed.

## Domain packages

All paths below are relative to `tools/python/harness/`.

| Package | Owns | Entry points |
| --- | --- | --- |
| `pi/` | Scoped ledger metrics and event search | `pi ledger`, `pi search`, `pi aggregate` |
| `naming/` | name grammar, spelling debt, source identifiers, map consistency and verified renames | `bin/harness naming list/check/rename` |
| `familiars/` | target-qualified calls, symbol relationships, sibling comparisons and consumer leads | `bin/harness analysis query call-graph/symbol-tree` |
| `types/` | declarations, representation facts, uses, storage leads and checks | `bin/harness types list/check` |
| `macros/` | definitions, uses, repetitions, original-byte leads and checks | `bin/harness macros list/check` |
| `combiner/` | current source members, relationships, effective profiles and checks | `bin/harness combiner list/check` |
| `decomp/` | metadata reports, lift inventories, pinned missions, diagnosis and audit | `bin/harness source metadata list/check`, `bin/harness decomp` |
| `match/` | individual/grouped native comparisons, result validation and disposable status cache | `bin/harness lift asm-diff`, `byte-match`, `status` |
| `build/` | compiler settings, native production, receipts, object inspection, prelude input, and hybrid payload delivery | `bin/harness build`, `build payload`, compiler adapters |
| `analysis/` | shared reverse index, cross-domain factual queries, and PsyQ signature/header/binding analysis | `bin/harness analysis index/query`, `bin/harness psyq` |
| `domain/` | manifests, target identity, binary/layout, source claims and declarations | imported by their consumers |
| `runtime/` | emulator staging, launch, completion and receipts | `bin/harness runtime` |
| `toolchain/` | pinned setup, native builds and installation verification | `bin/harness setup/doctor` |
| `common/` | shared CLI, digests, confined files, paths, processes and native safety | direct imports from the actual owner |

Package initializers are inert. Import the actual owner rather than a compatibility
facade. The cross-domain index is the derived analysis portion of the shared database. Index-dependent commands
refuse stale or missing facts; refresh explicitly with `bin/harness analysis index`.
List actions do not refresh indexes, compile or write reviewed files. Check actions
write only disposable native outputs. A display limit never reduces findings.

`domain.functions` parses complete attached function metadata and lexical ranges.
`domain.claims` resolves every member and rejects ambiguous ownership. Function
identity comes from the manifest, target-qualified address, maps and reviewed
layout. A filename or first-record fallback cannot identify a grouped member.
`common.lexicon` owns shared comment and literal masking.

`domain.declarations` and `domain.c_context` parse namespace-qualified entities
and their source occurrences. `types.representation` resolves explicit identity
aliases. Forward declarations retain provenance; pointer/array aliases do not
inherit pointee layout. Constraints retain contradictions and unknowns instead
of inventing layouts. Rebuild the versioned index when derivation changes.
Representation facts and storage leads do not establish semantic correctness.

`familiars` links call sites, suppliers, claims, declarations, aliases, siblings
and consumer leads without replacing the manifest, map, layout, compiler or
index owners. Parent edges identify an owner or supplier. Sibling edges describe
a reviewed comparison. Friend edges include calls and dependency leads. A name,
address or include match alone does not prove a foreign call, common ownership
or an active dependency. Check affected targets before accepting an edit.

## Foreign game-code residency

A caller target may declare `[[game_residency]]` for an original direct call.
Each row contains `caller_address` and `supplier_address`, a `context`,
`evidence` as a repository-relative JSON path under `config/`, and
`evidence_sha256`. The `caller` and `supplier` tables each contain `disc_id`,
`payload_sha256`, `load_address`, and `size`. The digest and size describe the
loaded bytes, excluding the PS-X EXE header. EMI identities name the shipped
archive entry. Both addresses must be aligned and contained in their images.

The reviewed JSON record has schema `bof3.game-residency/v1`. It repeats the
caller and supplier images, both addresses, and `context`. It records `method`
as `loader-review` or `runtime-review`, an `observation`, and the `review`
reference. Record actual reviewed evidence. Matching digests identify the
reviewed record and payloads; they do not validate the observation by themselves.

A named context applies only when the query selects it. Use `all-loads` only
when the evidence establishes the supplier for every load of the caller.
Source-wide rename propagation requires that stronger scope. An SDK space,
static companion call, same address, or duplicate bytes do not prove residency.
The call graph still requires an original transfer, reviewed entry, and caller
binding. Missing or stale evidence leaves a candidate unresolved; conflicting
evidence prevents confirmation. A confirmed call does not prove ABI equivalence.

## Function metadata

`bin/harness source metadata list TARGET [--limit N]` lists authored
function records and labels any cached measurement as fresh, stale or absent.
It does not compile sources or update the disposable status cache. The output
identifies truncation and retains findings for the complete selected target.

`bin/harness source metadata check TARGET [TARGET@0xADDRESS ...]`
compares current native results with the selected claims. Without selectors it
checks the selected target. Selecting a grouped function checks every member in
its source. Complete original-range equality is required for exact status.
Checks return 0 for passing coverage, 1 for findings or unavailable evidence,
and 2 for an invalid request. Both commands leave reviewed files unchanged.

The [reverse engineering skill](../../.agents/skills/bof3-re/references/metadata.md)
owns edits to `@source`, `@behavior`, `@status`, `@match` and `@residual`. Record a
successful match only after a current live byte gate passes, then check the edited
record. A cached result or authored status does not replace that live gate.

## Policy versus mechanism

The type, macro, combiner and metadata interfaces expose only `list` and `check`.
They provide no prepare, apply, rank-account, promotion or rollback protocol.
Naming adds one mechanical transaction, `bin/harness naming rename TARGET OLD
NEW`: the skill supplies both spellings, `--dry-run` prints every surface it
would rewrite (including the per-object compiler key in
`config/compiler/object-flags.cmake`), and the combined operation captures the
full planned PRE bytes into an `out/naming` evidence bundle, rewrites the owned
surface under the writer lease and proves each renamed selector against its
prior measurement. It
refuses a name that breaks the grammar in
[naming style](../../.agents/skills/bof3-naming/references/rules.md#name-schema), a
composed-map collision, a shared-map claim and any consumer outside the owning
target. Their concern skills own selection, semantic decisions, direct edits,
independent review and restoration through the shared
[editing and recovery contract](../../.agents/skills/bof3-re/references/editing-recovery.md).
Keep frozen campaign scope, partial-result constraints and unfinished duties in
the owning change or campaign. Historical reports remain history.

The read-only cleanup context router selects the skill for one canonical request:

| Request | Skill |
| --- | --- |
| `naming-opportunity TARGET ID` | `bof3-naming` |
| `type-opportunity TARGET ID` | `bof3-types` |
| `macro-opportunity TARGET ID` | `bof3-macros` |
| `combiner-opportunity TARGET ID` | `bof3-combiner` |

Run `bin/harness context <role>` once at startup. For cleanup evidence, pipe `[{"context":{"role":"cleanup","scope":["MODE","TARGET","ID"]}}]` to `bin/harness`, replacing `scope` with the required tokens. The router validates a known
target and printable opaque ID, retains that ID and loads the selected skill.
It neither queries opportunities nor grants edit authority. The skill must check
candidate existence, membership, freshness and the caller's scope. Canonical
re-derivation rejects inconsistent request fields or a different skill selection.
Identity forms such as `type TARGET OLD -> NEW` select naming; representation
refinement belongs to the type skill. Use `audit-target TARGET` for naming inspection. Cleanup context remains importable
under the entrypoint's stdlib-only `-S` bootstrap.

The harness never launches Codex or model processes. The
[lift-loop skill](../../.agents/skills/bof3-lift-loop/SKILL.md) uses active-session
missions and independent review. `decomp.diagnosis`, `audit`, `missions`, `scope`,
`gates`, `execution` and `evidence` retain their deterministic native gate duties.
`match.validation` validates actual comparison payloads, full ranges and pinned
partial baselines. Passing a payload check does not grant semantic acceptance.

## Native build and comparison

`build.compiler` resolves attached function settings, configured object overrides
and project defaults. Ordered compiler arguments remain significant. Grouped
sources require compatible effective settings for every member. The combiner
skill records PRE settings and checks that source movement preserves them.

`build.arguments`, `invocation`, `dispatch` and `driver` separate source operands,
forced includes, generated artifacts and compiler stages. Dispatch captures current
inputs and configured program observations, checks freshness and protects source
inputs from output collisions. `build.execution` records actual production edges;
`build.receipts` binds native products to that invocation. A producer receipt
proves provenance, never equality or permission to reuse a result.

`match.members` resolves current source ownership, attached records, complete
reviewed Splat ranges, original bytes, canonical map bindings and data placements.
`match.grouped` compiles the whole translation unit and compares every member at
its original placement. It rejects a differing neighbor when reporting an exact
member and rejects failed required initialized data even for partial members.
Unsupported BSS, computed jumps or placements remain unavailable. No external
preservation record or routing environment selects a different build path.
`match.images` captures immutable emitted code and reviewed initialized data
within live native guards. `build.payload` places those ranges in the shipped
file and delegates resident archive replacement to the Rust EMI owner.

`build.dependencies` captures literal transitive includes, forced inputs and
negative lookups. `build.programs`, `runtime` and `observations` describe bounded
configured tool inputs and runtime candidates. These observations do not prove
complete active preprocessing, imported Python code or effective compiler-backend
selection. See [native execution](../../.agents/skills/bof3-re/references/native-execution.md)
for retained closure limits, process bounds and cleanup obligations.

`common.process` owns supervised native execution. Unconfirmed cleanup propagates
`ProcessCleanupError` without another comparison, retry or fallback. `common.lease`
and the build writer owners serialize shared writes. `common.inputs`, `paths`,
`observation`, `directory`, `lookups` and related helpers retain confined reads,
identity checks, mutation watches and bounded directory observations. Endpoint
membership does not prove uninterrupted history.

`common.files`, `rename`, `artifacts` and `quarantine` retain guarded publication
and native output recovery. They are used by current build, runtime and lift
owners; they do not edit concern-owned source on a skill's behalf. Preserve failed
outputs until their owner establishes actual state. `common.git` and `workspace` support current mission and file/index safety. Raw index state and unrelated
dirty work remain outside a concern edit's restoration scope.

`domain.cache` owns complete manifest discovery and pass-local reuse. Each load
revalidates claims, including cache hits. Captured readers supply immutable samples;
those samples alone do not prove physical containment or freshness. Confined input
batches retain canonical paths, regular-file checks, linkage and exact contents.
Missing, empty, unreadable and malformed inputs remain distinct.

Ordinary `lift status` uses a disposable fingerprinted cache and batch-builds
eligible misses per target. It reloads ownership after builds and retains scoped
fallbacks. Grouped comparisons bypass ordinary cache and batch-object reuse.
A status summary is not acceptance evidence; use current live gates for acceptance.

## Hybrid game-file output

Build a complete shipped file with freshly compiled exact ranges and original
bytes for the remaining ranges:

```sh
bin/harness build payload exe/logo --output-dir out/payloads/logo
bin/harness build payload emi/etc/game/01 --output-dir out/payloads/game01
```

Each output directory must be new and under `out/`. The command uses existing
extracted originals, normalized target binaries and configured native tools.
Ordinary `bin/harness build TARGET` continues to produce objects.

`payload.bin` contains the whole original-based executable or resident entry.
Executable output retains its PS-X header. `report.json` records fresh source
comparisons, provenance, disjoint compiled and retained intervals, byte counts
and complete file equality. At least one nonempty compiled range must pass the
live byte comparison. Stored progress does not qualify a range; differing code
retains original bytes. A group contributes only when all members and placed
initialized data match. Invalid metadata, overlapping ownership and unsupported
required placement fail the operation.

For an EMI target, `archive.EMI` replaces the correct original entry through
the Rust EMI owner. Verification compares the entire archive and re-extracts
the selected slot into `entry.bin`. Original inputs remain unchanged. Failed
operations may retain diagnostics but do not publish `report.json`.
These are hybrid outputs; their compiled coverage does not imply a source-only
rebuild, disc-image mastering or runtime acceptance.

## Validation gates

Run focused existing tests for changed owners, Ruff and `just check`. `just check-all` also runs all Python units. Tests assert behavior
or parsed structure rather than literal skill prose. Report failed, skipped and
unavailable checks separately.

Use `bin/harness lift asm-diff` for instruction comparison and `lift byte-match`
for bytes. Exact acceptance requires equal sizes and every byte of the complete
reviewed original range, including required grouped members and data. Run required
Splat, binding, source and companion checks for the selected work.

Use `bin/harness source symbols check` after map edits and
`bin/harness source symbols normalize [TARGET] --write` when authorized. The
existing symbol baseline records reviewed raw-name debt; updating it requires
acceptance of that debt, not merely a failing check. Native checks, semantic review
and independent acceptance remain necessary after passing Python tests.
