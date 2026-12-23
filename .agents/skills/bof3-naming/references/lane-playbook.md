# Naming playbook

## Contents

- [Choose a route](#choose-a-route)
- [Audit and investigate](#audit-and-investigate)
- [Apply an already-exact lane](#apply-an-already-exact-lane)
- [Rename identities](#rename-identities)
- [Verify and hand off](#verify-and-hand-off)
- [Arguments and locals](#arguments-and-locals)
- [Source relocation](#source-relocation)
- [Retained-lift cosmetics](#retained-lift-cosmetics)
- [Migration drafts and wider checks](#migration-drafts-and-wider-checks)

## Choose a route

Read [rules](rules.md) before evidence or edits, plus the shared
[target contract](../../bof3-re/references/target-contract.md) and
[editing and recovery](../../bof3-re/references/editing-recovery.md).

| Request | First repository command and next step |
| --- | --- |
| Worker `audit-target TARGET` | Reuse the [role prefill](../../bof3-harness/references/context.md#context), then follow [audit](#audit-and-investigate). |
| Worker `apply TARGET SELECTOR...`, or an already-exact naming lane | Reuse the [role prefill](../../bof3-harness/references/context.md#context), then follow [exact lane](#apply-an-already-exact-lane). |
| Direct naming investigation | Run [$bof3-harness `naming`](../../bof3-harness/references/naming.md#naming), then follow [investigation](#audit-and-investigate). |
| Authorized symbol, type-name or repair transaction | Use its canonical cleanup request, then [rename identities](#rename-identities). Representation changes belong to types. |
| Argument or local rename | Follow [arguments and locals](#arguments-and-locals). |
| Explicit source move | Follow [source relocation](#source-relocation). |
| Explicit retained-lift cosmetics | Follow [retained-lift cosmetics](#retained-lift-cosmetics). |

For cleanup requests, copy the canonical mode, target, selectors and report path
from the caller or router. Read the selected naming body and direct references
once. If a required input is missing or contradicts the selected route, ask the
parent before discovery. The worker handles audit/apply only; other rows describe
skill operations for the owning session, not extra worker authority.

If a read returns a shortened preview or retrieval pointer such as `ctx_search`,
use bounded offset/limit reads of the same named file. If those remain unreadable,
report the path and tool response to the parent. A shortened tool response is not
evidence that repository files are damaged and does not call for directory probes.

## Audit and investigate

1. For an audit, require exactly one selected skill, `bof3-naming`, in audit mode.
   Run [$bof3-harness `naming`](../../bof3-harness/references/naming.md#naming) with the target and report tokens
   from the frozen request. Check freshness before reusing completed evidence.
   Keep row limits, full-report validation and unresolved shards explicit.
2. Inspect [$bof3-harness `naming`](../../bof3-harness/references/naming.md#naming). `--limit` limits display only.
   Use `--kind symbols`, `references`, `identifiers`, `files` or `all` for the
   selected question. Unsupported syntax and missing inputs remain blockers.
3. Resolve target-qualified metadata and reviewed boundaries. Trace original
   instructions, branches, callers, fields and consumers. For data, establish
   section, extent, element width, initializer/runtime use and ownership separately.
   Record what each observation proves and what remains unknown.
4. For authorized duplicate-set work, inspect `duplicate_groups` and
   `duplicate_members` using `reviewed_sha256` and `reviewed_size`. Compare complete
   reviewed bytes before adopting a named member's role. Give each affected target
   its parent-pinned decision and verify each contribution; keep files separate.
5. Return evidenced names or unresolved rows with the next bounded question.
   Preserve queue order and deferral reasons in the owning change or campaign.
   An audit reports audited/no-change/blocked, evidence paths/hashes, actual
   validation, changed evidence files and gaps. It applies no identities.

Use [$bof3-harness `analysis query`](../../bof3-harness/references/analysis.md#query) only for a named evidence gap with fresh inputs.
Use automatic refresh for stale analysis outside pinned transactions. If readiness
reports staleness, run `analysis index` and recheck. Failed recovery blocks reliance.

## Apply an already-exact lane

1. Run the naming-lane packet once with every supplied selector. Add each known
   canonical sibling as `--lead SELECTOR`; the workflow field is `namingLeads`.
   Save the packet to the caller's new path, for example:

   Request missing [naming evidence](../../bof3-harness/references/context.md#context) via JSON stdin.

2. Read the packet once in bounded sections. It supplies selected sources,
   ownership/member facts, own-byte words, direct references, shape pairs and
   commands. Header context follows literal local includes and emits declarations
   and complete macros with dependencies. Conditional alternatives remain labelled;
   the packet is lexical context, not a live measurement or semantic approval.
3. Reuse the supplied roster and live PRE check. Listings expose `records`; checks
   expose `records`, `findings`, `consumers` and `scope`. For a compact JSON roster
   and check summary without inline Python parsing, run
   `python3 .agents/skills/bof3-naming/scripts/naming-lane.py SELECTOR...` once with
   every supplied selector (`--no-check` reuses the supplied PRE). Use one
   `naming check TARGET SELECTOR...` call for combined verification and reserve
   `naming batch` for authorized batch plans. For a missing or stale
   measurement on an otherwise unblocked row, obtain one supported live check.
   A blocked alias/capture row stays stopped for the parent. Do not recover lift
   ledgers or earlier campaign reports; report any brief requesting that recovery
   as a contradiction before discovery.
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

Complete one row's dry run, inspection and apply before preparing the next row.
Rows share target configuration, so an earlier apply invalidates later PRE captures
made against that configuration. An invocation failure stops the sequence: send
the exact failed command, error/receipt path and prior successful receipt paths to
the parent. While stopped, read only the exact failed receipt if needed, then
contact the parent. Read-only help, listings and other diagnostics still need an
explicit continuation decision; they are not exceptions to the stop.
Reads required by an explicitly authorized continuation still apply.

1. Establish the selected live PRE. For an exact lane, start from the packet's
   named consumers; the dry run resolves additional declarations and callers.
   Inspect that finite plan before proposing any wider coverage. Do not search
   source or header trees to prepare a second consumer census. A missing edge
   stops the row for parent disposition. For a generic direct transaction,
   capture [$bof3-harness `naming`](../../bof3-harness/references/naming.md#naming) and the
   selected/consumer checks. An exact lane reuses its supplied PRE instead.
2. Inspect a fresh dry run of the row. It prints the complete plan and writes
   nothing:

   Use [$bof3-harness `naming`](../../bof3-harness/references/naming.md#naming).

3. Inspect `foreign`, `refused_foreign`, `refusals`, `inserts`, `renames` and the
   complete `edits` list. Account for identifiers, filenames, callers, declarations,
   Splat labels/`@source`, map rows, manifest claims and per-object compiler keys.
   A `BOF3_OBJFLAGS_` or `BOF3_OBJCOMPILER_` key must follow a moved file.
   Confirm full PRE bytes and safe identities for every planned path. A known raw
   caller alias missing from edits/PRE stops the row before apply. Ask the parent
   for supported capture and transaction coverage; keep it blocked until supplied.
4. Run the same row as one combined operation. It captures the full planned PRE
   bytes into `out/naming/TARGET/OLD-to-NEW/` before writing the owned surface:

   Use [$bof3-harness `naming`](../../bof3-harness/references/naming.md#naming).

5. Inspect the operation result, which the bundle keeps as `result.json`: proof,
   `owned_spelling_check` and every planned path's `files` entry under
   `pre_capture`. Resolve unreadable, unchecked, residual or missing coverage
   through the parent. Record unchanged consumer hashes and actual attempted
   commands. Keep every failed or superseded receipt distinct.

For an explicitly approved shared spelling, add `--with TARGET=OLD ...`; a member
already carrying the spelling is an anchor with no write. Inspect every member's
ownership. `--max-files N --max-targets N` changes size limits for single/`--with`
transactions only, not authority. Batch commands retain default limits.

For an authorized batch, [$bof3-harness `naming`](../../bof3-harness/references/naming.md#naming) previews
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

1. After all safe lane edits, save one combined selected check:

   Use [$bof3-harness `naming`](../../bof3-harness/references/naming.md#naming).

2. Inspect actual affected consumers and top-level status. Resolve transitive
   translation units for header edits and foreign consumers through their owners.
   Require complete, untruncated coverage before the gate.
3. Run the text-only gate from that check, with no positional selectors:

   Use [$bof3-harness `lift gate`](../../bof3-harness/references/lift.md#gate).

   The gate takes all function records, including discovered callers. It accepts
   neither `--json` nor `--output`. Check printed membership, unchanged bytes,
   exactness and metadata comparison status. Retain stderr notices for disposition.
   For grouped metadata skips, read each address-tagged source block and its
   saved check claim to compare `@source`, `@status`, `@match` and `@residual`.
   This is content inspection, not another asm-diff/build. If the block or claim
   cannot establish agreement, report the gap to the parent before any additional
   native command. Keep the gate's skip explicit; source inspection is not a
   successful gate metadata comparison.
4. If the naming-after-lift route makes no changes, reuse that still-current lift
   PASS and report the no-change reason without another build. For generic direct
   work, run the relevant symbols, Splat, build/native and
   header-consumer checks not already covered. Compare complete PRE/POST metrics,
   including retained partials. An exact lane does not repeat its successful gate
   merely to restate coverage.
5. For separately authorized retained-partial spelling edits, use the preservation
   branch below instead of treating an expected partial as an exact-gate pass.
   On a failed required gate, stop applied and preserve failed evidence for parent
   recovery. After an authorized cause fix, recheck affected gates before a successor.
   The parent performs whole-target comparison and independent review.
6. Return one JSON object with `lane`, `target`, `naming`, `gate`, `restored:false`
   and `results:[{selector,disposition,name,source_path,source_sha256,evidence}]`.
   `naming` is exactly one string: `"applied"`, `"no-change"`, `"deferred"` or
   `"blocked"`. Put counts, status detail and artifact paths in separate fields,
   not inside `naming`. `gate.verdict` is `"PASS"` or `"FAIL"`.
   Include every supplied selector, receipt paths, actual check status, commands,
   errors and unresolved gaps. Derive hashes and history from the saved artifacts.
   Generate each final file's byte count and SHA-256 from the same current byte
   read after all applies, not a PRE size paired with a POST digest. Keep PRE and
   final facts labelled separately. For each canonical citation, name its target,
   address and actual variant; a shared spelling does not make variants identical.
   Before writing a process claim such as "no search ran", compare it with actual
   commands already issued. Disclose a prohibited command even if its output was
   unused; a clean receipt cannot substantiate that negative process claim. If
   history is unavailable, state the limit instead of asserting absence.
   State applied/unchanged/blocked/verification-only separately. Optional Markdown
   points to the structured report. Leave final count/time measurement and Git to
   the parent.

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

Run the supported check with all authorized selectors:

Use [$bof3-harness `naming`](../../bof3-harness/references/naming.md#naming).
For shared-header consumers, add a `consumers` array to the same plan. Each entry
has a canonical `target` and an explicit list of target-qualified `selectors`.
Targets and selectors cannot repeat. An entry for the primary target must match
the CLI selectors. A consumer may use `selectors: []` only when guarded discovery
proves its affected closure contains support translation units and no authored
functions. This view records unverified companion builds, not a clean naming check.
Add `before_check` only when a saved complete check exists.
The primary target still requires its original check and owns every transaction;
consumer views do not turn that history into another target's transaction.

The check pins the complete manifest inventory, including empty branches. It
follows literal and forced C includes and inspects raw assembly and the guarded
compiler and maspsx output for every explicit source claim in PRE and POST.
Discovery does not run the assembler. It follows repository-relative `.include`
and `.incbin` operands from the assembler's working directory. It uses configured
GCC and starts maspsx without Python site hooks. Unsupported programs, syntax and
omitted consumers stop the check before matching. PRE uses captured bytes at
their nominal paths. Neither phase restores live sources. Without a saved check, the
receipt reports `computed-from-captured-header/current-pinned-consumer`. Saved
measurements, claims and findings must agree for selected records. Unrelated
records in a saved whole-target check do not expand the selection.

Every function must retain its complete linked image, effective profile, progress
metadata and mismatch result. Outcomes are `exact`, `preserved-partial` or
`preserved-progress-mismatch`. The last preserves an existing claim/live mismatch
but blocks delivery and earns no exact credit. Naming findings remain visible in
each target's check and in `delivery.blockers`. For shared-header checks, a
foreign naming lead blocks delivery only if its source was pinned by discovery,
is unchanged by the transaction and contains neither a transaction spelling nor
its raw function alias. The native consumer roster remains required.
Use [$bof3-harness `analysis query`](../../bof3-harness/references/analysis.md#query) or `symbol-tree SELECTOR`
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
the sandbox executable and is not portable across checkouts. [$bof3-harness `lift gate`](../../bof3-harness/references/lift.md#gate) remains
exact-only and is not claimed by this receipt. Target-wide symbols, layout and
existing delivery checks remain required separately.

After a config rename, refresh [$bof3-harness `analysis index`](../../bof3-harness/references/analysis.md#index) before another authorized
readiness/analysis query consumes that target. Report stale recipes explicitly.

## Arguments and locals

1. Run [$bof3-harness `naming`](../../bof3-harness/references/naming.md#naming) for qualified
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
   adopted it. Inspect [$bof3-harness `naming`](../../bof3-harness/references/naming.md#naming), claims,
   includes and compiler keys; capture owned PRE through shared recovery rules.
2. Validate metadata identity and destination subsystem. Move the complete set of
   sources/support/headers, claims, Splat C-boundary `@source`, include edges and
   compiler keys, preserving addresses and effective compiler/ordered flags.
3. Run [$bof3-harness `build`](../../bof3-harness/references/build.md#build). Verify the regenerated graph omits old paths and
   includes every manifest source. Run symbol checks, Splat and fresh asm-diff/
   byte-match for every touched selector, then obtain independent review.
4. Run [$bof3-harness `analysis readiness`](../../bof3-harness/references/analysis.md#readiness); if stale, automatically run one
   [$bof3-harness `analysis index`](../../bof3-harness/references/analysis.md#index) and require fresh readiness. Refresh per batch,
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
   [$bof3-harness `lift asm-diff`](../../bof3-harness/references/lift.md#asm-diff) and
   [$bof3-harness `lift byte-match`](../../bof3-harness/references/lift.md#byte-match) for every affected selector.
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
[$bof3-harness `naming`](../../bof3-harness/references/naming.md#naming); `--targets-file FILE` limits
targets. It uses one manifest generation across worker processes. This command is
not a discovery prerequisite for a selected naming lane.
