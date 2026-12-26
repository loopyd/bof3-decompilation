# Assess a checkpoint

## Scope

Use the supplied parent JSONL or follow your session’s `parentSession`. Include authorized continuation parents, earlier batches, retries, cancellations and failed launches. Stop before the assessment launch. Use timezone-qualified ISO timestamps. The window includes `--since` and excludes `--until`.

Use `ctx_execute` with `language: shell` from the repository root. Substitute paths and times. Use POSIX `sh`, no `pipefail`. Print only needed fields.

```sh
S=.agents/skills/bof3-performance/scripts
python3 "$S/ledger.py" .pi/sessions/PARENT.jsonl --until END --details |
  python3 -B "$S/review.py" --top 5
```

`ledger.py` reads each parent and its `RUN/run-*/session.jsonl` children. Without `--details` it prints one summary. With it, each session precedes the summary as one JSON line. Use the same scan for totals and follow-up. Do not count exported copies.

- Add continuation paths after the first parent. `--first-until END` closes the first lineage. `--continuation-since START` bounds later parents and their children. `--children-since START` further limits their children.
- Repeat `--expect UUID` for required runs. `--run UUID` restricts children for diagnosis only. Verify run IDs, session counts and time boundaries against the workflow. Empty `gaps` alone does not prove completeness.
- `review.py --previous out/PRIOR.json` subtracts prior totals. Compare like scopes. For rates use equal windows and denominators. `--role lifter` or `--lane q1` filters rankings, not totals.
- Repeat `--report out/PATH/report.json` for supplied attempt reports. Match batch ID and baseline hash to producer calls. Compare submitted, scored, failed and unrun counts. Check saved responses and ledger rows before attributing variants. Exclude rereads and carried rows. Report ambiguous wrappers, missing evidence, adaptive probes, batchable siblings and missed combinations separately.

## Interpret results

- Count each session/call ID once. Report by tool, role, lane and attempt. `ms` sums timed results; `elapsed_ms` spans observed events. Never add overlapping child time to elapsed time. `missing_ms` includes missing results. Slow means at least 10 seconds.
- `turns` counts assistant messages. Use reported `totalTokens`; show input, output and cache usage separately. Do not add reasoning twice. `terminal` describes session stops. `reported_outcomes` counts recognized final JSON verdicts, not verified native success. Verify the stage verdict and gate.
- `errors` counts tool flags. `signals` counts matching output per call, including warnings and expected byte differences. Confirm causes from the cited result. Action literals and native markers are estimates, not execution proof.
- Review exact repeated arguments, context refills and discovery before the first native marker. Check for changed inputs, required startup, verification or useful new evidence before calling work wandering. Include cheap recurring calls and cumulative hotspots.

## Return

Return only `{status,coverage:{parent,children},summary,issues:[{id,owner,evidence,cause,fix,verification}]}`. Coverage fields are booleans. Summary and issue fields are nonempty strings. Use `clear` only with full coverage and no issues. Otherwise use `fixes-required`. Cite session and call IDs, counts, timings and affected paths. Label hypotheses. Give the parent a scoped fix and a check for each issue. Keep raw messages and commands out of reports.
