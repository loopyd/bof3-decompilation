# Assess a checkpoint

## Scope

Use the supplied parent JSONL or follow `parentSession`. Include authorized continuations, earlier batches, retries, cancellations and failed launches. Stop before assessment launch. Use timezone-qualified ISO timestamps: `since` inclusive, `until` exclusive.

Use `bof3_harness({"action":"pi ledger","args":{"parents":[".pi/sessions/PARENT.jsonl"],"until":"END"}})` for totals. Set `details:true` for `sessions` and `summary`. For a large assessment, pipe the same registry request directly into the review tool using `ctx_execute`:

```sh
printf '%s' '{"pi ledger":{"parents":[".pi/sessions/PARENT.jsonl"],"until":"END","details":true}}' | bin/harness | python3 -B .agents/skills/bof3-performance/scripts/review.py --top 5
```

Replace `END` with a timezone-qualified timestamp. Reuse that scan for follow-up. Exclude exports. For bounded event lookup, use `bof3_harness({"action":"pi search","args":{"parent":".pi/sessions/PARENT.jsonl","run":["UUID"],"keyword":["lift","packet"]}})`. Search metadata, not message bodies. A search hit never establishes coverage.

- Append continuation paths. `first_until` closes the first lineage. `continuation_since` bounds later parents and children. `children_since` further limits those children.
- Supply `expect` as a list of required run IDs. Restrict children with the `run` list only for diagnosis. Verify workflow run IDs, session counts and boundaries even with empty `gaps`.
- `review.py --previous out/PRIOR.json` subtracts prior totals. Match scopes, rate windows and denominators. `--role lifter` and `--lane q1` filter rankings only.
- Repeat `--report out/PATH/report.json` per supplied attempt report. Match batch ID and baseline hash to producer calls. Compare submitted, scored, failed and unrun counts. Verify variants against saved responses and ledger rows. Exclude rereads and carried rows. Separate ambiguous wrappers, missing evidence, adaptive probes, batchable siblings and missed combinations.

## Macro handoff benchmark

The parent runs [the read-only lane](macro-preview.json) alone or alongside independent partials. First compare `lift packet` for its selector to the pinned intake. Stop on drift or a claimed source. Expect one `bof3-macro` child, one `macros packet` comparison, no lift slots, no recovery and no lift credit. Verify the full donor comparison, target bindings and tool errors from the child result. Report child span separately from workflow elapsed time.

## Naming handoff benchmark

Run [the two naming previews](naming-preview.json) through the lane workflow. Compare `expectedDebt` with the returned inventory, not proposed spellings. To test direct elevation, attach a fresh exact `lift packet` result as `intake`. Require zero lifter launches, one inventory and a generation-pinned proposal check per selector, matching source hashes and no edits. Count blocked tools separately. For an authorized live rename, verify the original and final gate, then requery the packet to distinguish resolved debt from a proposal.

## Experiment cache freshness

Read `lift_experiments.<layer>.hit`, `.miss` and `.invalidation` in opt-in work counts for `classification`, `summary` and `plan`. A policy change selects a new plan key without invalidating unchanged evidence. A corrupt entry counts as an invalidation and a miss. Compare the same history snapshot across cold and warm runs. A missing snapshot is an error, not a request to substitute newer evidence. Cache hits never count as native checks or gains.

## Combined benchmark

Use distinct targets and fresh lane keys. Pass `singleAttempt:true` for one attempt per partial. Keep the same selectors and attempt limits for comparisons. Use `pi aggregate` with the same `parents`, `since`, `until`, explicit `run` IDs and `children_only:true`. Label the selection with `campaign` and check `gaps` before comparing groups. Combine the macro and naming fixtures with the assigned partial selectors and [the combiner lane](combiner-preview.json). Check the combiner family and all source siblings, not just the anchor. `timings` measures dispatch through child completion for this invocation. Use ledger `span_ms`, `model_ms` and tool `ms` to distinguish child processing from orchestration. Compare the same attempts separately from retries. Previews earn no lift credit. Never count a controlled degraded-baseline promotion as a new match.

## Adaptive and positive controls

Run a separate `attemptLimit:2` partial batch to measure escalation from Qwen xhigh to GPT medium. Require a scored first attempt and a distinct, evidence-backed `next_fix`. Count attempts and unique assembly results separately. Do not treat a closed probe as an escalation failure.

Run workloads sequentially. For native-only timing run `lift first-pass` on frozen selectors. For assistance, pass each verified `firstPass` into its lane and count skipped launches separately. For the model-only comparison omit first-pass handoffs and record the current evidence generation. Compare only identical pins. Report different cache states and concurrent loads. Use `.venv/bin/python -B .agents/skills/bof3-performance/scripts/compiler-replay.py` with these modes:

- `native` scores generated plans against [positive controls](positive-controls.json). `prepare out/bench-ten/RUN/blind` writes numbered anonymous inputs with original and current instructions and aligned differences. `prepare --assisted out/bench-ten/RUN/assisted` adds ungraded suggestions. Verify all other fields match and run the two cohorts separately. Use `grade out/ANSWER.json` to check a supplied answer. Keep these controls separate from live matching lanes.
- `replay` measures the known corrections against the original bytes.
- Put cohort flags before the mode. `--proven prepare --assisted out/bench-ten/RUN/assisted` and `--proven native` use the same control variants. Both discard unchanged or duplicate token sequences and repeated names.
- Use `--proven replay` to check [byte-proven repairs](proven-controls.json). Run `--proven native --seed 41 --budget 2 --explore-rate 0.15 --trials 100` to compare a bounded selection with all graded proposals. The harness compiles each eligible candidate once. Trials simulate consecutive seeds on those grades. Do not count trials as independent compilations.
- Compare saved native reports with `trend out/RUN1.jsonl out/RUN2.jsonl --budget 2 --seed 41`. Only compare deltas inside the same generation group. Counterfactual savings are estimates: shadow grading compiles every candidate. Live `audit:true` can measure one extra deferred candidate per selector. Keep known restorations, cross-selector exercise transfers and production improvements separate.
- Use `--unseen replay` or `--unseen native --seed 41` for the separate [unseen cohort](unseen-controls.json). Never prepare, grade, simulate, record or tune on it. Compare only aggregate coverage within the same generation.
- Freeze the native controls and selector population before measuring either independent cohort. For [reserved controls](reserved-controls.json), use `--reserved replay` only to verify pins and restorations. Save `--reserved native` to a private JSONL file under `out/`. Share only the aggregate trend. Never inspect reserved answers, replay choices, tune on results, train on grades or record probes.
- Use `--evaluation` instead of `--holdout` for [evaluation controls](evaluation-controls.json). Freeze cases before scoring. Compare the same numbered inputs with and without `suggestions`. Report empty suggestion lists explicitly. An empty replacement clears the selected lines. Grade unchanged edits and report any response formatting repairs separately.
- Put `--holdout` before `native`, `prepare`, `grade` or `replay` to run only the [additional controls](holdout-controls.json). Do not record their outcomes in the live database. Compare the first native run with independent blind solutions before tuning. After tuning, count these as development controls and reserve new cases for generalization claims.
- `capture out/NEW SELECTOR...` records current partials. Run `packet out/NEW/1.json ...` twice in the same environment. Compare candidate hashes and scores separately from generation and compilation time. Reject drift; do not overwrite stale pins.

For known-solvable controls, verify each source hash and render both variants in disposable storage. Compile with the owning profile, link at the selector address, and compare the complete original span. Check the expected percentages and exact restored bytes. Never write the degraded version into a live source. Report these controls separately from newly improved functions.

Use `pi aggregate` with `children_only:true` and a disjoint `baseline_run` list for comparisons. The time window must include both cohorts. Compare `operations` p50 and p95 with the timed sample count; missing durations are not zero. Distinguish ledger cache hits from model prompt cache reads. `effectiveness` counts verified changes per selector, not suggested edits. Blind controls are excluded. Missing evidence gives null, not zero. A repeated plateau with historical evidence identifies potentially avoidable dispatch, not proven savings.

### Track held-out coverage

Pass complete native reports to `trend` in measurement order, for example `trend out/base.jsonl out/dev.jsonl out/candidate.jsonl`. The script checks the full current exercise set, fixture pins, selection receipts, grades and totals. It rejects summary-only files and older partial cohorts. Use trusted local reports: these checks detect inconsistent evidence, not fabricated measurements that agree internally.

`runs` and `comparable_groups` cover development only, including previously tuned holdout and evaluation controls. Policy flags apply only there. `generalization` contains separate reserved and unseen aggregates. `generalization_groups` counts distinct independent cohort and generation pairs. Both lists report `coverage`. Each `coverage_delta` subtracts the report named by `previous_comparable` within the same cohort and generation (exercise numbers, original bytes, compiled baselines and baseline scores). A first observation has no delta.

`with_proposals` and `without_proposals` count exercises. `proposals` counts all graded variants, including compile errors (`errors`). `exact` counts exercises with at least one byte-exact proposal. `improved` counts exercises with a score above baseline. Both consider all proposals regardless of selection. Zero proposals means no coverage, not a failed choice.

`with_proposals_per_compilation` divides `with_proposals` by `total_compilations`: one baseline per exercise (`baseline_compilations`) plus all variant attempts (`variant_compilations`), including deferred proposals and compile errors. This measures replay cost, not training cost. Keep reserved and unseen rates separate.

## Interpret results

- Count each session/call ID once by tool, role, lane and attempt. `ms` sums timed results. `elapsed_ms` spans observed events. Never add overlapping child time. `missing_ms` includes missing results. Slow: ≥10 seconds.
- `turns` counts assistant messages. Report `totalTokens`, input, output and cache separately. Never double-count reasoning. `terminal` describes stops. `reported_outcomes` counts recognized final JSON verdicts. Verify native success against stage verdict and gate.
- `errors` counts tool flags. `signals` counts matching output per call, including warnings and expected byte differences. Confirm causes from cited results. Action literals and native markers suggest execution but cannot prove it.
- Check exact argument repeats, context refills and discovery before the first native marker. Include cheap recurring calls and cumulative hotspots. Rule out changed inputs, required startup, verification and new evidence before flagging detours.

## Return

Return only `{status,coverage:{parent,children},summary,issues:[{id,owner,evidence,cause,fix,verification}]}`. Use booleans for coverage, nonempty strings for summary and issue fields. `clear` requires full coverage and no issues. Otherwise return `fixes-required`. Cite session and call IDs, counts, timings and paths. Label hypotheses. Give the parent a scoped fix and check per issue. Omit raw messages and commands.
