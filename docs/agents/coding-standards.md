# Python coding standards

Applies to `tools/python/` and project skill Python scripts.
Read after `SOUL.md` and `AGENTS.md`; lift-side C rules stay in `AGENTS.md`.

## Naming

- One concept, one name repo-wide; rename the loser, keep the owner
  (precedent: `signature_index_path`, `resolve_function_name`).
- Functions/methods are verb-led `snake_case` (`resolve_function`, not
  `function_name`).
- Functions express an action and its object: `collect_evidence`,
  `validate_candidate`, `prepare_transaction`, `resolve_function`.
  Predicates use `is_`, `has_`, or `can_`; constructors and Python protocols keep
  their conventional names. Private functions may take one leading underscore;
  filenames do not advertise privacy.
- Classes are `PascalCase`. Toolchain wrappers are declarative subclasses of
  the `toolchain/base.py` contract (class attributes, minimal overrides).
- Constants are `UPPER_SNAKE` at module top.

## Module organization

- Hard ceiling: 4,000 lines per module, enforced by
  `test_harness_dry.py::test_harness_modules_stay_decomposed`. Reuse compatible
  common helpers and bundle related operations by domain. Avoid size-driven
  slices and maintained `.before` or `.after` modules. Retain current inputs and
  requested deliverables; remove obsolete audit evidence when authorized.
  Dependencies flow toward the owner; do not hide cycles behind facade imports.
- Use a single noun for each module: `ranking.py`, `transactions.py`,
  `review.py`, `editing.py`, `cli.py`. The package supplies the domain, not a
  repeated prefix such as `macro_transactions.py`. Use noun subpackages when a
  category needs decomposition; do not invent opaque synonyms just to fit filenames.
  `__init__.py` and `__main__.py` are Python protocol exceptions, not private files.
- `harness.macros`, `naming`, `types` and `combiner` own current facts and
  mechanical checks. Concern skills own investigation, semantic decisions, direct
  edits and review. Naming owns identity; types own representation. Shared function
  identity and attached metadata stay in `domain`; compiler selection stays in
  `build`. Markdown changes follow the repository documentation contract.
  `opportunities.py` describes leads; `cli.py` adapts arguments. Cross-domain queries
  call the actual factual owners without re-exporting them. Keep one authored body
  per concern skill and references only where they avoid repetition.
- No compatibility re-export shims (`x as x`, `# noqa: F401` facades).
- Prefer cohesive classes with explicit fields and members for new and migrated
  module logic; avoid flat function-only modules when a class-based owner fits.
  Use Pydantic v2 models at validation, state, and contract boundaries where they
  fit, without wrappers around trivial stateless helpers.
  Importers reference the owning module directly.
- Header order: one-line module docstring, `from __future__ import
  annotations`, stdlib imports, local imports. Ruff-clean; run `ruff format`
  on every touched file.
- Every module has an accurate one-line docstring.

## CLI commands

- `main()` is one line: `return run_main(build_parser, argv)`.
- Domain commands live in their package's `cli.py`; `harness.commands` owns
  cross-domain commands. `bin/` and skill invocation scripts only dispatch; they
  must not duplicate parsing, validation, mutation or recovery policy.
- Shared flags come from `harness.common.cli`: `add_root_argument(parser)` and
  `add_example_argument(parser, text)`. No per-command parse boilerplate, no
  raw argv scans, no hand-rolled `--root`/`--example`.

## DRY and simplicity

- `harness.common` owns genuinely shared mechanisms in single-noun categories:
  `cli`, `digests`, `files`, `paths`, `process` and `workspace`. It is not a miscellaneous dumping
  ground or a second owner of macro/naming/type policy.
- Extract repeated behavior only when semantics and trust boundaries agree.
  Domain adapters supply policy explicitly; common mechanisms must not import
  domain adapters to discover policy. Keep specialized helpers with their owner.
  Do not merge hash formats, path validators or evidence checks merely because
  their implementations look similar.
- Stdlib first, then already-installed dependencies; never add a dependency
  for what a few lines do. Smallest working diff wins; deletion over addition.

## Tests

- Tests live in per-module unit folders under `tools/python/tests/`
  (`analysis`, `application`, `build`, `commands`, `decomp`, `domain`, `emi`,
  `macros`, `naming`, `perf`, `skills`, `toolchain`, `types`); shared harness
  fixtures stay at `tools/python/tests/`. `just check` runs lint, documentation
  drift, text tests and corpus checks, symbol checks and source validation.
  `just check-all` adds every Python unit; `just check-unit <unit>` runs one unit
  followed by that shared gate. `$bof3-test` owns the
  [unit map](../../.agents/skills/bof3-test/references/unit-map.md) and reviewed
  test-suite optimization. Moving a test file means fixing its `__file__`
  relative paths and any cross-test bare import (unit dirs are on `pythonpath`,
  and pytest's default `norecursedirs` is overridden so the `build` unit is
  collected).
- Establish the existing behavior before refactoring, using current checks or
  disposable characterization probes. Add tests only when the user explicitly
  requests expanded coverage. Update existing import/monkeypatch targets and
  layout expectations with their owners, without weakening behavioral assertions.
- Patch the module that owns the global, never a re-exporting facade.
- Contract tests guard shared infrastructure (front matter, chain shape,
  module ceiling, naming collisions) so regressions fail the suite, not a
  review.
