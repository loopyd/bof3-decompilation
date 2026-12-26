# Target-local lane protocol

## Selection

Assemble a wave with `$bof3-harness lift batch`. It returns
`{key, target, refs}` lanes over disjoint targets, ordered by surviving boundary
size, and applies the screens a per-target `$bof3-harness lift next` cannot: claimed
addresses, `div`/`break` traps, in-payload pointer-run heads and SDK-mapped
addresses. Validate every returned ref with `$bof3-harness lift m2c`
before the wave launches. Treat its `skipped` list as follow-ups rather than
candidates: `data_head` needs a boundary split under the target contract, and
`sdk_address` belongs to the combined SDK map. Pass `--exclude SELECTOR` for a
ref that only ever measured partial, so a closed dead end stops taking a lane.

A lane with a supplied selector does not re-select: it starts from that ref.

For admission, save the full `lift status` envelope and capture the harness exit
before filtering. A nonzero exit is not a clean baseline. Reconcile invalid rows
separately and retain quarantine evidence. Reuse the frozen baseline for queue
membership, not acceptance. Recheck changed targets and affected consumers;
reserve full status for baseline and final reconciliation. For handoffs record
selector, report key, exact paths and input hashes. Reuse inspections only on
matching inputs. Missing or changed inputs require fresh evidence; mandatory
final gates always run.

## Launch

Use [workflow file](../../../../.pi/workflows/bof3-lift-lanes.js), never a session-built
lane loop. Queue any number of uniquely keyed function items. Ten workers take
the earliest available item, skipping busy targets. Each runs its own stages;
reviewers default to medium thinking. No Git branches. Reserve one extra child slot
for the independent, serialized knowledge farmer.

```js
subagent_workflow({
  file: ".pi/workflows/bof3-lift-lanes.js",
  async: false,
  args: { harvestEvery: 10, lanes: [
    { key: "l1", target: "<TARGET>", refs: ["<DISC_ID>#<INDEX>@0xADDRESS"] },
    { key: "l2", target: "<TARGET>", kind: "partial",
      refs: ["<DISC_ID>#<INDEX>@0xADDRESS"] }
  ] },
  options: { globalConcurrencyLimit: 11, control: { activeNoticeAfterMs: 3600000 } }
})
```

Keep the parent turn active through the foreground workflow so successor launches
remain authorized. Never bypass or retry a post-stop refusal in the stopped turn.
Queue the whole inventory once. Resume with `args: { resumeQueue: true }` and the
first receipt's `details.missionId` as `options.missionId`. Never overlap invocations.
For recovery, inspect the checkpoint and affected selectors first. Compare live
source, target and compiler pins with retained evidence. Recheck changed members;
reserve full status for coverage gaps or final reconciliation. Preserve the baseline
and completed stages. Reconcile interrupted children and verify restoration before
readmission. `mission:false` is unsupported.
Returned does not mean exact. On `resumeQueue`, `inspectRecovery: true` lists
open work; pass a canonical `target@address` instead for one history. Import
prior `importPartials: [{lane, selector, report}]` with `inventory` path.
Recheck pins before edits. The coordinator schedules and resumes only; each lane
owns its own recovery, drift checks, integration, verification and restoration,
and files one report per lane. A prior unresolved row rejoins the ordinary lift
queue once automatically, resuming from the inspected checkpoint instead of a
replay; a further retry requires `retryLanes: [{selector, evidence}]` naming the
changed evidence. Without it, the row stays unresolved and does not run again. Each report carries the
history, residual, native gate and symbol evidence with pinned gate member
`gate`. `DIFFER` stays open. `MATCH` also requires `diff_check: 0`,
`match_percent: 100`, matching `source_sha256`, `symbols`, `review` and
`residual: "none"`. Require `pending:false` before writer-lane acceptance.

Raise the open-tool notice threshold on every batch: pass
`options: { control: { activeNoticeAfterMs: 3600000 } }`. The default is four
minutes, and a target gate routinely runs longer, so each lane fires
`needs_attention` control events while it is working normally. Every such event
starts a parent turn, and under a goal an undecided turn pauses the campaign.
With the threshold above the longest gate, only a real failure or a supervisor
request wakes the parent.

End every parent turn with a goal disposition, never prose alone. A saved `wait`
does not survive into a new turn: replying without `update_goal` leaves no
disposition and the goal pauses on the next checkpoint. After re-gating or
committing, save the next `wait` (or `ready`) in the same turn.

Pass `ledger` on a lane to hand it the closed shapes from earlier runs: an array of
`{shape, measured}` entries from the target's earlier reports.
Rows whose measurement is the same emitted class - same instruction and byte counts, same
first mismatch - are one closed class, not two experiments; the workflow collapses them
and reports the attempt count behind each class. Four rows of `42/46; 184->176` describe
one dead end, so assemble distinct measurements instead. The
brief then lists them as closed history the lane must not re-author or re-measure, and
requires it to say which shape it is deliberately not repeating. Assemble it before
launch; the workflow cannot read files.

Three lane kinds, one workflow. `kind: "naming"` is naming debt rather than lifting: the
function already matches, only its identity is open, so the lane runs one namer on the
lowest rung and no model rung is spent. Select those rows with
`$bof3-harness naming`, which reports each semantic name's token count,
length and violations; the name must satisfy the schema in
`$bof3-naming`. A naming lane reports
`naming-applied`, `naming-no-change`, `naming-deferred` or `naming-blocked`; it prefers
`$bof3-harness naming`, reading the printed plan
before the combined operation captures the full planned PRE bytes into its
`out/naming` evidence bundle and writes the owned surface. An applied rename keeps
the owning measurement or is restored.

Scope a naming lane to functions authored in its own target. A function whose body lives in
another target is also named in a shared prototype or macro, so a single-target rename forks
the name into two spellings; those rows are deferred with a fan-out inventory instead of
renamed. A selector must also be measured exact: renaming a partial proves nothing, because
the gate fails on a body nobody edited, so the lane reports it blocked for a lift instead.
Verify once per lane - one naming check and, only if something was edited, one gate
covering every selector - because a gate on a large target builds the whole target.

Edit `WORKFLOW_MODELS` in `.pi/workflows/bof3-lift-lanes.js` or override via
`args.stageModels` and item `stageModels` (item wins). Every selector accepts
`provider/model:thinking` or `{provider, model, thinking}`. `lift` also accepts
a ladder in JS. Other keys: `review`, `macroReview`, `repair`, `macro`, `naming`,
`namingDebt`, `undefinedSymbols`, and batch-only `harvest` and `performance`. Keep settings on resume.

The default ladder contains `{provider:"ninerouter",model:"qwen-combo",thinking:"medium"}`
then `{provider:"ninerouter",model:"qwen-combo",thinking:"medium"}`. `args.models` replaces
that list; `args.model` selects one entry. A lane's `models` replaces its ladder.
Entries accept objects with `provider`, `model` and `thinking`, or fully qualified
strings such as `ninerouter/qwen-combo:medium`. Lists may mix both forms. Strings
normalize to objects and require an explicit thinking suffix. Thinking is the union
`"off" | "minimal" | "low" | "medium" | "high" | "xhigh" | "max"`. Empty override
lists and malformed entries fail before launch. Dispatch uses Pi Subagents'
`provider/model:thinking` suffix, not a separate thinking argument.

A fresh lane starts on the first rung. A lane marked `kind: "partial"` starts on the
strongest rung because the cheap rung already produced its residual. Each later rung
reads the cumulative lane report and targets the recorded residual. Keep only
changed best sources under `-attempt-N/<source_path>`. Reuse unchanged snapshots.
Return `match_percent`, `source_path`, `source_sha256`, `snapshot_path`, `residual`
and `next_fix` per partial. Verify the snapshot and live source before editing.
Stop on drift or missing evidence. Never overwrite intervening work.

A 100% gate PASS ends the lift rung. Run at most five attempts per item, using
`repair` after the configured rungs. Review once after five nonmatches. A null
`next_fix` or a repeated proposal without `changed_evidence` on unchanged source
closes only that probe. Keep blocked items in the queue. Require independent
review for exact work. Each rung returns a compact `ledger` of the
shapes it measured, and the next rung, review and repair all inherit it. The ledger is
knowledge, not a spent budget: every shape on it is closed, and the receiving rung has
no fixed probe quota. Continue from each improved candidate. On a plateau, identify
the first divergent pass and require a distinct hypothesis before another sweep. Every `harvestEvery`
finished items (default 10), queue one harvest of verified exact lessons. Flush the
last short group at drain. Never delay lane refill for harvest. Report unresolved
bindings in `undefined_symbols`; the namer must establish ownership, scope and
reuse, then check consumers. Keep unresolved debt in the queue.

One disjoint target per lane. Lane writes target-owned `src/bof3/**`, owning header,
and target `splat.yaml`/`symbols.txt`/`target.toml`. Route shared headers,
config and layout changes to the authorized writer lane. Verify all consumers. The harness serializes index
refresh; a separate assigned serialized writer lane owns the naming baseline,
authorized shared changes and Git delivery. Report every shared-config change.
No ordinary lane, reviewer, namer or harvest child runs `git add`,
`git commit` or `git push`; only the writer lane commits the batch after
re-gating every selector. Preserve unrelated dirty work. Worst-first targets
`emi/etc/game/00`, `emi/battle/battle/15`, `emi/battle/battle/03` get fewer selectors.

Batch lane evidence before per-selector work: run
`python3 .agents/skills/bof3-lift-loop/scripts/lift-preflight.py SELECTOR...` once per
fresh lane. Stream the bundle without saving it. Keep
scratch in a disposable lane-specific directory and retain pins and native
receipts. It collapses, in one call, the lane
brief (payload_offset, carve_probe_range, data_table_probe, mission), the
`bin/objdump` disassembly of the carve range, an `analysis carve` attempt and a
`lift m2c` C seed. The bundle's carve_probe_range is your carve source; never
re-derive offsets from splat.yaml by hand, and never re-run the preflight for a
selector unless you edit its candidate. A carve or m2c error inside the bundle is
expected for an unwired gap, so wire the splat boundary first, then re-run m2c. Fall
back to `lane-brief.py` or `function-brief.py` alone only when the bundle is
unavailable, and run `python3 .agents/skills/bof3-naming/scripts/naming-lane.py
SELECTOR...` once per naming lane (`--no-check` reuses a supplied packet PRE). Use
`bin/harness lift gate --target TARGET SELECTORS...` for combined rechecks and
`bin/harness lift asm-compare TARGET@ADDRESS --context 3` for aligned mismatch rows.
Do not author ad hoc objdump/difflib or receipt JSON parser scripts. Use
`bin/objdump` for PSX/EMI disassembly; host `objdump` cannot decode MIPS ELF.
Work each selector to a gated candidate early: within about six discovery calls past
the preflight, write the best clean C to the lane source and run the live gate. The
gate's asm-diff and byte-match are the feedback loop, so iterate on the measured
mismatch instead of more probes, and spend at most two discovery calls per failed
step. The gate printing `no authored source` before the first write is the expected
baseline, not a defect. Do not call hindsight reflection or capture mid-lift unless
the bundle and the gate leave you genuinely blocked, and run `analysis index` or
`rz-project` only when the gate reports stale inputs - never speculatively, and never
wrap a harness call in a needless 900/1800 timeout.
Bounded repo-relative paths only: `find /`, home/tmp-wide scans, and searches
outside owned paths are prohibited. For a named harness defect, inspect
`tools/python/harness/`; report missing tools or paths to the parent instead of
searching the filesystem.

Harness resolves registry refs. Freeze supplied membership; report data/no-op/blocked
instead of substituting selectors. Parent chooses follow-up with `lift next TARGET`.
A gate that answers `no authored source` while the target's config changed means the lane
turned a row over without finishing it. Revert that target rather than keeping a
promotion nobody proved, and leave the boundary for a lane that can close it.

## Failure handling and redelivery

The workflow records one class for every non-exact lane termination:
`provider-exhausted` (retries exhausted on a provider 402/503), `timeout` (the budget
hit mid-authoring), `crash` (an early non-zero exit with no other evidence), or `stopped`
(the wave stopped before settlement) - evidence-first from recorded events, never a
transcript. A timed-out or stopped lane leaves a checkpoint receipt: its owned-path write
set, last reported verified state, and reported next step (or `reportUnavailable` when it
returned nothing). The workflow redelivers a failed target once, carrying that receipt in
the replacement's opening context; resume from the inspected state instead of re-deriving
it, verify its pins before editing, and never overwrite intervening work. A second failure
on the same target stops redelivery; a further retry requires
`retryLanes: [{selector, evidence}]` naming changed evidence, with no replay of
unchanged inputs.

Before treating a link failure as a matching problem, run
`source symbols preflight TARGET [--source PATH]`: it compiles the candidate and reports
external references the composed bindings do not resolve, so bind the missing `symbols.txt`
rows first. It is advisory - the lift gate's link stage stays authoritative. The gate's
normalize stage names each rewritten `symbols.txt` row; re-validate your bindings against
the canonical order it reports.

## Routing and evidence

- Explicit JSON `results`: one row per supplied selector, lane/target identity,
  final `gate.verdict`. Nested attempt statuses or narrative never trigger review.
  Missing/malformed/contradictory rows block. Same parser for initial and repaired
  results. Reviewer top-level `workflow: accepted|repair|blocked`; unknown blocks.
  Repair requires at least one authored partial row and each such row's `source_path`/`source_sha256` plus reviewer
  `repair:{lever,proposal_sha256,evidence_pins:[{path,sha256}]}`. Use stable eligible
  kebab-case lever, retained proposed source/shape hash and nonempty distinct-path
  evidence pins. Hashes are 64 lowercase hex. Missing/invalid identity blocks.
  Routing compares content pins; lane-native gates authenticate artifacts,
  eligibility, native fidelity and semantics. Preserve exact/data/no-op/blocked
  rows in membership/history; repair only authored partial candidates.
- Result rows carry `outcome` exact|partial|data|no-op|blocked; one row per supplied ref, including unchanged exact rows on repair. Gate PASS describes the final live gate; copy `input_generation` from the corresponding lift gate `result.members` entry (generation:true, json:true, decode_json:true); the target_inputs hash covers headers, maps and layout. Include input hashes for source, headers, map, manifest, Splat and compiler inputs used, plus inspection paths and selector-qualified gate results. Missing pins mean recheck, never inferred reuse. Evidence, naming, ordered attempts and lever consumption are other fields, never selector rows.
- Return `ledger:[{attempt:N,shape,measured,disposition:retained|reverted|superseded}]`: the compact history that travels to the next rung, review and repair; one short factual row per measured shape, including reverted ones.
- Runtime acceptance stays in separate fence; child `output:false`. Bound output
  files append notice that breaks strict JSON routing. Aggregate retains actual
  reports, run IDs and artifact references.
- Format failure: report-only retained-child probe, with no new lift. Saved-file validity/runtime attestation alone never proves routable output.
- Reuse one unpiped reverse prefill and original asm/bytes. `m2c`/`m2ctx` only for
  concrete gaps. Search target declarations, then bounded siblings; exclude
  generated/session trees.

## Lift and naming

**PsyCO - PsyQ SDK fast path.** When the preflight bundle reports
`psyq.sdk_external`, PsyCO has already identified the symbol from the stub's
`(trampoline, funcnum)` fingerprint - resolved from the bundled seed, no SDK map
required (the map is only a cross-check). The preflight's `psyq.psyco` carries
the settled `symbol`, `trampoline`, `funcnum` and raw `evidence`. The stub is a
dispatch trampoline: its `li/jr` body is SDK library code, never game code, so
it is never lifted and needs no c-segment source. A `psyq.sdk_external` selector
is a call-site gap, not a lift - resolve it at the caller. Follow the preflight's
`caller_work`: its `required_work` names the caller ("resolve caller X") and each
caller's `source_path`. Add the SDK prototype as an extern declaration in that
caller source (e.g. `extern int rand(void);` - the convention every other file
calling the symbol already uses), then wire and gate. The SDK symbol itself is a
linked thunk, not a lift: keep it an `asm` Splat segment (never `c`), and its
`lift gate` answering `no authored source` is the resolved linked disposition -
not a failure. Splat emits the thunk `.s`, the SDK slot `exact_sdk` line is the
byte evidence, and the call indexes as a `callee`. Do not re-derive identity,
lift the stub, or read `tools/python/harness/` source; these facts live here and
in the `psyco.py` docstring. An unresolved funcnum (no `symbol`) means append
`(trampoline, funcnum) -> symbol` to `config/psyco-seed.json` once settled, so
later lanes resolve it from the seed.

1. Before first edit, classify eligible levers (`$bof3-re`).
   Data-shaped bytes: `analysis data-candidates`. Fragment/head in another segment
   or bare `bin`: `analysis carve`, probe only; the writer lane owns layout. Byte-identical
   exact sibling: `$bof3-harness lift clone`. Clean-C shape alternatives: bounded `$bof3-harness lift sweep`.
   Revisit eligibility only on new evidence.
2. Prepare evidenced name/module plus filename/Splat/map/header/manifest agreement
   before first gate; the name must satisfy the schema in
   `$bof3-naming`. Unknown roles keep their raw
   `func_<ADDRESS>` placeholder with missing evidence.
3. Batch edited selectors in one `$bof3-harness lift gate`.
   One native measurement per selector yields instruction and byte comparisons;
   symbols/Splat once per target, internal race retries. No repeated checks on
   unchanged candidate. Keep existing-C pre-edit diagnosis and required companion/
   owned-diff checks.
4. Exact PASS skips lane reviewer. Non-exact goes to distinct reviewer for proposed
   solution and evidence-backed repair until acceptance, a genuine blocker or
   reviewed ladder exhaustion.
5. Naming mode after PASS confirms ownership agreement without rewriting correct
   source. Any later edit invalidates gate and requires another. Request missing
   naming evidence; never invent semantic roles.

## Knowledge harvest

Dispatch `bof3-knowledge-farmer` with completed exact lanes only. Serialize reference writes without delaying refill. The [harvest protocol](../../bof3-knowledge-farmer/references/protocol.md) owns evidence checks, the three-edit limit and the result format. Keep macro leads with the cleaner.

## Cumulative history

Record every writer command and outcome, including queries and failures. Pass the
full ordered attempt/lever ledger to review/repair, not report tails. Preserve
missing-history notes; gaps do not impose an execution allowance. Repeated
experiments require changed evidence explaining the expected effect. Routing keys
sorted selector/source hashes, lever, proposal hash and deduplicated evidence
hashes. Paths remain required in reports but do not key repetition. Identical
content blocks another repair; wording, copied paths, counters, rounds and ledgers
cannot bypass this.

Use `$bof3-harness lift sweep` for eligible shape alternatives, without call or variant quotas.
No per-variant diff loop or local compile/compare harness. Keep the owning compiler
and flags fixed; flag catalogs and compiler-variant batches are not lane rungs.
At a stall, follow compiler and runtime evidence (`$bof3-re`).
`$bof3-harness lift permute` still requires parent authorization. No lane `just check`,
`just check-all` or `just check-unit`. Retain best coherent partial and owned facts
for review; revert regressions. The owning lane restores its target; the writer
lane owns batch restoration.

## Recovery

The coordinator schedules and resumes only. The ten target-disjoint lift lanes
own implementation, recovery, drift checks, integration, verification and
restoration of their own targets; a separate assigned serialized writer lane
owns authorized shared changes and delivery. Ordinary lanes never run Git.

A resumed lane inspects the checkpoint and affected selectors first, compares
live source, target and compiler pins with retained evidence, and reconciles
against the inspected state instead of replaying. Hold drift and missing pins.
Review exact rows without probing. Fresh partial gates are reconciled against
source, target, inventory and history before re-admission, and the lane reruns
authoritative gates before returning. Preserve rejected inputs and reports.

Run `python3 .agents/skills/bof3-lift-loop/scripts/lane-packet.py SELECTOR`
once in the recovery lane. Keep stdout in private scratch for sweeps. An exact
`gate` needs review, not another probe. For partials read `gate`, `diff.first_mismatch`,
`diff.window` and `diff.compiler.passes` together. Name the missing fact before
another lookup. Diff bounds: 1–256 rows, 0–32 context. Check status, exit code,
detail and stderr before reading results. Exit 1 with measured DIFFER is not
an invocation failure. Exit 2 or absent evidence stops the probe.

Run `python3 .agents/skills/bof3-lift-loop/scripts/sweep-family.py PACKET BATCH VARIANTS... --probe-deadline UNIX`.
`--check-only` checks syntax, not native equivalence. `--retry-of ID` links retries.
The wrapper submits one text sweep without `json`, `decode_json` or `keep_best`. Check all
anchors, overlap, intermediate substitutions, member names and C89 scopes
before submitting controls and compatible combinations together. After a
failure fix the generator and submit only the corrected unscored tail. Retain
`sweep_batch`, response path and digest, carried count and retry ID. Separate
new scores from cumulative ledger length. A failed wrapper proves no ceiling.

## Performance checkpoint

Queue one function per lift item. Supply the parent session JSONL as `parentSession`.
Across missions carry `finishedFunctions` as `priorFinished` and the last cleared
`assessedThrough` plus `priorConfirmations` from `inspectConfirmations:true` on the same mission. The routine board lists `confirmationCheckpoints`. Every 50 finished lift items, including unresolved outcomes,
stop admission and run `bof3-performance` over the parent and child histories.
New recovery items count once. Rungs and naming-only items do not advance the count. On `performanceBlocked`,
inspect the report, fix every issue and verify each test before resuming the same
mission with `performanceConfirmation: {checkpoint: 50, confirmed: true, fixes:
[{id, change, test, evidence, passed: true}]}` using the actual checkpoint and
reported IDs. Never confirm missing evidence or failed checks. This confirmation
is separate from immutable queue inputs. A missing or invalid assessment blocks.

Foreground children must return `parent_decision` instead of waiting for a supervisor.
Resolve those decisions before readmission. `macros list` and `macros check` refresh
stale analysis or wait for the writer, then revalidate. Wait for the command. Never
accept stale evidence or defer refresh to the parent. Request `generation:true`
with `json:true` on `lift gate`; keep member fingerprints and native evidence.

## Serial batch close

After all lanes terminate, the assigned serialized writer lane regenerates Splat
for changed targets, refreshes index and builds only changed target objects with
`$bof3-harness build`.
Never full `$bof3-harness build` or `just build`. Verify every resolved/named
function compiles scoped and meets source-organization standard. Record `$bof3-harness lift status`
coverage delta; reconcile naming-baseline rows for newly introduced raw spellings.
Acceptance requires domain evidence. Batch counts never prove whole-game
closure.

## Macro handoff

For a staged campaign, close naming and lifting first. The writer lane refreshes stale inputs, then the coordinator assigns `bof3-macro` a `$bof3-macros`. Use the inclusive 90% search and ordinal siblings for discovery only. Require independent review and full native evidence before `bof3-cleaner` combines approved families with `$bof3-combiner`.

An invocation-only handoff applies an existing macro only when emitted instructions, index width, cell identities and statement order match an exact user.

Outcomes are `applied`, `no-match`, `candidate` and `blocked`. `applied` re-gates every
affected selector at 100% and needs the reviewer's acceptance; a
`blocked` stage stops the lane. A repeated shape with no macro owner is a `candidate`:
Pass `campaignState` on launch and resume. Reuse preflight coverage; only if absent run `python3 .agents/skills/bof3-macros/scripts/macro-coverage.py --state CAMPAIGN_STATE SELECTOR`. Record covered shapes without re-adjudication. Only first discoveries send members, measured shape and targets to the parent. After checkpointing, give `bof3-cleaner` the actual state path and originating lane for `$bof3-combiner` intake (`combiner-validate.py --state CAMPAIGN_STATE --lane LANE`). Rejected candidates stay recorded leads. Adjudication alone closes nothing. Invocation-only lanes never create macros, edit shared definitions or extract across targets.
