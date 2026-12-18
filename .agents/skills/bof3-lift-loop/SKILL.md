---
name: bof3-lift-loop
description: Run or resume BOF3 lift, naming, type, macro and cleanup campaigns through active-session missions, target-local lanes and serialized shared writes.
metadata:
  compatibility: "Codex and Pi; BOF3 repository harness; Python 3.10+"
  author: BOF3
  version: "1.0.0"
  invocation: "$bof3-lift-loop"
  platform: BOF3
---

# BOF3 lift loop

Bind caller-supplied scope and evidence pins, never a named plan
file. Use this skill's branch references. Work toward 100% 1:1 human-readable BOF3
source with evidenced names, types, useful C89 macros and independent acceptance.
Finite missions bound work without shrinking that goal. Act in the current session.

## Session and ownership

- Inspect host capability, then delegate, observe and close with exposed session
  tools. Do not launch `codex`, model SDK/API, Pi runner or detached substitutes
  through shell, Python, MCP or wrappers. Workers must not add orchestration.
- If delegation is unavailable, inspect or run safe local tools. Do not invent
  worker IDs/parallelism or count self-review as independent review.
- All lift lanes use [canonical workflow](../../../.pi/workflows/bof3-lift-lanes.js).
  One disjoint target per lane. Serialize shared writes; preserve unrelated dirty
  work. Never discard/stage it to manufacture worktree isolation.
- Lane owns target sources, owning header and target `splat.yaml`/`symbols.txt`/
  `target.toml`. Parent owns shared headers, `config/splat.yaml`, index, audit/status
  caches, naming baseline and Git.
- Parent refreshes/reviews and feature commits have standing authority. Preserve
  frozen proofs; do not push, install, weaken permissions or retry after denial.
- Select `bof3-naming` or `psx-rizin` when relevant without repeated skill
  approval. Parent supplies bounded mode, paths and inputs. Domain, sandbox,
  evidence, independent-review and rollback gates remain binding.

## Mission protocol

Before delegation, read [mission and recovery protocol](references/mission-protocol.md)
for frozen handoffs, consumption, recovery and completion gates.

## Batch and lane protocol

Before selecting or launching lanes, read [lane protocol](references/lane-protocol.md).
Invoke the workflow with the exact registry refs and bounded concurrency.
Do not build a session lane loop. One combined target gate measures edited selectors;
exact PASS skips the lane reviewer, non-exact routes to review/repair.

Carry cumulative commands, attempts and outcomes through repairs. Record missing
history explicitly. Execution needs no allowance, call quota or repair-round grant.
Continue eligible evidence-backed work; stop on acceptance, a genuine blocker or
reviewed ladder exhaustion. Repeated experiments require changed evidence.

## Operator stages

Read the selected domain skill before its stage. Each stage must return an evidence-bound
disposition before successor starts.

1. **Reconcile.** Inspect dirty tree and real handles. Skip accepted work only after
   current owner verification. Uncertain application/cleanup stops guarded writes.
2. **Select/scout.** Freeze both kinds of opportunity: fresh target-qualified
   boundaries and existing partials that still carry a named residual. Exclude
   duplicates, accepted/owned work and unresolved shared effects; read independent
   inputs in parallel. Bulk template/carve/clean-C-requeue levers are measured
   exhausted. Fresh work comes from [bof3-harness `lift batch`](../bof3-harness/references/lift.md#batch),
   which returns disjoint lanes ordered by surviving boundary size and already
   applies the screens `lift next` applies per target: claimed addresses, `div`/`break`
   traps, in-payload pointer-run heads and SDK-mapped addresses. Its `skipped` reasons
   are follow-ups, not lanes: `data_head` needs a boundary split, `sdk_address` is
   already owned. Validate every returned ref with [bof3-harness `lift m2c`](../bof3-harness/references/lift.md#m2c) before the
   lane runs, and pass `--exclude SELECTOR` for refs that only ever measured partial so
   they stop consuming rounds. A single lane with a supplied selector still starts from
   [bof3-harness `lift next`](../bof3-harness/references/lift.md#next). A partial is selected from its measured `@status partial`
   source. Mark each partial lane `kind: "partial"` so it enters the workflow on the
   strong rung instead of relearning its own residual on the cheap one; its carried
   ledger closes the shapes already measured, and the strong rung gets its own attempts
   for the rest. Pass that ledger in when launching (`ledger: [{shape, measured}]`,
   assembled from the target's earlier reports): a lane that rediscovers a closed shape
   has wasted the round, and one that is told the closed set spends it on what is open.
   Allocation/ordering residuals mark measured clean-C ceiling, not spelling debt.
3. **Lift.** `$bof3-re`, one function, explicit paths, pre-edit diagnosis, clean C89,
   original-byte proof, truthful metadata and live gate. Verify original return ABI;
   decompiler return guesses prove nothing. Domain owner retains rollback gates.
4. **Review.** Distinct reviewer examines changed content, original instructions,
   calls/representation and scoped checks; generated validation artifacts only.
   Lane reviewer handles non-exact selectors only. Parent resolves unavailable
   native checks. Serial batch gate waits for all lanes to close.
5. **Name.** `$bof3-naming`; inspect current naming facts and apply evidenced edits within scope.
   Route existing naming debt through the same workflow with `kind: "naming"` lanes: they
   skip the lift ladder and go straight to the namer, which is what lets naming debt be
   requeued and resolved by this loop instead of a separate campaign.
   Reuse valid target evidence. Preserve storage/ABI/address identity. Exact lane
   confirms semantic name/module and filename/Splat/map/header/manifest agreement;
   edit requires renewed gate. Reviewer supplies missing naming evidence. Selected
   row success never replaces unfiltered `complete:true` or separate approval.
6. **Types.** `$bof3-types`; prove widths, signedness, fields, layout and ownership.
   Reviewed representations only. Shared promotion keeps private-proof/common-state
   gates. Unknown does not justify no-op.
7. **Macros.** `$bof3-macros`; pin instruction floor/top-N, require three uses minimum,
   size-first ranking and human value. Review evaluation count, side effects,
   precedence, conversions, aliasing, volatility and every consumer. Account
   extracted/rejected/deferred outcomes; never manufacture abstractions.
8. **Finalize.** Independent combined-source review, native/domain gates and current
   envelopes. Evidence-backed naming/type/macro no-ops only. Route docs repair to
   the active owning skill. Capture reusable residual class, decisive clean-C shape and measured
   before/after in lifting references, not per-function source annotations.
9. **Account/continue.** Accept only verified/reviewed scope. Account every member,
   preserve pins, refresh affected snapshots/index at safe checkpoints, requery
   consumers, commit owned accepted work, continue within selected scope. No push.

## Boundary conflicts blocking the index

On `conflicting function/global symbol: TARGET:NAME`, read
[boundary conflict protocol](references/boundary-conflicts.md) before probing or editing.
Do not skip refresh, rename away conflict or weaken index validation. Original-byte
classification, independent review and successful index refresh all required.

## Tooling, stop and resume

Read [mission and recovery protocol](references/mission-protocol.md#tooling-stop-and-resume)
before native execution, interruption recovery or continuation. Unmeasured results
remain `unverified`/null. Green tooling, one exact lift or accounted blocked queue
never proves whole-game completion.

Before native work read [execution contract](../bof3-re/references/native-execution.md).
Return tool count, wall time, method, actual handles and per-selector disposition.
Parent archives measurements; reusable directives belong in skill references.
