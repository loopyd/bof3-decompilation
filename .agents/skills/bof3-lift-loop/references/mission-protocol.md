# Mission and recovery protocol

## Roles and retries

Parent queries inventory, schedules up to ten target-disjoint lanes and resumes.
Workers follow `$bof3-re` for matching and [partial probes](../../bof3-re/SKILL.md#partial-probes).
They own implementation, drift checks, recovery, integration, verification and restoration. Only assigned serialized writer handles shared
changes and Git delivery. See [lane protocol](lane-protocol.md) for `resumeQueue`,
`inspectRecovery`, `importPartials`, redelivery and changed-evidence retries.

## Freeze the handoff

Freeze finite membership and count each launch before dispatch. Track queue in
active session/selected plan. Use owner artifacts as evidence, not campaign storage.

| Field | Required |
| --- | --- |
| Identity | Unique mission/stage, target-qualified selector or opportunity ID, full membership/consumers |
| Route | One skill, mode, predecessor results, dependencies |
| Scope | Read/write role, exact paths, shared inputs/exclusions, adopted dirty baseline |
| Evidence | Original bytes/load/layout, source/map/index/report pins, reviewed prerequisites |
| History | Cumulative commands/attempts/outcomes, gaps, delegation |
| Outcome | Checks, acceptance/no-op proof, rollback authority, stop conditions |

Bind results to real session/tool handle, mission/selector, changed paths/content
pins, commands/outcomes, evidence, findings and `accepted|no-op|repair|blocked|deferred`.
Require applicable review. Missing, stale, malformed or failed results block successors.
Unmeasured native outcomes stay `unverified`/null. Exit zero alone proves no fidelity.

For frozen-five accounting, independently review current input before supplying
its external SHA-256 pin to `account_frozen_queue`. Preserve five identities,
routes, ten macro members, all consumers and semantic exclusions. Keep historical
inputs unchanged. Never rebind evidence. Hashes prove integrity, not approval;
accounting cannot replace current owner verification.

## Tooling, stop and resume

Use deterministic owner helpers/CLIs, local compiler subprocesses and existing
supervision. No model subprocesses. Read `bof3_harness({"action":"decomp diagnose"})`/`audit`
help and contracts before pinning transaction inputs. They only capture/check
bounded missions. On known i386/SIGSYS hosts require reviewed native checks in
an authorized lane. Without approval block gates and report scope unverified.
Never repeat sandbox build or change policy.

After observation timeout poll the same handle. PID, elapsed time, files and free
lease cannot prove termination. After interruption retain POST/PRE/evidence/consumption.
Establish writer termination/exclusion before owner inspection and recovery approval.
Never blindly reapply or restore unrelated work. Missing handle: inspect state,
report blocker, never recreate via CLI.

On genuine blocker or reviewed terminal disposition close real handles and hand
off unfinished work without shrinking scope. Completion requires whole-game
coverage, 1:1 fidelity, human semantic naming/type/macro acceptance, all supplied
queue/milestone obligations and real recovery/parallel-stage evidence. Tools,
fixtures, green tests, one exact lift or fully accounted blocked queue cannot prove it.
