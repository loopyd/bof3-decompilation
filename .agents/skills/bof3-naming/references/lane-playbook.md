# Naming playbook

## Contents

- [Naming playbook](#naming-playbook)
  - [Contents](#contents)
  - [Choose a route](#choose-a-route)
  - [Audit and investigate](#audit-and-investigate)
  - [Apply an already-exact lane](#apply-an-already-exact-lane)
  - [Rename identities](#rename-identities)
  - [Verify and hand off](#verify-and-hand-off)
    - [Retained-partial naming preservation](#retained-partial-naming-preservation)
  - [Arguments and locals](#arguments-and-locals)
  - [Source relocation](#source-relocation)
  - [Retained-lift cosmetics](#retained-lift-cosmetics)
  - [Migration drafts and wider checks](#migration-drafts-and-wider-checks)

## Choose a route

Read [rules](rules.md) before evidence or edits, plus the shared
`$bof3-re` references.

| Request | First repository command and next step |
| --- | --- |
| Worker `audit-target TARGET` | Reuse the `bof3_harness`, then follow [audit](#audit-and-investigate). |
| Worker `apply TARGET SELECTOR...`, or an already-exact naming lane | Reuse the `bof3_harness`, then follow [exact lane](#apply-an-already-exact-lane). |
| Direct naming investigation | Run `bof3_harness({"action":"naming"})`, then follow [investigation](#audit-and-investigate). |
| Authorized symbol, type-name or repair transaction | Use its canonical cleanup request, then [rename identities](#rename-identities). Representation changes belong to types. |
| Argument or local rename | Follow [arguments and locals](#arguments-and-locals). |
| Explicit source move | Follow [source relocation](#source-relocation). |
| Explicit retained-lift cosmetics | Follow [retained-lift cosmetics](#retained-lift-cosmetics). |

Copy canonical cleanup mode, target, selectors and report path from caller or router. Read selected body and direct references once. Before discovery ask parent about missing or conflicting inputs. Workers handle audit/apply only. Other routes belong to owning session.

For shortened previews or pointers like `ctx_search`, retry bounded offset/limit reads of same file. If unreadable, report path and tool response to parent. Do not infer damage or probe directories.

## Audit and investigate

1. Audit mode requires `bof3-naming` alone. Run `bof3_harness({"action":"naming"})` with frozen target and report tokens. Verify freshness before reuse. State row limits, full-report validation and unresolved shards.
2. Choose `--kind symbols`, `references`, `identifiers`, `files` or `all`. `--limit` affects display only. Unsupported syntax or missing inputs block work. Reserve `bof3_harness({"action":"analysis query"})` for named gaps with fresh inputs.
3. Apply [identity rules](rules.md#evidence-and-identity). Trace branches and fields. Record what each observation proves and leaves unknown.
4. For authorized duplicates inspect `duplicate_groups` and `duplicate_members` by `reviewed_sha256` and `reviewed_size`. Compare complete reviewed bytes before adopting a named role. Assign parent-pinned decisions per target. Verify each contribution. Keep files separate.
5. Return evidenced names or open questions. Preserve queue order and deferral reasons in owning change or campaign. Audit reports audited/no-change/blocked, evidence paths/hashes, actual validation, changed evidence files and gaps. Apply no identities.

## Apply an already-exact lane

1. For packet lanes call `bof3_harness({"action":"naming","args":{"command":"packet","target":"TARGET","selectors":["TARGET@ADDRESS"]}})` once. Inspect `sources`, `members`, `generation` and `requests`. Preview requires one complete page. Repeat the request with `generation` and `proposals` keyed by `kind:name` for every debt. Supply lower camelCase spellings or null. Correct rejected proposals once. Schema acceptance does not authorize edits. For live work follow `next_offset` with the same selectors until complete. Stop on generation or source drift. Recheck exact PRE with `lift gate` and `generation:true`. Distinguish mapped functions, raw references, arguments and locals. A lexical use is not ownership proof. Apply only authorized changes, verify every consumer, then report remaining debt. For expanded investigations outside packet lanes, run `python3 .agents/skills/bof3-naming/scripts/naming-lane.py SELECTOR...` once. `--lead SELECTOR` adds a canonical sibling. `namingLeads` are names, not selectors.
2. Read `sections` and `evidence`: sources, headers, map names, original words,
   references and shape pairs. Lexical leads prove neither activity nor semantics.
3. `--no-check` requires supplied PRE. Compare `source_members` hashes and pins.
   Reuse current PASS for justified no-change. For stale or missing measurements
   check unblocked selectors once. Never use `all:true` or `targets_file` in a lane.
   Alias/capture blocks or requests to recover ledgers or past reports go to parent.
4. Classify every selector. Measured exact authored rows can proceed. Non-exact rows
   remain blocked for the lift owner. Reference rows need their supplier and any
   parent-approved fan-out. Missing naming-list debt does not cancel an explicitly
   authorized selector.
5. Prove each proposed name from the complete own span and named consumers.
   Compare canonical source leads and licensed ordinal siblings. Read one additional
   named source, declaration, callee or bounded own-byte window only for a concrete
   gap. Request an unlisted sibling selector or unresolved contrast from the parent.
6. Use caller artifact paths, otherwise a new lane-local directory under `out/`.
   Use `check.json`, `gate.stdout.log`, `gate.stderr.log` and `report.json` within
   it. A combined rename keeps its receipt and full PRE copies in the
   harness-managed bundle `out/naming/TARGET/OLD-to-NEW/`. Reuse a parent-created
   directory as supplied, without an existence listing. Otherwise create that exact
   artifact directory before the first receipt command. The CLI opens `--output`
   exclusively but does not create its parent directory. Keep batch capture
   directories absent for `--capture-pre` to create. Exclusive creation resolves
   output collisions. Hash known paths directly; use bundle `renames`/`edits` as
   the allocated filename authority.
7. Follow [rename identities](#rename-identities) for each safe row, then run the
   combined [verification](#verify-and-hand-off) once for the lane. Keep the parent
   informed of blockers rather than enlarging the write set.

## Rename identities

Finish dry run, inspection and apply per row before next PRE. Shared config edits invalidate later captures. On invocation failure stop. Read only exact failed receipt if needed. Send parent exact failed command, error/receipt path and prior successful receipts. Even help, listings and diagnostics require explicit continuation. Complete reads required by authorized continuation.

1. Reuse exact-lane packet PRE and named consumers. Dry run resolves additional declarations and callers. Inspect finite plan before proposing wider coverage. Never search source/header trees for another census. Missing edges stop row for parent disposition. For direct transactions capture `bof3_harness({"action":"naming"})` and selected/consumer checks.
2. Use `bof3_harness({"action":"naming"})` for fresh read-only dry run. Save complete plan.
3. Inspect `foreign`, `refused_foreign`, `refusals`, `inserts`, `renames` and all `edits` against [spelling invariants](rules.md#spelling-invariants). Move `BOF3_OBJFLAGS_` and `BOF3_OBJCOMPILER_` keys with files. Confirm [PRE and alias coverage](rules.md#evidence-retention-and-stopping).
4. Apply same row through `bof3_harness({"action":"naming"})` as one combined operation. Bundle captures full planned PRE before writes.
5. Inspect `result.json` proof, `owned_spelling_check` and each path's `pre_capture` `files` entry. Report unreadable, unchecked, residual or missing coverage to parent. Record unchanged consumer hashes and attempted commands. Keep failed or superseded receipts distinct.

For an explicitly approved shared spelling, add `--with TARGET=OLD ...`; a member
already carrying the spelling is an anchor with no write. Inspect every member's
ownership. `--max-files N --max-targets N` changes size limits for single/`--with`
transactions only, not authority. Batch commands retain default limits.

For an authorized batch, `bof3_harness({"action":"naming","args":{"command":"batch"}})` previews
`TARGET<TAB>OLD<TAB>NEW` rows or JSON `{target, old, new}` rows. Shared rows can carry
`new` and `members`. Use `{"target": "TARGET", "anchor": "NAME"}` to verify a
name without writing it. Save the preview with the exclusive output option.
Inspect it, then apply with `--apply --preview FILE`. The batch resolves all rows
against one PRE and rolls back together. Inspect each refusal. A changed plan
needs a new preview under the owning continuation decision.

For foreign edits, the combined rename captures PRE automatically; an authorized
batch captures with `--capture-pre`. Check the reviewed direct calls and their
`all-loads` evidence. The writer verifies the combined POST, including shared
headers, forced inputs, assembler reads and support storage. Inspect
`foreign_transaction` for preservation results and delivery blockers.

## Verify and hand off

1. After edits run `evidence.commands.check` once for combined `bof3_harness({"action":"naming","args":{"command":"check","target":"TARGET","selectors":["SELECTOR"]}})`. Replace `NEW_LANE` with
   the fresh lane directory in both check and gate.

2. Inspect actual affected consumers and top-level status. Resolve transitive
   translation units for header edits and foreign consumers through their owners.
   Require complete, untruncated coverage before the gate.
3. Run `evidence.commands.gate` from that receipt. No positional selectors.

   Check every member including discovered callers for unchanged bytes, exactness and metadata agreement. Keep stderr notices. For grouped skips compare each address-tagged block to saved claim for `@source`, `@status`, `@match` and `@residual`. Report skips explicitly. Content inspection cannot count as gate metadata comparison. If inconclusive, notify parent before further native commands.
4. For unchanged naming-after-lift reuse current lift PASS and explain no-op. Never rerun successful exact gates to restate coverage. For direct work run uncovered symbols, Splat, build/native and header-consumer checks. Compare full PRE/POST metrics including retained partials.
5. Use preservation branch below for authorized retained partials. Follow [failure rules](rules.md#acceptance-and-recovery). After authorized cause fix recheck affected gates before successor.
6. Return one JSON object with `lane`, `target`, `naming`, `gate`, `restored:false`
   and `results:[{selector,disposition,name,source_path,source_sha256,evidence}]`.
   `naming` is exactly one string: `"applied"`, `"no-change"`, `"deferred"` or
   `"blocked"`. Put counts, status detail and artifact paths in separate fields,
   not inside `naming`. `gate.verdict` is `"PASS"` or `"FAIL"`.
   Include every supplied selector, receipt paths, actual checks, commands, errors and gaps. Derive hashes and history from saved artifacts. After all applies measure final byte count and SHA-256 from same current read. Label PRE and final facts separately. Cite canonical target, address and actual variant even for shared spellings.
   Verify process claims against issued commands. Disclose prohibited commands even with unused output. Clean receipts cannot prove absence. If history unavailable, state limit. Follow [reporting rules](rules.md#acceptance-and-recovery).

### Retained-partial naming preservation

Use this branch only with explicit authority for every affected partial. Stop at
partial consumer discovery before applying an exact-lane rename. Do not narrow
coverage, reconstruct partial bodies or promote their progress metadata.

Save a plan under `out/` naming the original complete naming check and every
successful combined-rename receipt in execution order:

```json
{
  "target": "emi/world03/area121/14",
  "before_check": "out/lane/pre-check.json",
  "transactions": [
    {"rename": "out/naming/TARGET/OLD-to-NEW/result.json"}
  ]
}
```

Run `bof3_harness({"action":"naming","args":{"command":"check","preserve_from":"PLAN"}})` with all authorized selectors.
For shared headers add `consumers` entries with canonical `target` and explicit target-qualified `selectors`. Never repeat targets or selectors. Match primary entry to CLI selectors. Allow `selectors: []` only if guarded discovery proves support units without authored functions. This records unverified companion builds, not clean checks. Add consumer `before_check` only for saved complete checks. Primary target requires original check and owns all transactions regardless of views.

Check pins complete manifest inventory including empty branches. For each explicit PRE/POST source claim it follows literal and forced C includes and inspects raw assembly and guarded compiler and maspsx output. Discovery follows repository-relative `.include` and `.incbin` from assembler working directory without running assembler. Use configured GCC and maspsx without Python site hooks. Unsupported programs, syntax or omitted consumers stop matching. PRE uses captured bytes at nominal paths. Neither phase restores live sources. Without saved check receipt reports `computed-from-captured-header/current-pinned-consumer`. Saved measurements, claims and findings must agree for selected records. Whole-target checks never widen selection.

Every function must retain its complete linked image, effective profile, progress
metadata and mismatch result. Outcomes are `exact`, `preserved-partial` or
`preserved-progress-mismatch`. The last preserves an existing claim/live mismatch
but blocks delivery and earns no exact credit. Naming findings remain visible in
each target's check and in `delivery.blockers`. For shared-header checks, a
foreign naming lead blocks delivery only if its source was pinned by discovery,
is unchanged by the transaction and contains neither a transaction spelling nor
its raw function alias. The native consumer roster remains required.
Use `bof3_harness({"action":"analysis query"})` or `symbol-tree SELECTOR`
for Familiars evidence when the scope permits foreign reads. Naming context
reports bounded owned call leads. Check omitted and unresolved edges before
using a report. Foreign spelling propagation requires reviewed `all-loads`
residency for the affected calls and retains the rename's native gates.
`preservation.passed` describes byte preservation; root `passed` follows
`delivery.passed`. Delivery findings exit 1 even when preservation succeeds;
errors exit 2. Missing captures, unavailable native results, truncated coverage,
omitted members or changed code fail preservation. Retain failed attempts.

The installed native sandbox is required. `--preserve-from` accepts only
target-local spelling edits and excludes foreign edits and raw-alias rewrites. Grouped sources
retain producer guards, profiles, dependencies and linked images even where
ordinary compiler inspection is unavailable. Affected units without authored
functions, including directly edited support units, report companion builds for
the affected phases. Build raw assembly in a fresh output tree or prove the object
was regenerated. An incremental target run that reuses the object does not count.
Pending builds block delivery. Evidence binds absolute checkout paths and
the sandbox executable and is not portable across checkouts. `bof3_harness({"action":"lift gate"})` remains
exact-only and is not claimed by this receipt. Target-wide symbols, layout and
existing delivery checks remain required separately.

Report stale recipes explicitly. Follow loader refresh rules after config renames.

## Arguments and locals

1. Run `bof3_harness({"action":"naming"})` for qualified
   declarations and use counts. Inspect unsupported declarators directly; report
   coverage gaps instead of treating lexical counts as proof.
2. Prove the identity from its definition, every use and original instructions.
   Check shadowing, macros, labels, members and scope against the rules.
3. Capture the owning unit and affected consumers through the shared editing
   contract, then replace only the evidenced local identity. Exclude `.`/`->`
   member selectors unless separately selected.
4. Check the complete translation unit and consumers, compare live PRE/POST and
   report unresolved roles. Preserve partial bodies and metadata unchanged.

## Source relocation

1. Select an explicit batch. Stop on modified candidate overlap unless the parent
   adopted it. Inspect `bof3_harness({"action":"naming"})`, claims,
   includes and compiler keys; capture owned PRE through shared recovery rules.
2. Validate metadata identity and destination subsystem. Move the complete set of
   sources/support/headers, claims, Splat C-boundary `@source`, include edges and
   compiler keys, preserving addresses and effective compiler/ordered flags.
3. Run `bof3_harness({"action":"build"})`. Verify the regenerated graph omits old paths and
   includes every manifest source. Run symbol checks, Splat and fresh asm-diff/
   byte-match for every touched selector, then obtain independent review.
4. Run `bof3_harness({"action":"analysis readiness"})`; if stale, automatically run one
   `bof3_harness({"action":"analysis index"})` and require fresh readiness. Refresh per batch,
   not per file. Remove obsolete paths only after all consumers migrate; prune
   confirmed empty, unclaimed directories, not unrelated ownership.
5. On failure, keep the batch applied and follow shared recovery before a successor.

## Retained-lift cosmetics

1. Preflight parsable function-level metadata and original identity before every
   rung. Follow the first applicable rung below, top-down; stop when it resolves
   the drift. Metadata corrections use their owning authority.
2. First inspect comment wording/dead links, then whitespace, then file-scope dead
   macros/externs with proven zero users. Use diff hygiene for these first three
   rungs; do not join/split declarations or macros.
3. Next consider an evidence-approved spelling transaction, token-identical
   declaration consolidation into its owning `internal.h`, or removal of a proven
   unused macro. Never simplify a surviving macro or remove a binding.
4. For these last three rungs, run live
   `bof3_harness({"action":"lift asm-diff"})` and
   `bof3_harness({"action":"lift byte-match"})` for every affected selector.
   Exact results need no first difference and byte-match exit zero. Retained
   partial spelling uses its separately approved unchanged-metric exception.
   A lift-body cosmetic failure reverts through the owning recovery procedure,
   rather than fixing forward.
5. As applicable, run symbols normalize/check, Splat, build, `git diff --check`
   and `git diff --cached --quiet` in the owning session, not a no-Git worker.
   Regenerate path metadata through build and verify current manifest sources.
   Resolve documentation links and stale claims without turning an audit into edits.

## Migration drafts and wider checks

For an authorized migration draft, strip trailing address and composed target
tokens, split camelCase and drop connectors `Then`, `And`, `When`, `Else`, `Also`,
`To`, `From`, `By`, `At`, `With`, `Of`, `For`, `The`, `A`, `An`, `In`, `On`, `As`,
`If`, `Or`, `Repeat`. Map the leading verb to a category:

| Verbs | Category |
| --- | --- |
| draw/render/fill/plot | `render` |
| call/invoke/dispatch | `call` |
| seed/set/clear/reset/advance/apply/update/store | `state` |
| find/get/scan/read/load/lookup | `query` |
| count/test/check/compare/is | `check` |
| init/create/build/alloc | `setup` |
| add/sub/mul/scale/clamp/lerp/shift | `math` |
| play/start/stop/sound | `audio` |
| write/print/text | `text` |
| table/index | `table` |

Otherwise keep the leading token. Retain the category and next three content
tokens in order. Flag a draft dropping at least three content tokens, colliding
inside its target or retaining fewer than two content words. Review may replace
a draft freely; the draft is never the naming decision.

For an explicitly authorized whole-tree check, use
`bof3_harness({"action":"naming"})`; `--targets-file FILE` limits
targets. It uses one manifest generation across worker processes. This command is
not a discovery prerequisite for a selected naming lane.
