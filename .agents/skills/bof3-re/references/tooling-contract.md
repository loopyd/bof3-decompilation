# Tooling contract

Read before Python harness, CLI or skill-script changes. Lifts: [target contract](target-contract.md). Tests: `$bof3-test`.

## Names and ownership

- Resolve addresses and macro names from selected maps, layouts, declarations, macro definitions and decoded instructions. Never hardcode. Apply uniform checks; report ambiguity instead of exceptions.
- One definition per owner. Migrate importers. Verb-led `snake_case` functions, `is_`/`has_`/`can_` predicates, conventional constructors/protocols, `PascalCase` classes, `UPPER_SNAKE` constants. One optional leading underscore for private functions, none for filenames.
- 4,000 lines maximum after normal Ruff formatting (`test_harness_dry.py::test_harness_modules_stay_decomposed`). Never compress to fit. Group by domain, reuse compatible helpers. No size-driven slices or maintained `.before`/`.after` modules. Preserve current inputs and deliverables; remove obsolete audits only when authorized.
- Noun modules/subpackages: `ranking.py`, `transactions.py`, `review.py`, `editing.py`, `cli.py`. Package names domain; avoid repeated prefixes or opaque synonyms. Protocol exceptions: `__init__.py`/`__main__.py`.
- Facts/checks: `harness.naming` naming, `types` representation, `macros` macros, `combiner` source membership. `familiars` resolves calls, suppliers, siblings and consumers. `domain` owns identity/metadata, `build` compiler selection, `analysis` index storage. Manifests declare game-code residency; EMI catalog owner verifies original payloads and reviewed context.
- `opportunities.py` describes leads, never ranks, closes evidence or authorizes edits. `cli.py` adapts arguments. Dispatch cross-domain queries to owners. One concern skill owns modes; route references separate authority. `analysis/candidates.py` ranks/screens. `commands/next_lift.py` and `commands/lift_batch.py` adapt arguments only. No inter-command imports.
- Dependencies point toward owners. Keep initializers inert. No cycles hidden by facades, compatibility re-exports, `x as x` or `# noqa: F401`. Replace behavior, migrate callers, delete obsolete parsers, aliases and fallbacks.
- Header: accurate one-line docstring, `from __future__ import annotations`, stdlib then local imports. Run `ruff format` on touched Python.

## Commands and shared mechanisms

`main()` → `return run_main(build_parser, argv)`. Domain CLI in `cli.py`, cross-domain commands in `harness.commands`. Dispatch from `bin/` and skill scripts without duplicating parsing, validation, mutation or recovery. Use `harness.common.cli` helper `add_root_argument(parser)`, never raw argv scans or manual `--root` parsing.

`harness.common` requires current callers sharing semantics and trust boundaries. Keep specialized helpers local. Domain adapters supply policy; common never imports them. Delete unused admission/review/recovery engines without generic runners or skill-side substitutes.

Rollback images only for explicit changed paths. Observe unrelated Git state, hash reported dirty paths, never copy clean source/dependency trees. Pin consumed inputs via owner guards. Exclude root `build/` outputs from recovery; reject indexed/committed paths there. Preserve raw index bytes/identity, writer cleanup, owned-only restoration and native/semantic gates. No whole-workspace snapshots, recursive inventories or new proof/grant frameworks for bounded naming/type/macro/combiner work.

Create files with OS defaults. Only tool setup may set executable bits. Keep file-type, symlink, inode and hardlink guards. Omit permission fields/checks from capture and rollback.

Prefer stdlib, then installed dependencies. New dependencies require explicit user approval. Prefer deletion and smallest working diff. Wrappers dispatch via class attributes/minimal overrides on `toolchain/base.py`. Managed toolchain owns installation, executable paths, invocation environment and verification. Harness never launches models. Use managed PsyQo MIPS `bin/objdump`, not host `objdump` for PSX ELF. Use `bof3_harness`. Workers report defects without inspecting harness source.

## Cleanup commands and skill ownership

Naming, macros, types, combining and source metadata: explicit target, `list` and `check`. Naming, macros and combining also accept `packet` for selector-bound handoffs. List ordered facts with locations and explicit truncation. Fail stale required inputs without refresh. Checks derive complete consumer sets, preserve grouped members and compare full reviewed original ranges. Missing coverage fails. Disposable native outputs allowed; no reviewed-file repairs, acceptance publication or model launches.

Skills own evidenced selection, direct edits, semantic judgment and independent review. Before writes read [editing and recovery](editing-recovery.md). Reuse domain resolver, original-byte decoder, build and match services. Separate lexical macro/type leads from semantics. Preserve target-local ownership, effective profiles, ABI, placement, data and bindings. Equal addresses/repeated code prove neither shared state nor grouping.

Retire prepare/apply/finalize commands, ranked accounts, semantic admission records, forwarding wrappers and callers. No historical compatibility parser. Preserve frozen campaign scopes and unresolved evidence/recovery obligations.

## Validation

Before refactoring characterize with existing checks or disposable probes. No tests added without explicit coverage request. Migrate imports, monkeypatch targets and layout assertions without weakening. Patch global owner, never facade. Moving tests requires updating `__file__` paths and cross-test imports. Keep unit dirs on `pythonpath`, `build` collected.

- `bof3_harness({"action":"lift gate"})`: target map, splat, one native measurement per selector and declared `@status`/`@match` comparison. Reject exact/partial reversals, percentage drift over 0.05 and missing/mismatched `@source`. Grouped selectors share guarded compilation; progress checked by member address. Normalize stage emits event per rewritten `symbols.txt` row.
- `source validate`: claim shape and linked diff without compiling. Splat and symbol checks reject duplicate names across map layers even at same address despite `composed_map_findings` allowing same-address override.
- `source symbols preflight` compiles candidates and reports undefined symbols outside composed bindings. Advisory only. Bind missing rows before diagnosing matching; gate link authoritative. Regenerate append-only naming baseline after rename; deleted filenames persist.

Explicitly authorized retained-partial naming: `naming check --preserve-from PLAN` validates ordered captured transactions. Compare complete linked PRE/POST images, profiles, progress and mismatches in isolated native views.

- Plan `consumers` bind target-qualified shared-header membership. Missing `before_check` means computed PRE/POST, not historical measurement. Pin manifests. Inspect literal/forced C includes and assembler file inputs for every explicit PRE/POST claim. Check raw assembly and guarded compiler/maspsx output without assembler. Reject compiler/maspsx overrides. Disable Python site hooks for maspsx. Missing consumers or unsupported dependencies stop before matching.
- Support-only consumers may have empty selectors. Their builds and directly edited support builds remain unverified. Raw assembly requires fresh objects. Check saved baseline facts against current affected records only.
- Unchanged partial → `preserved-partial`, never exact. Unchanged claim/live discrepancy → `preserved-progress-mismatch`, blocks delivery. Keep naming findings visible. Root `passed` follows `delivery.passed`, separate from `preservation.passed`. Delivery findings exit 1, errors 2.
- `--preserve-from` rejects foreign/raw-alias transactions. Rename writer checks foreign calls against reviewed `all-loads` and combined native POST before publication. Recheck dependencies after writing; roll back drift. Preserve `bof3_harness({"action":"lift gate"})` exactness and target-wide symbols, layout and delivery checks.

Run relevant existing units, Ruff and scoped `git diff --check`. `justfile` owns gates. `just check` runs shared delivery gates without pytest units; `just check-source` only Python, map and validation for source/map/naming iteration. `just check-unit UNIT` adds one unit, `just check-all` all units. `check` remains delivery gate. Report actual stages, skips and unreached gates. Suite PASS isn't recipe PASS. Preserve frontmatter, chain shape, module ceiling and naming-collision checks. Test optimization excludes production behavior changes.
