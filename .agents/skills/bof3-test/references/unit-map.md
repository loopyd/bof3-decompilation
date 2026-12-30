# BOF3 test units - canonical map

Match `tools/python/tests/<unit>/test_*.py` to one unit. Run `just check-unit UNIT`.
Verify membership against `tools/python/tests/*/test_*.py`; report missing mappings
for explicit inventory repair. Count files separately from pytest cases.

| Unit | Module or scope | Files under `tools/python/tests/` |
| --- | --- | --- |
| `analysis` | harness.analysis | `analysis/test_analyzer.py`, `analysis/test_carve.py`, `analysis/test_cross_target_resolution.py`, `analysis/test_flag_search.py`, `analysis/test_index_command.py`, `analysis/test_manifest_claims.py`, `analysis/test_rev_query.py`, `analysis/test_reverse_index.py`, `analysis/test_target_manifest_consumers.py` |
| `application` | common file and index safety | `application/test_transaction_files.py` |
| `build` | harness.build | `build/test_asm_link.py`, `build/test_bin_cc_pipeline.py`, `build/test_build.py`, `build/test_clone.py`, `build/test_compiler_config.py`, `build/test_lift.py`, `build/test_permute.py`, `build/test_splat.py` |
| `cleanup` | harness.cleanup | `cleanup/test_cli.py`, `cleanup/test_inventory.py`, `cleanup/test_operations.py` |
| `commands` | harness.commands | `commands/test_agent_persistence_tightening.py`, `commands/test_command_framework.py`, `commands/test_context_output.py`, `commands/test_doctor.py`, `commands/test_harness_dry.py`, `commands/test_json_pipe.py`, `commands/test_logging_flags.py`, `commands/test_managed_process.py`, `commands/test_migrated_commands.py`, `commands/test_pages_assets.py`, `commands/test_plans.py`, `commands/test_runtime.py`, `commands/test_scratchpad.py`, `commands/test_setup.py`, `commands/test_tool_command.py`, `commands/test_wrapper_bootstrap.py` |
| `decomp` | harness.decomp | `decomp/test_decomp_coverage.py`, `decomp/test_decomp_status.py` |
| `domain` | harness.domain | `domain/test_barrier_header.py`, `domain/test_canonical_symbols.py`, `domain/test_domain_sources.py`, `domain/test_function_ids.py`, `domain/test_memory_api_headers.py`, `domain/test_psyq.py`, `domain/test_psyq_headers.py`, `domain/test_repository_metadata_preflight.py`, `domain/test_sdk_symbols.py`, `domain/test_target_manifest_lookup.py` |
| `emi` | harness.emi | `emi/test_emi_catalog.py`, `emi/test_emi_operations.py` |
| `familiars` | harness.familiars | `familiars/test_cross_target.py`, `familiars/test_indexed_projections.py` |
| `macros` | harness.macros | `macros/test_macro_facts.py`, `macros/test_macro_index.py`, `macros/test_macro_opportunities.py` |
| `match` | harness.match | `match/test_callsites.py` |
| `naming` | harness.naming | `naming/test_naming_debt.py`, `naming/test_naming_rename.py`, `naming/test_naming_schema.py`, `naming/test_naming_source_identifiers.py` |
| `perf` | cross-cutting performance budgets | `perf/test_p1_perf_budgets.py`, `perf/test_p2_performance.py`, `perf/test_registry_cache_performance.py`, `perf/test_rename_repository_performance.py` |
| `skills` | skill/agent contracts + workflow moderation | `skills/test_bof3_cleanup_agent.py`, `skills/test_harness_catalog.py`, `skills/test_github_moderation_workflow.py`, `skills/test_naming_header_context.py`, `skills/test_naming_lane_context.py`, `skills/test_skill_status_manifest_loading.py` |
| `text` | text harness integration | `text/test_harness_integration.py` |
| `toolchain` | harness.toolchain + media/audio | `toolchain/test_audio_setup.py`, `toolchain/test_audio_surface.py`, `toolchain/test_disc_toolchain.py`, `toolchain/test_gcc_variants.py`, `toolchain/test_patches.py`, `toolchain/test_python_cli_toolchains.py`, `toolchain/test_sdl.py`, `toolchain/test_toolchain_helpers.py`, `toolchain/test_toolchain_registry.py` |
| `types` | harness.types | `types/test_type_checks.py`, `types/test_type_index.py` |

Use temporary repositories for deletion tests. Public dry runs must preserve files,
Git state and worktree registrations without creating import caches or locks.

## Shared fixtures (keep at tools/python/tests)

`native_result_fixture.py`, `subprocess_fixture.py`, `fixtures/`
