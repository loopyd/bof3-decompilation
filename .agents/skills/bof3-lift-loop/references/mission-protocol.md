# Mission and recovery protocol

## Roles and retries

The coordinator schedules and resumes only. The ten target-disjoint lift lanes
own implementation, recovery, drift checks, integration, verification and
restoration of their own targets; a separate assigned serialized writer lane
owns authorized shared changes and delivery, and ordinary lanes run no Git.
Resume through the same canonical `resumeQueue`, `inspectRecovery` and
`importPartials` fields.

A prior unresolved row rejoins the ordinary lift queue once automatically,
resuming from the inspected state rather than replaying it. A further retry
requires `retryLanes: [{selector, evidence}]` naming the changed evidence.
Each lane files one report per run. A partial handoff stores only the changed
best source under the existing `-attempt-N/<source_path>` path, reusing an
unchanged snapshot path as is; the cumulative ledger appears once in the
current report and no `report.json` copies are kept. Preflight is streamed,
not saved. Keep scratch in a disposable lane-specific directory and retain
pins and native receipts.

## Freeze the handoff

Freeze a finite queue and the fields below before delegation; count each launch
before issuing it. Preserve prior history and selected membership.
Keep queue status in the active session/selected plan. Use owner artifacts as
evidence, never a campaign database.

| Field | Required |
| --- | --- |
| Identity | Unique mission/stage, target-qualified selector or opportunity ID, complete membership/consumers |
| Route | One skill, explicit mode, predecessor results and dependencies |
| Scope | Read/write role, exact paths, shared inputs/exclusions, adopted dirty baseline |
| Evidence | Original bytes/load/layout; source/map/index/report pins; reviewed prerequisites |
| History | Cumulative commands/attempts/outcomes, explicit gaps; delegation recorded before launch |
| Outcome | Checks, acceptance/no-op evidence, rollback authority, stop conditions |

Bind each result to the actual session/tool handle, mission/selector, changed
paths/content pins, commands/outcomes, evidence, findings and proposed
`accepted|no-op|repair|blocked|deferred` disposition. Require independent review. Missing, stale, malformed or failed results block successors. Keep
unmeasured native outcomes `unverified`/null; exit zero alone proves no fidelity.

For frozen-five accounting, independently review the current input before passing
its external SHA-256 pin to `account_frozen_queue`. Preserve the original five
identities, routes, ten macro members, full consumer scope and semantic exclusions.
A matching hash proves integrity, not approval. Retain historical inputs unchanged;
never rebind old evidence or replace current owner verification with accounting.

## Tooling, stop and resume

Use deterministic owner helpers/CLIs. Read `$bof3-harness decomp diagnose`/`audit`
help and contracts before constructing pinned inputs; they only capture/check
bounded missions. Use local compiler subprocesses and existing supervision, never
model subprocesses. Keep active transaction inputs pinned.

Before native baseline compilation, follow
`$bof3-re`.
On a known i386/SIGSYS host, require a reviewed native check in an authorized lane.
Missing approval blocks gates; report unverified within selected scope. Do not
repeat the sandbox build or change policy.

After an observation timeout, poll the same real handle. Stored PID, elapsed time,
files or free lease never prove termination. After interruption, retain
POST/PRE/evidence/consumption and establish writer termination/exclusion before
owner recovery inspection and approval. Do not blindly reapply or restore unrelated
work. If the host handle is missing, inspect state and report the blocker; do not
recreate it through CLI.

On a genuine blocker or reviewed terminal disposition, close actual handles and
hand off unfinished work without shrinking the goal. Completion requires whole-game coverage,
1:1 fidelity, human semantic naming/type/macro acceptance, all supplied
queue/milestone obligations and real
recovery/parallel-stage evidence. Tool availability, fixtures, green tests, one
exact function or fully accounted blocked queue cannot prove completion.
