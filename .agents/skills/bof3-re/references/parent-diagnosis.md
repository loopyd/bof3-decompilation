# Parent diagnosis and retained audit

Read [native execution](native-execution.md) before either command.

## Diagnose existing C

`bof3_harness({"action":"decomp diagnose"})` via unchanged `scripts/mission.py diagnose` forwarding. Claimed lifts only; absent C follows first-source protocol. No edits, models, restoration, acceptance or campaign advancement.

Closed `bof3.lift-request/v1`: `schema`, canonical `selector`, `source`, sorted
unique `paths` of at most 12 entries, nonempty `task` at most 8 KiB,
current `adopted_baseline`, `capabilities:"mission-scoped-source-edit"`.
Potential write scope is not diagnosis write authority. Existing ownership must
match; shared source/header edits reject. Externally retain request digest.

Verify mission/index freshness, original span/PS-X header, source/config ownership, native inputs/tools/environment, workspace metadata and exact raw index. Stale analysis blocks; no refresh/repinning. Combined output cap 1 MiB per native command. Lease excludes cooperating writers only, not manual editors/prior workers.

Configure CMake/Ninja, remove selected object, confirm absence. Run full JSON asm-diff/byte-match. Validate schemas, identity, span, instruction-byte agreement and unchanged PRE/native inputs. Exact/valid partials remain diagnostics.

Require fresh direct-child output; reject existing unchanged. Retain mission/policy, started/spawn/terminal records, fsynced stdout/stderr and `bof3.lift-diagnosis/v1`. Hash all 23 input/native artifacts. Print only paths/pins/status. Keep PRE/source private and uncommitted. Preserve failures without claiming success. PID/free lease proves neither termination nor cleanup.

## Writer report

Two JSON fences, `json` mission then `acceptance-report`. Acceptance object has
exactly `pre_mission` with mission/baseline digests, `commands`, `attempts`, `risks`,
`retained_candidate` source path, `remaining_candidates`,
`snapshot_index_refresh_required`, `staged_index_changed`, `parent_restore_required`,
`matching_aid_approvals`. Commands/risks/candidates/approvals are lists; three flags
are booleans. Each ordered attempt has `order`, `diagnosis`, `change`, `command`,
`result`, `retained`, `reason`. Do not infer JSON from legacy prose. Parent compares
claims to measurement; parsing or byte equality never supplies semantic review.

## Audit retained candidate

After authorized edits and confirmed writer-tree termination, run `bof3_harness({"action":"decomp audit"})` via `scripts/mission.py audit` with unchanged arguments and original mission/policy/pins. Reject missing, failed, altered or legacy diagnosis lacking artifact coverage. Preserve retired writer/reviewer slots without upgrading proof. Fresh missions only at authorized checkpoints.

Maintain manifest/native input, index, unrelated workspace and source-directory guards. Defer index refresh to reported parent checkpoint after audit. Default `--proposal-format mission` validates measured report. Compiler unavailable → explicit `--proposal-format unmeasured`, writer `status:"unverified"`, `match_percent:null` and truthful attempts/paths/risks/flags. Never replace writer claim with parent measurement.

Read-only audit checks evidence/proposal around cold gates and emits `bof3.lift-audit/v3` with pins/artifacts/comparison. Compare against diagnosis only, not historical best or semantics. Lower instruction score or lost byte exactness requests parent restoration review, never restoration. Otherwise exact/partial stays `needs-independent-review`. Exit 0 doesn't accept consumers, aids, semantics or domain gates.

Fresh direct-child output only. Keep failures/candidates without retry, restore or acceptance authority. Parent records every invocation/outcome. Neither command runs model, repair scheduler or recovery loop.
