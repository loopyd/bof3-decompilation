---
name: bof3-test
description: Resolve BOF3 pytest ownership, run scoped/unit/full gates, or apply reviewed test-suite optimizations. Owns tests, recipes, pytest config; no production changes.
metadata:
  compatibility: "Linux; Python 3.12+; PyTest; BOF3 harness"
  author: Saber7ooth
  version: "1.0.1"
  invocation: "$bof3-test"
  platform: "Linux"
---

# BOF3 test units

Inspect `justfile` for gate membership. Read the [unit map](references/unit-map.md)
for ownership, selection or failure diagnosis, not routine shared/full runs.

## Select mode

| Mode | Action in order |
| --- | --- |
| `unit-map FILE...` | Resolve each file/module. Report gaps, never guess. |
| `run-check` | `just check`: shared gates including text tests and corpus checks |
| `run-unit UNIT` | `just check-unit UNIT` or `sh .agents/skills/bof3-test/scripts/check-unit.sh UNIT`: unit tests then shared gates |
| `run-all` | `just check-all`: shared gates then every unit, no deselection |
| `optimize` | Follow protocol below |

Check collection with `pytest --collect-only -q tools/python/tests`. Report actual
selected/deselected/skipped counts, tool count, wall time, method, gate results,
unreached stages and uncovered invariants. Suite PASS never implies recipe PASS.
Parent archives measurements.

## Optimization protocol

1. Time `pytest -q tools/python/tests/<unit> --durations=20`. Identify slow tests and fixtures.
2. Prefer shared/session fixtures, then memoized test-only helpers. Delete duplicates only with written proof and explicit user approval.
3. Compare wall times. Run affected unit and `just check`. Add `just check-all` only if shared fixtures or cross-unit infrastructure gained consumers beyond checked units.

## Ownership

Limit reviewed edits to `tools/python/tests/**`, `justfile` recipes `check`/`check-unit`
and pytest config in `pyproject.toml`. Preserve `pythonpath`, `norecursedirs` override
for `build` collection and all assertions. No production behavior/output changes or
new dependencies. Add regression tests only on explicit user request.
