# Target-local lane protocol

## Selection

Call `bof3_harness` directly after startup. Parent queries `lift status`
directly. Save full envelope and exit before filtering. Nonzero exit blocks clean
baseline. Quarantine invalid rows separately with evidence. Freeze membership,
not acceptance. Reuse inspections only on matching selector, report key, paths
and hashes. Recheck changed targets and affected consumers; reserve full status
for baseline, coverage gaps and final reconciliation. Never skip final gates.

- Fresh: `bof3_harness({"action":"lift batch"})` returns disjoint `{key, target, refs}` by
  surviving boundary size. Unlike single-target `lift next`, it screens claimed
  addresses, `div`/`break` traps, in-payload pointer-run heads and SDK addresses.
  Pass `exclude: SELECTOR` for partial-only refs. Validate each returned ref with
  `bof3_harness({"action":"lift m2c"})`. Follow up `skipped`: `data_head` needs target-owned
  boundary split; `sdk_address` belongs to combined SDK map.
- All partials: save `out/<campaign>/baseline.json`. Supply `allPartials: true`,
  fresh `campaign` matching `^[a-z0-9-]+$` and complete `selectors` array or
  whitespace-separated list (`^[a-z0-9_/-]+@[a-f0-9]{8}$` per ref). No saved
  queue, explicit `lanes` or push. Workers read only assigned baseline row.
- Supplied selector: no reselection. Harness resolves registry refs. Return
  data/no-op/blocked instead of substituting. Parent selects follow-ups with
  `lift next`. Give costly `emi/etc/game/00`, `emi/battle/battle/15` and
  `emi/battle/battle/03` fewer selectors.

## Launch

Queue full inventory once in [workflow file](../../../../.pi/workflows/bof3-lift-lanes.js).
Unique keys, one function per lift item. Ten dedicated lift slots take earliest
eligible items, skipping busy or held targets. Refill while support runs. Allow
separate support capacity (19 active chains total).
No Git branches, overlapping workflows or `mission:false`.

```js
subagent_workflow({
  file: ".pi/workflows/bof3-lift-lanes.js",
  async: false,
  args: { parentSession: "<PARENT_JSONL>", lanes: [
    { key: "l1", target: "<TARGET>", refs: ["<DISC_ID>#<INDEX>@0xADDRESS"] },
    { key: "l2", target: "<TARGET>", kind: "partial",
      refs: ["<DISC_ID>#<INDEX>@0xADDRESS"], ledger: [{shape: "<SHAPE>", measured: "<RESULT>"}] }
  ] },
  options: { globalConcurrencyLimit: 20, control: { activeNoticeAfterMs: 3600000 } }
})
```

Keep foreground parent turn active through launch and successors. Never bypass
or retry post-stop refusal in stopped turn. Set notice threshold above on every
batch: default four minutes can trigger `needs_attention` during normal gates.
With active goal, call `update_goal` every turn, including after re-gating or
commit. Save next `wait` or `ready` before returning; prior `wait` expires.
Foreground children return `parent_decision` instead of waiting. Resolve before
readmission.

### Models and attempts

`WORKFLOW_MODELS` supplies defaults. Override with `args.stageModels`, then item
`stageModels` (item wins). Keys: `lift`, `review`, `macroReview`, `repair`, `macro`,
`naming`, `namingDebt`, `undefinedSymbols`, `preview`; batch only `harvest`, `performance`.
Keep settings on resume. Use `ninerouter/qwen-combo:xhigh` for previews,
routine naming, knowledge harvest and performance checks. Use
`ninerouter/gpt-combo:medium` for all lift attempts, repairs, reviews, macro work, naming
debt, undefined symbols and delivery. `stageModels.lift` selects one model. `args.models`
replaces list, `args.model` selects one, lane `models` replaces its ladder.
Mix objects and `provider/model:thinking` strings (`ninerouter/qwen-combo:medium`).
Pi dispatch requires suffix, not separate argument. Levels: `off`, `minimal`,
`low`, `medium`, `high`, `xhigh`, `max`. Empty lists or malformed entries block launch.

Fresh and ordinary partials start on the first default rung. Explicit partial ladders, recovery, retained handoffs and all-partial campaigns start on the last rung. For a matched benchmark pass `singleAttempt:true` with ordinary partials and previews only. For adaptive comparisons set `attemptLimit:2` instead. These bounded packet benchmarks permit one scored sweep per attempt. Keep each final finding under 240 characters; return the generated result unchanged. Never escalate an incomplete or failed sweep. Benchmarks require a scored sweep to escalate. Check `retry.same_assembly` and the lane’s pinned measurements before proposing a new shape. Do not repeat a measured shape on unchanged inputs. A complete scored attempt may escalate with a distinct evidence-backed `next_fix` even if the first mismatch stays put. Set `sweepLimit` from 1 to 50 (default 50 native sweep batches per attempt, up to 250 across five attempts). A plateau closes only the tested hypothesis. Derive another from compiler evidence and continue inside the same packet until the sweep budget, deadline, review handoff or concrete blocker. Never repeat closed shapes. The model selects experiments from the loaded matching knowledge; no prescribed ladder. Compact partial receipts omit duplicate pins; the report retains full evidence. Each later attempt reads
cumulative report and targets recorded residual. Use `repair` after ladder, at
most five attempts per item. A 100% PASS ends lifting without a reviewer. After
five nonmatches review non-exact rows once. Null `next_fix` or a repeated proposal
on unchanged source without `changed_evidence` closes that probe. In full pinned
partial lanes, a verified nonmatch advances to independent reassessment even
with no open proposal or zero submissions. Use the remaining attempts to seek
new evidence, not to rerun closed probes. Report null if none is supported.
Other lanes require an open proposal to retry. No per-rung
probe quota or repair-round grant. Respect probe deadline and closeout window.

### Planned partial requests

For `BOF3_PLANNED`, use the assigned `lift packet` request with `experiment:{}`. Outside a lane, start with `lift first-pass` using `selector`, a future Unix `probe_deadline` and `experiment:{"limit":1}`. Inspect with `lift packet` using the same selector, deadline, returned `packet` and `experiment:{"offset":0}`. Page via `next_offset`. Submit `lift family` with that packet, deadline and `experiment:{"plan":"<plan>","candidates":["<identity>"]}` from the current response. Reinspect after every batch. To propose edits use `experiment.proposals` on inspection, not a raw sweep. Send only `origin:lifter`, `family`, `edits` and `hypothesis:{cause,target,line,stage,reason}`. A changed plan invalidates the old selection. An empty eligible pool requires a distinct supported proposal or a specific evidence blocker. Only the assigned final gate can close a live lane.

A `reviewable` proposal is not an eligible candidate. Request its digest via `lift packet` with the same selector, packet, deadline and `experiment:{"request_review":"<proposal digest>"}`. The workflow assigns `review-body` to a separate read-only reviewer and resumes the same attempt with its completed run ID. The harness verifies the packet, baseline, rendered body and decision before admitting any measurement. A changed standalone automatic integer requires `ranges` evidence for each local as well as arithmetic, access and control-flow review. The reviewer must establish the value range across every definition and use. Address-taken storage, pointer casts, memory-width and qualifier changes cannot use this exception. Blocked proposals stay excluded. Neither a reviewer ID alone nor a pre-measurement acceptance grants publication rights.

### Ownership and preflight

Workers alone run probes. Edit only target-owned `src/bof3/**`, owning header,
`splat.yaml`, `symbols.txt` and `target.toml`. Route shared `include/` naming/macro
edits, config, layout and naming baseline to authorized serialized writer. Check
all consumers. Harness serializes index refresh. No Git outside writer lane.
Use private disposable scratch under `out/`. After verification remove only own
disposable files. Record packet paths in the cumulative report. Keep `packet.json`,
`*.response.json`, pins and snapshots. Reuse the packet on retry only after a live
`final_gate` confirms selector and all generation pins. Use the new deadline.

For partial campaigns call `lift batch` with the `partial` selector array, `limit` and a future Unix `probe_deadline`. Use its `lanes` directly; selection runs the native first pass and fills `firstPass`. Reconcile `blocked` separately. For one selector, `lift first-pass` returns the same intake without a lane wrapper. Preserve `exhausted` as unresolved without a model launch. Send `review` to the parent for semantic and native checks. Do not count either as a completed lift. Model-only benchmarks omit this step and must disclose the different route.

Existing partial, first attempt or recovery: reconcile pins, then follow
[partial probes](../../bof3-re/SKILL.md#partial-probes). The packet supplies the
baseline gate. Do not run fresh-source preflight.

For a single selector, request `lift packet` with `selector` only. A verified `bof3-namer` result goes unchanged into lane `intake` for direct naming. Use `kind:"naming"` for selected debt and `namingPreview:true` for read-only inventory. Preview cannot claim resolution. A successful packet-first exact result also routes to naming. Recheck the live PRE before any edit; never reuse pre-macro hashes after a rewrite.

For an authorized single partial set `retainImprovement:true`. A gain goes to independent semantic review before publication. Only the reviewed candidate digest may be installed; a rejected candidate leaves the baseline intact. The next attempt rechecks the retained generation and snapshot. Choose `findings.variant` only from `sweep_batch.improved_candidates` after semantic review. The harness requires a strict percentage gain and equal original, baseline and candidate sizes. It snapshots the previous source, updates measured progress and re-gates. A retained partial remains open and never counts as exact. Omit the flag for read-only benchmarks.

For an unclaimed function, use the same packet. If `route` is `bof3-macro`, pass the result unchanged as the lane's `intake` to skip the lifter. `lift batch` includes eligible macro intakes. Reuse rechecks `macros packet`; extraction passes the pinned identity directly to `combiner extract`. Set `macroPreview:true` for a read-only native donor comparison, never lift credit. Set `combine:true` on an authorized lane or batch; lane `combine:false` opts out. Exact final gates may supply `macro_intake` with `post_lift:true`. Count the installed anchor once and preserve its source, claim and metadata. Shared writes queue in order. Only uniquely owned local naming packets outside a section writer’s complete owner set may overlap it. Extraction, merge and unknown ownership drain local work first. Inspect `dispatchMetrics.sharedOrder` and `disjointLocalLanes`. For extraction, run the returned `binding_request` before private proofs or anchor edits. For reuse, run any pinned macro `binding_request` before installation. Never infer a binding from an overlay address alone. After independent review, name the new target-local invocation and gate it before merging. A failed naming check blocks consolidation. When two lanes propose the same family, the later writer must reclassify against the promoted definition, verify its own bytes and use the reuse path. The separate merge and independent verification cover all installed members. To merge an already installed family directly, supply `combine:true`, one exact selector and its `definition` ID. Use `combinerPreview:true` instead for read-only inspection. Stop on unavailable evidence. If no intake was supplied, the fresh lifter returns a detected handoff before editing.

For `pendingPromotions`, confirm the prior writer stopped, inspect its run and retained files, then resume the same mission with `resumeQueue:true` and `resumePromotion:{lane,runId,stopped:true,evidence}`. The saved private review pins the two source hashes. `combiner resume-promotion` rechecks those proofs before edits or verifies a fully installed extraction for independent review. Partial writes and drift require reconciliation; never infer success or replay private writes.

Packet-first `route:lift` includes preflight. Read `preflight.path` only when present. Otherwise submit the candidate directly. Never search the catalog for shell or file tools. Stop if a required tool is unavailable.

Outside packet lanes, run `python3 .agents/skills/bof3-lift-loop/scripts/lift-preflight.py SELECTOR...` once. Bundle includes [lane-brief.py](../scripts/lane-brief.py)
(`payload_offset`, `carve_probe_range`, `data_table_probe`, `mission`),
`bin/objdump` disassembly and `lift m2c` seed. Reviewed boundaries use the full `reviewed_range`; only unreviewed gaps need `analysis carve`. Use supplied
range, never hand-compute from Splat. Only repeat preflight after candidate edit.
For unwired gaps expect carve/m2c errors: wire eligible boundary then rerun m2c.
Only if bundle unavailable use lane brief or `$bof3-re` function brief alone.

Reuse one unpiped reverse prefill and original asm/bytes. Use `m2c`/`m2ctx` only
for concrete gaps. Search target declarations then bounded siblings, excluding
generated/session trees. No `find /`, home/tmp-wide scans or searches outside
owned paths. Use `bof3_harness`. Never read or search harness source.
Report defects and missing tools or paths. Host `objdump` cannot decode MIPS ELF. No ad hoc disassembly, diff
or receipt JSON scripts.

## Failure handling and redelivery

Classify from stage events, not transcript: `provider-exhausted` (insufficient
balance, 429/502/503), `timeout`, `crash` (other failure), `stopped` (unsettled).
Inspect checkpoint receipt: owned paths, last verified state, next step or
`reportUnavailable`. Workflow redelivers non-naming infrastructure failures
once per target. Verify pins before edits. Never replay unchanged inputs or
overwrite intervening work. Further recovery follows [Recovery](#recovery).

Before diagnosing link mismatch, use `source symbols preflight` for target and
optional source. Bind unresolved externals in `symbols.txt`. Preflight advisory;
`lift gate` link stage authoritative. Revalidate rewritten rows in normalize order.

## Routing and evidence

Return explicit JSON `lane`, `target`, `results`. One unique row per supplied
`selector`, including unchanged exact rows on repair. Set `outcome` to `exact`,
`partial`, `data`, `no-op` or `blocked` and report final live `gate.verdict`.
Missing, malformed or contradictory rows block. Same parser on repair. Narrative,
nested attempts, evidence and naming are not selector rows. Only exact PASS or
`no-op` with PASS routes as exact; no-op does not prove a new match.

- Request `generation:true` on `lift gate`.
  Copy `input_generation` from matching `result.members` entry. Retain inspection
  paths, selector-qualified results and hashes for source, headers, map, manifest,
  Splat and compiler. Missing pins require recheck.
- Recovery/all-partials exact: `gate` needs `verdict: "PASS"`, `bytes: "MATCH"`,
  `exit_code: 0`, `diff_check: 0` and evidence starting `MATCH <selector> `.
  Require `score: 100`, `residual: "none"`, `symbols`, owned `source_path`,
  `source_sha256` equal to generation `source`, `target_inputs` and `compiler`
  (`v1:` prefix on compiler digest). Digests: 64 lowercase hex. `DIFFER` stays open.
- Partial: numeric `score` (0–100), `source_path` under `src/bof3/`
  ending `.c` without `..`, `source_sha256`, `snapshot_path`, `residual` and
  `next_fix` (null if no supported probe). Missing handoff blocks.
- Read-only reviewer returns top-level `workflow: accepted|repair|blocked`.
  Unknown blocks. Acceptance dispositions review only, never promotes partials.
  Repair needs authored partials, their source paths/hashes and
  `repair:{lever,proposal_sha256,evidence_pins:[{path,sha256}]}`. Require stable
  eligible kebab-case lever, retained proposal source/shape hash and nonempty
  distinct-path pins. No single-execution loop proposals. Valid proposal remains
  blocked for follow-up. Native gates authenticate artifacts, eligibility,
  fidelity and semantics, not routing hashes.
- Child `output:false`; bound files append notices that break strict JSON.
  Keep runtime acceptance in separate fence. Aggregate retains reports, run IDs
  and artifact refs. Format failure: report-only retained-child probe, no new lift.
  Valid file/runtime attestation alone cannot establish routable output.

## Lift and naming

Use the assigned `lift packet` for single-selector intake. An unclaimed `asm`
boundary routes to a lift or macro. A claimed `c` boundary routes to naming on
exact or supplies the measured partial. Stop on conflicting ownership. For
`route:lift`, supply `findings.fresh` with C89 `declarations`, `function` and a single-line `behavior`. The harness allocates an unused path and publishes the measured source, manifest and Splat row together. For both new and partial C, submit
findings to the returned `final_gate`. On terminal acknowledgement reply DONE. The extension forwards the result. A fresh native mismatch with a pinned snapshot and measured proposal admits one initial recovery sweep. Later attempts still require measured progress.
Never handwrite the automatic report or reconstruct pins.

**PsyCO.** [psyco.py](../scripts/psyco.py) supports `identify` and bounded `scan`.
`psyq.sdk_external` identifies an SDK `li/jr`
trampoline, not game code. Bundled seed resolves `(trampoline, funcnum)`;
SDK map only cross-checks. Use `psyq.psyco` fields `symbol`, `trampoline`,
`funcnum`, raw `evidence`. Never re-derive settled identities or inspect harness
source. For missing `symbol`, append `(trampoline, funcnum) -> symbol` to
`config/psyco-seed.json` through writer only after proof.

Follow `caller_work.required_work` and caller `source_path`. Declare extern
(e.g. `extern int rand(void);`) in caller, wire and gate. Keep thunk `asm`, never
`c`. Splat emits `.s`; `exact_sdk` proves bytes and call indexes as `callee`.
Thunk gate `no authored source` means resolved linked disposition, not failure.

1. Before editing classify `$bof3-re` levers. Data: `analysis data-candidates`.
   Fragment, cross-segment head or bare `bin`: `analysis carve` probe only.
   Byte-identical exact sibling: `bof3_harness({"action":"lift clone"})`. Route clean-C
   alternatives to `$bof3-re`. Revisit only on new evidence.
2. Diagnose existing C before edits. Align evidenced name/module, filename,
   Splat, map, header and manifest per `$bof3-naming`. Unknown role: retain
   `func_<ADDRESS>` and record missing evidence.
3. Aim for first clean C and live gate within about six discovery calls after
   preflight. Batch edited selectors in `bof3_harness({"action":"lift gate"})`. One native
   measurement per selector covers instruction and byte comparisons. Symbols/Splat
   once per target; gate retries races. Use `lift asm-compare` with `context: 3`
   for aligned mismatch rows. Preserve companion and owned-diff checks. Avoid
   repeated gates on unchanged candidates. Re-gate any subsequent edit.
4. Before writing, `no authored source` is expected. After config changes without
   proved promotion, restore owned target changes and leave boundary for follow-up.
   Use measured mismatch, not speculative discovery. Limit discovery to two calls
   per failed step. Reflect/capture mid-lift only if bundle and gate leave a real
   blocker. Run `analysis index` or `rz-project` only for stale gate inputs.
   Avoid needless 900/1800 timeouts.
5. Report `undefined_symbols`. Namer proves ownership, scope and reuse, verifies
   consumers and re-gates. Keep unresolved debt queued. After PASS confirm naming
   agreement without rewriting correct source or inventing roles.

`kind: "naming"`: one lowest-rung namer, no lift rung. Select measured exact
functions via `bof3_harness({"action":"naming"})` token counts, length and violations. Block
partials for lifting. Defer bodies authored elsewhere with fan-out inventory to
avoid splitting shared prototype/macro spellings. Run `$bof3-naming` once per
lane (`no_check: true` reuses packet PRE). Inspect printed plan before combined
operation captures full planned PRE bytes in `out/naming` and writes owned paths.
One `naming check` per lane; if edited, one gate covering all selectors. Preserve
owning measurement or restore. Report `naming-applied`, `naming-no-change`,
`naming-deferred` or `naming-blocked`.

## Matching knowledge

The workflow groups ten finished lanes at a time and flushes the remainder at close. One `bof3-knowledge-farmer` at a time merges and compacts lessons in [matching knowledge](../../bof3-re/references/matching-knowledge.md). Lifters do not maintain the reference. Skip empty groups, previews, naming-only work, uninstalled candidates and no-ops. Exact lessons require native evidence. Retained partials also require independent confirmation of the retained digest and remain explicitly partial.

Inspect `harvest` for run IDs and disposition. Resume pending groups with the queue. Reconcile a failed or interrupted writer against its actual edits before relaunch. The [publication protocol](../../bof3-knowledge-farmer/references/protocol.md) governs evidence and deduplication. No training or database ingestion.

## Cumulative history

Maintain one cumulative JSON report per lane at assigned path. No `report.json`
copies. Read before edits. Record every writer command/outcome including queries,
failures, history gaps, evidence pins, sweep totals, exact receipts and residuals.
Save only changed best partial C at `-attempt-N/<source_path>`. Reuse unchanged
snapshot path. Never overwrite prior snapshots.

Supply `ledger` before launch as `[{shape, measured}]` from prior reports;
workflow cannot read files. Same instruction/byte counts and first mismatch form
one closed class (four `42/46; 184->176` rows count as four attempts, one dead end).
Name the shape deliberately skipped. Return
`ledger:[{attempt:N,shape,measured,disposition:retained|reverted|superseded}]`
for every measured shape. Carry full ordered history through rungs, review and
repair. Gaps impose no allowance. Repetition requires changed evidence and expected
effect. Compare sorted selector/source hashes, lever, proposal hash and deduplicated
evidence hashes. Paths required but copied paths, wording, counters, rounds or
ledger changes cannot authorize identical content.

Resume from the best verified partial. Require a new `$bof3-re` hypothesis
at plateau. `lift permute` requires parent authorization. No lane `just check`,
`just check-all` or `just check-unit`. Preserve owned facts and revert regressions.

## Recovery

Resume with `args: { resumeQueue: true }`, original `details.missionId` as
`options.missionId`, no replacement lanes. `inspectRecovery: true` previews first
10 open rows; supply canonical `target@address` instead for one history. Import
`importPartials: [{lane, selector, report}]` with original measured `inventory`
path. Inspection/import launches nothing. Prior unresolved rows rejoin once
on resume unless marked `requiresEvidence`. Such rows and further retries need
`retryLanes: [{selector, evidence}]` with new evidence (1–512 characters).

Preserve baseline, completed stages, rejected inputs and reports. Reconcile
interrupted children, restoration, prior ledger and checkpoint against live
source, snapshot, target, compiler and inventory before readmission. Stop on
overlap, unexplained drift or missing pins. Verify exact evidence without new
probes. Route partials through [ownership and preflight](#ownership-and-preflight).
Require current authoritative gates before return.

Retain `sweep_batch`, response path/digest, carried count and retry ID.
Separate new scores from cumulative ledger length. Failure proves no ceiling.

## Performance checkpoint

Supply parent JSONL as `parentSession`. Across missions carry `finishedFunctions`
as `priorFinished`, last cleared `assessedThrough` and `priorConfirmations` from
`inspectConfirmations:true` on original mission. Board lists `confirmationCheckpoints`.
Every 50 finished lift items pause admission for `bof3-performance` over parent
and child histories. Count unresolved outcomes and new recovery items once,
not rungs or naming-only items. On `performanceBlocked`, fix every issue and
verify each test. Resume same mission with actual checkpoint and reported IDs:
`performanceConfirmation: {checkpoint: 50, confirmed: true, fixes: [{id, change, test, evidence, passed: true}]}`.
Keep confirmation separate from immutable inputs. Missing/invalid assessment
blocks. Never confirm failed tests or absent evidence.

## Serial batch close

After lanes terminate, serialized writer regenerates changed Splat, refreshes
index and uses `bof3_harness({"action":"build"})` only for changed target objects. Never full
`bof3_harness({"action":"build"})` or `just build`. Check scoped compilation and source
organization for each resolved/named function. Reconcile `bof3_harness({"action":"lift status"})`
delta against baseline and naming baseline against new raw spellings.

Independently verify retained changes, every selector's native gate, consumers,
symbols, metadata and applicable project/skill tests. No reviewer dispatch for
exact lifts. Writer owns batch restoration and commits verified changes only.
Preserve unrelated work. No push. All-partials delivery needs `remaining:0`,
`reconciled:true`, `checks:"passed"`, evidence, commits and `push:false`.
Require `pending:false` and domain evidence for acceptance, not batch counts.

## Macro handoff

Close naming and lifting before staged extraction. Writer refreshes stale inputs;
coordinator assigns `bof3-macro` via `$bof3-macros`. Wait for `macros list` and
`macros check` to refresh or wait for writer and revalidate. Never defer refresh
to parent. Inclusive 90% search and ordinal siblings serve discovery only. Require
independent review and full native evidence before `bof3-cleaner` combines
approved families via `$bof3-combiner`.

Invocation-only: match emitted instructions, index width, cell identities and
statement order against exact user. Never create macros, edit shared definitions
or extract across targets. Report `applied` (re-gate every affected selector at
100% and require macro reviewer acceptance), `no-match`, `blocked` (stop lane)
or `candidate` (repeated shape without owner).

Pass `campaignState` on launch and resume. Reuse preflight coverage or request
missing coverage via `$bof3-macros` with state and selector. Record covered shapes
without re-adjudication. Send parent only first discoveries: members, measured
shape and targets. After checkpoint give cleaner actual state path and originating
lane for combiner intake. Rejected candidates remain leads. Adjudication alone
closes nothing.
