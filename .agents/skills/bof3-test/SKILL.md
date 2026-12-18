---
name: bof3-test
description: Resolve BOF3 pytest ownership, run scoped/unit/full gates, or apply reviewed test-suite optimizations. Owns tests, recipes, pytest config; no production changes.
metadata:
  compatibility: "Codex and Pi; BOF3 repository harness; Python 3.10+"
  author: BOF3
  version: "1.0.0"
  invocation: "$bof3-test"
  platform: BOF3
---

# BOF3 test units

For file/module ownership or unit selection, read [unit map](references/unit-map.md)
before resolving scope; use known mappings rather than rescanning. Unmapped files are
gaps, not guessed ownership. `run-check`/`run-all` need recipe inspection, not unit-map
loading unless diagnosing file/unit failure.

## Select mode

| Mode | Action / completion |
| --- | --- |
| `unit-map FILE...` | Resolve every file/module via unit map; report unmapped entries |
| `run-check` | `just check`; recipe-owned shared gates, including text tests and corpus checks |
| `run-unit UNIT` | `just check-unit UNIT` or `sh .agents/skills/bof3-test/scripts/check-unit.sh UNIT`; unit tests plus shared gate |
| `run-all` | `just check-all`; every unit undeselected plus shared gate |
| `optimize` | Run optimization protocol below; reviewed changes, preserved assertions, measured before/after |

`justfile` owns exact gate membership. Inspect recipes before reporting; never infer pass from an earlier stage. Collection: `pytest --collect-only -q tools/python/tests`; verify nothing deselected and report actual count rather than stale totals.

## Optimization protocol

1. Measure unit: `pytest -q tools/python/tests/<unit> --durations=20`. Identify slow fixtures and tests before editing.
2. Prefer shared/session fixtures, then memoized test-only helpers, then proven duplicate removal. Preserve assertions.
3. Delete a test only with written duplication proof and explicit user approval. Historical `test_distinct_target_shared_sequence_cli` deletion kept proof at its deletion site; it grants no new deletion permission.
4. Record before/after wall-clock. Run the affected unit plus `just check`.
5. Run `just check-all` only when shared fixtures or cross-unit infrastructure gained consumers beyond checked units. Report actual gates and failures.

Review authorizes test infrastructure only, never production behavior/output,
dependencies, assertion weakening, or unrequested regression tests.

## Ownership

`tools/python/tests/<unit>/` owns tests. Shared fixtures remain at test root.
`pyproject.toml` supplies cross-test `pythonpath` and overrides `norecursedirs` so
`build` unit is collected. Unit map owns folder/module details.

Reviewed optimization scope: `tools/python/tests/**`, `check`/`check-unit` recipes in
`justfile`, pytest config in `pyproject.toml`. No production behavior/output changes,
dependencies or weakened assertions. New regression tests require explicit user
request; running existing checks grants no test-addition authority.

Return tool count, wall time, method, selected/deselected/skipped counts, each gate
status. Suite PASS never implies recipe PASS; name unreached stages and uncovered
invariants. Parent archives measurements; reusable rules belong here.
