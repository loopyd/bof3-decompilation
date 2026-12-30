# Matching lesson publication

## Evidence

Each `BOF3_KNOWLEDGE` item has `lane` and `evidence`. Require `report` only for lift evidence. Omit it for macro-only lanes. Never infer a report path.

### Reviewed macro extraction or reuse

For `{selector, exact, macro:{definition, mode, source, review, merge_review, packet, digest, members}}`, require `mode` = `extraction` or `reuse`, both accepted review run IDs (operation and merge), and the verified merge’s authored `source` path and `exact` SHA-256. The workflow pins these and the merge PRE `packet` SHA-256 (`digest`). Run IDs are not paths. Do not compare `exact` to a PRE gate hash: the gate can cover a generated target unit.

Read only the assigned merge PRE packet. Check `selector`, `definition`, anchor membership in `users`, and identical `members` and `gates` key sets of the supplied positive member count. Compare the installed invocations in `before` via `members[user].source` for each `users` entry. Skip missing or conflicting pins. Do not chase live source or substitute extraction PRE. Merge PRE already contains the macro: it can show a shared invocation pattern preserved across exact members, not that extraction improved a match. Without a new measured distinction, return a no-op.

### Lift evidence

Read each cumulative report once. Compare the retained change with the nearest measured alternative, using its findings, ledger and pinned snapshots. Skip stale paths, incomplete sweeps, unchanged results, unsupported causal claims and changes that violate clean-C rules. A candidate, score alone or proposed `next_fix` proves nothing.

- **Exact:** Require the reported selector and source digest to match the assignment and native gate. Check PASS, byte equality, complete instruction counts, equal sizes and successful diff check. Require a measured contrast that explains the improvement. Do not infer a new rule from a no-op or a later rename.
- **Retained partial:** Require the independent review run and its explicit confirmation of the retained digest. Check the promotion, baseline and final gate against the same selector and compiler, the matching retained ledger entry, higher matching count, equal original and current sizes, and remaining divergence. Label the lesson **Retained partial** and state what remains wrong. Never imply exactness. A partial cannot weaken an exact rule or relax a gate.

## Compact before adding

Write only to `.agents/skills/bof3-re/references/matching-knowledge.md`. Use `grep` on that file for equivalent instructions, compiler effects and C forms, then `read` the relevant sections. Group duplicate observations across lanes. Prefer no edit when the rule already covers the case. Otherwise replace the closest passage with the shortest accurate condition → C change → measured effect. Fold redundant wording into it, preserving exceptions, contrary outcomes, counts that distinguish alternatives, links, headings and table structure. Keep distinct preconditions separate. Add a short row or paragraph only if no equivalent exists. Never append a run log, copy report paths into the reference, or rewrite unrelated sections.

Re-read the changed region and search again for duplicates. If the file changed concurrently, re-read before applying a narrow edit. On uncertainty stop and report the gap. Leave all other evidence untouched.

## Receipt

Return one JSON object first. Account for every assigned lane exactly once in `lanes`, including skips. Count changed rules, not lanes. Keep source hashes, measured contrasts, skipped duplicates and gaps in `evidence`, not in a new file. A no-op with zero counts is valid.

```json
{"batch":"knowledge-harvest","lanes":["lane-key"],"added":0,"merged":0,"evidence":["lane-key: already covered by the existing first-diff rule"]}
```
