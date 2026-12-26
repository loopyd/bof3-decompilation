# Tooling contract

Read before changing Python harness, CLI or skill scripts. Source lifting follows
[target contract](target-contract.md); test ownership follows
`$bof3-test`.

## Names and ownership

- Never hardcode addresses or macro names in the harness. Resolve them from
  the selected inputs, including maps, layouts, declarations, macro definitions
  and decoded instructions. Apply the same checks to every target. Report
  ambiguous bindings instead of adding exceptions for individual cases.
- Keep one owning definition and migrate importers. Functions use
  verb-led `snake_case`; predicates `is_`/`has_`/`can_`. Constructors/protocols keep
  conventional names. Classes `PascalCase`, constants `UPPER_SNAKE`. Private
  functions may use one leading underscore; filenames do not advertise privacy.
- Module ceiling 4,000 lines, enforced by
  `test_harness_dry.py::test_harness_modules_stay_decomposed`. Reuse compatible common
  helpers and bundle related operations by domain; avoid size-driven slices and
  maintained `.before` or `.after` modules. Keep current inputs and requested
  deliverables; remove obsolete audit evidence when authorized.
  Noun modules/subpackages: `ranking.py`, `transactions.py`,
  `review.py`, `editing.py`, `cli.py`. Package supplies domain; no repeated prefix
  or opaque synonyms. `__init__.py`/`__main__.py` remain protocol exceptions.
  Count normally Ruff-formatted lines; do not compress lines to fit.
- `harness.naming` owns naming facts/checks; `types` owns representation facts/checks;
  `macros` owns macro facts/checks; `combiner` owns source membership/checks.
  `familiars` owns call, supplier, sibling and consumer resolution. Keep identity
  and metadata in `domain`, compiler selection in `build`, and index storage in
  `analysis`. Target manifests declare game-code residency; the EMI catalog
  owner verifies original payloads and reviewed context.
- `opportunities.py` discovers/describes leads; `cli.py` adapts arguments. Discovery
  is not ranking, evidence closure or edit authority. Cross-domain queries dispatch
  to owners. One concern skill owns its modes; route references separate authority.
  Candidate ranking and screening live in `analysis/candidates.py`; `commands/next_lift.py`
  and `commands/lift_batch.py` only adapt arguments, so no command imports another.
- Dependencies flow toward owners. No cycles hidden by facades, compatibility
  re-exports, `x as x` or `# noqa: F401` shims. Package initializers stay inert.
- Replace superseded behavior and migrate its callers. Remove legacy parsers,
  aliases and fallback routes rather than preserving backward compatibility.
- Header order: accurate one-line module docstring, `from __future__ import
  annotations`, stdlib imports, local imports. Run `ruff format` on touched Python.

## Commands and shared mechanisms

Implement `main()` as `return run_main(build_parser, argv)`. Put domain CLI in
`cli.py` and cross-domain commands in `harness.commands`. Dispatch from `bin/` and
skill scripts without duplicating parsing, validation, mutation or recovery policy.

Use the `harness.common.cli` helper `add_root_argument(parser)`. No raw argv
scans or hand-rolled `--root` parsing.

Keep helpers in `harness.common` only when current callers share their semantics
and trust boundaries. Domain adapters supply policy; common must not import them.
Keep specialized helpers local. Remove workflow admission, review and recovery
engines when no retained capability needs them; do not replace them with a generic
runner or skill-side implementation.

Retain rollback images only for explicit changed paths. Observe unrelated Git state
and hash reported dirty paths without copying clean sources/dependency trees. Pin
consumed inputs through owner guards. Exclude root `build/` outputs from recovery
and refuse indexed/committed paths there. Preserve raw index bytes/identity, writer
cleanup, owned-only restoration and native/semantic gates. Do not require whole-
workspace snapshots, recursive source inventories or new proof/grant frameworks
for bounded naming/type/macro/combiner work.

Use OS-default file creation. Only tool setup may set executable bits. Preserve
file-type, symlink, inode and hardlink guards; captures and rollback omit permission
fields and checks.

Stdlib first, then installed dependencies; no new dependency without explicit user
approval. Prefer smallest working diff and deletion over speculative abstraction.
Toolchain wrappers declare class attributes/minimal overrides on `toolchain/base.py`.
Managed toolchain owns installation, executable path, invocation environment and
verification; wrappers dispatch only. Harness never launches model processes.
Use `bin/objdump` for PSX/MIPS object disassembly; it selects the managed PsyQo
MIPS objdump, while host `objdump` cannot decode PSX ELF. Harness source lives
under `tools/python/harness/`; invoke it through `bin/harness` rather than searching
for harness modules at the repository root.

## Cleanup commands and skill ownership

Naming, macros, types, combining and source metadata expose only `list` and
`check`. Require an explicit target. Listings return ordered facts with source
locations and explicit truncation; stale required inputs fail without refreshing.
Checks derive complete affected consumers, preserve every grouped member and
compare full reviewed original ranges. Missing coverage fails, never silently
passes. Checks may produce disposable native outputs but never repair reviewed
files, publish acceptance or launch AI models.

Skills own evidence-backed selection, direct edits, semantic judgment and required
independent review. Read [editing and recovery](editing-recovery.md) before writes.
Use the existing domain resolver, original-byte decoder, build and match services.
Keep macro/type lexical leads distinct from semantics and preserve target-local
ownership, effective build profiles, ABI, placement, data and bindings. Same
addresses or repeated code do not prove shared state or useful grouping.

Retire old prepare/apply/finalize commands, ranked accounts, semantic admission
records and forwarding wrappers with their live callers. Historical evidence
remains historical without a compatibility parser. Frozen campaign scopes and
unresolved evidence/recovery obligations survive command retirement.

## Validation

Establish behavior with existing checks or disposable characterization before
refactoring. No added tests without explicit coverage request. Existing imports,
monkeypatch targets and layout assertions migrate with owners, never weaken.
Patch module owning global, not facade. Moving tests requires fixing `__file__`
paths and cross-test imports; unit dirs remain on `pythonpath`, `build` collected.

Know what each gate covers before trusting it. `$bof3-harness lift gate` runs the target symbol
map check, splat, one native measurement per selector and a comparison of the
declared `@status`/`@match` with that measurement: an exact claim that is not exact,
a partial claim that measures exact, or a percentage off by more than 0.05 fails the
gate. Grouped selectors share one guarded compilation. The gate checks progress by member address and rejects missing or mismatched `@source`. `source validate` checks claim shape and the linked diff without
compiling. Splat rejects a symbol name that two map layers define, even at one
address, while `composed_map_findings` allows same-address override; the symbol
check rejects the repeat too, because a map the harness accepts must also build.
`source symbols preflight` is advisory, not a gate: it compiles candidate sources and reports undefined symbols the composed target bindings do not resolve, so a lane binds missing rows before treating a link failure as a matching problem; the lift gate's link stage stays authoritative. The gate's normalize stage names each rewritten `symbols.txt` row as an event instead of rewriting silently.
The naming baseline only appends rows, so deleting a renamed file leaves its
spelling recorded: regenerate it after a rename and expect stale rows to stay.

For explicitly authorized retained-partial naming, `naming check --preserve-from
PLAN` validates ordered captured transactions and compares complete linked PRE/POST
function images, profiles, progress claims and mismatch results in isolated native
views. Explicit plan `consumers` bind target-qualified shared-header membership;
a missing consumer `before_check` means computed PRE/POST evidence, not a historical
measurement. Discovery pins manifest membership and checks literal and forced C
includes and assembler file inputs for every explicit source claim in PRE and
POST. It inspects raw assembly and guarded compiler and maspsx output without
running the assembler. Discovery rejects compiler and maspsx overrides and runs
maspsx without Python site hooks. Omitted consumers and unsupported dependencies
stop the check before matching. A support-only consumer can use empty selectors.
Its builds and builds for directly edited support units remain unverified.
Raw-assembly obligations require fresh objects, not incremental reuse. Saved baseline facts must agree for current
affected records without selecting unrelated history. Unchanged partials report
`preserved-partial`, not exact. An unchanged claim/live discrepancy reports
`preserved-progress-mismatch` and blocks delivery. Naming findings remain visible;
root `passed` follows `delivery.passed`, separately from `preservation.passed`.
Delivery findings exit 1. Errors exit 2. `--preserve-from` rejects foreign and
raw-alias transactions. The rename writer verifies foreign calls against reviewed
`all-loads` evidence and checks the combined native POST before publication.
It rechecks dependencies after writing and rolls back on drift. This does not change `$bof3-harness lift gate` exactness or replace target-wide symbols,
layout and existing delivery checks.

Run relevant existing unit checks, Ruff and scoped `git diff --check`. `justfile`
owns exact gate membership: `just check` runs shared gates without pytest units,
`just check-source` runs only the Python, map and validation stages for
source/map/naming iteration, `just check-unit UNIT` adds one unit, `just
check-all` adds all units. `check` remains the delivery gate. Report each
stage's real status, skips and unreached gates; suite PASS is not recipe PASS.
Frontmatter, chain shape, module ceiling and naming-collision contract checks
remain binding. Production behavior changes remain outside test-optimization scope.
