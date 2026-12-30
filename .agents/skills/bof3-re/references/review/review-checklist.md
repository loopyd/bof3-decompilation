# Review checklist

Review assigned selector and scope only. Reuse startup `bof3_harness`. Request checklist, `sharing-nonmatches.md` or selector evidence through `bof3_harness` only if missing or stale.

## Scope rules

- Reuse executor brief/diff/rung ledger. Don't repeat search.
- Verify owning compiler and unchanged flags. No flag catalog or variant batches for review/exhaustion. Permuter requires opt-in, cited residual and parent authorization.
- Scoped `just check` (ruff, `bof3_harness({"action":"source symbols"})`, `validate_sources`) only for required repo gate. Never run `just check-all` or rebuild `brief`/m2c/Rizin/index without concrete finding.

Stop at first answered question.

## Review protocol

1. Run live selector `bof3_harness({"action":"lift asm-diff"})`/`bof3_harness({"action":"lift byte-match"})`.
2. Parse metadata.
3. Check banned aids.
4. Inspect writer-reported paths only. No `find -newermt`, repo-wide boundary/hygiene surveys or cross-transaction attribution.
5. Spot-check one payload.

Rebuild for determinism only on evidence. Check staging/orphan `linker.ld` only if claim depends on it. Return item/overall verdicts and consequential findings/repairs. Include experiments/proposals only when verdict requires.

## Verdict items

| # | Check | Requirement |
| --- | --- | --- |
| 1 | Exact claim | fresh `bof3_harness({"action":"lift byte-match"})` exits 0; `bof3_harness({"action":"lift status"})` cache supplies no acceptance |
| 2 | Aids | no register bindings, `REGISTER_PIN`, `CLOBBER_*`, `barrier()`, artificial empty asm or alias/no-op substitutes; historical matches/reviews are **not** exemptions. Keep manifest-owned `WEAK_SYMBOL_AT`; reject handwritten asm, asm-renamed externs and unauthorized `INCLUDE_ASM`. Removed-aid lifts require fresh clean-C matching and independent review |
| 3 | Semantics | types, signedness, flow, data ownership, names, header order are credible |
| 4 | Bindings | new game function bindings have local reviewed map+ABI+binding or shared SDK ownership; do not block unchanged pre-existing debt |
| 5 | Map/Splat | changed facts pass `bof3_harness({"action":"source symbols"})`, `bof3_harness({"action":"source splat"})` |
| 6 | Hygiene | `git diff --check` clean; no secrets, `inputs/`, or unintended staged files; `git diff --cached --quiet` allowed |
| 7 | Non-exact | inspect best candidate / live first diff, mismatch, attempts, prior handoffs |
| 8 | Partial→exact | identify the decisive experiment, compare pre/post diffs |

## Non-exact handling (item 7)

| Situation | Action |
| --- | --- |
| Supported untried candidate | `needs-fix` + `ladder_exhausted:false` + up to three ranked experiments with expected effects and accept/revert criteria |
| No justified probe, evidence incomplete | `needs-fix` + empty experiments + named evidence gap; not exhaustion |
| Unknown type/symbol/layout/ABI/CFG/lifetime | focused target-qualified Rizin first |
| Historical profile searches | Carry as history only; require no rerun or broader catalog |
| Coherent partial, nothing left | `pass` + empty experiments + explicit ladder attestation, only under the exhaustion gate |
| Rejected semantics/types, invalid ownership/boundary, approval/safety, external tool blocker | `block`: never ordinary non-exactness |

No unsupported repeats or reviewer-required restoration. Review ranges and conversion/flow effects before retaining higher scores. Coherent partial retention keeps `needs-fix` / `repair`, `ladder_exhausted:false` and truthful byte/gate failures. Never advance to exact cleanup. Smaller size with missing instruction isn't exact.

## Exhaustion gate

After ladder and every failed experiment, lifter and reviewer search live diff/source/compiler/nearby functions beyond ladder and ledger. Record searches, candidate support and rejections. Any supported safe candidate requires `needs-fix`, `ladder_exhausted:false` and ranked experiment predicting size/frame/CFG/branch/offset/instruction/register effects. Set `ladder_exhausted:true` only when none remain. Skips and vague allocation guesses prove nothing.

## Item 8 (partial→exact) output

Propose wording/evidence for authorized writer. Never edit references or accept rules. Separate reusable methods from local spellings. Preserve preconditions, rejected interactions and limits: one match proves no universal compiler cause. Function-only → `lesson: none` with evidence. Omit selector/address, percentages, transient state and dates. Apply `sharing-nonmatches.md` to sharing.

## Workflow translation

| Checklist outcome | Workflow |
| --- | --- |
| `pass` with live exact evidence | `accepted` |
| `needs-fix`, or repairable `block` | `repair` |
| other `block` | `blocked` |
| exhausted partial `pass` | reviewed partial, **not** an accepted exact lift; the exact-lift loop records it as blocked/deferred and does not advance it into exact cleanup |

Use no-op only for justified unchanged naming/cleanup. Preserve this checklist in
workflow evidence.

Verdict: `pass`, `needs-fix`, or `block`. Every `block` sets `repairable:true` only for concrete executor-fixable source/metadata/binding findings; false for rejected semantics/types, invalid boundary, approval/safety, or external-tool failure. A repeated experiment requires non-empty `new_evidence` explaining its changed expected effect.

```json
{"function":"TARGET@0xADDRESS","verdict":"pass|needs-fix|block","repairable":false,"findings":[],"residual_class":"exact|types|symbols|cfg|frame|allocation|scheduling|compiler|boundary|data","experiments":[{"lever":"","expected_effect":"","accept_if":"","revert_if":"","evidence":"","new_evidence":""}],"ladder_exhausted":false,"lesson":"writer proposal with evidence|parent playbook proposal|none: reason","parent_restore_required":false}
```

Append required fenced `acceptance-report`: copied IDs, actual checks/validation,
risks, fresh staged-index result.
