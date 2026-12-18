---
name: bof3-harness
description: Operate BOF3 Python harness via bin/harness argv or JSON ActionInput/ActionOutput pipe; module references for fast correct calls.
---

# BOF3 Harness

Purpose: Route BOF3 reverse-engineering, lifting, naming, media and validation work through harness command tree, repository storage, and Pydantic contracts.

Basic instructions: run commands through `bin/harness`; read the matching reference before invoking a module; use JSON pipe control when structured output or automated control is needed.

## Elements

| Element | Reference | Purpose |
| --- | --- | --- |
| `harness.analysis.carve` | [references/harness_analysis_carve.md](references/harness_analysis_carve.md) | Isolated ``bin -> asm`` carve probes for mis-split code ranges (evidence only) |
| `harness.analysis.datacandidates` | [references/harness_analysis_datacandidates.md](references/harness_analysis_datacandidates.md) | Rank unlifted ``asm`` ranges that look like data rather than functions |
| `harness.analysis.datalabels` | [references/harness_analysis_datalabels.md](references/harness_analysis_datalabels.md) | Flag ranges that Splat still labels ``asm`` although their bytes are data |
| `harness.cleanup.cli` | [references/harness_cleanup_cli.md](references/harness_cleanup_cli.md) | Assess or remove known disposable repository outputs |
| `harness.combiner.cli` | [references/harness_combiner_cli.md](references/harness_combiner_cli.md) | List current combiner facts or check their mechanical consistency |
| `harness.command` | [references/harness_command.md](references/harness_command.md) | Pydantic command-node/CLI decorator framework ported from easyllama |
| `harness.commands.agent` | [references/harness_commands_agent.md](references/harness_commands_agent.md) | ``bin/harness agent context``: isolated bounded context emission |
| `harness.commands.agent_run` | [references/harness_commands_agent_run.md](references/harness_commands_agent_run.md) | Run deterministic parent-owned lift diagnosis and candidate audit tools |
| `harness.commands.analysis_readiness` | [references/harness_commands_analysis_readiness.md](references/harness_commands_analysis_readiness.md) | Read-only aggregate reverse-analysis readiness |
| `harness.commands.audio` | [references/harness_commands_audio.md](references/harness_commands_audio.md) | Build, invoke and package the Rust BOF3 audio tools |
| `harness.commands.boundary` | [references/harness_commands_boundary.md](references/harness_commands_boundary.md) | CLI for index-independent boundary evidence and isolated textbin probes |
| `harness.commands.build` | [references/harness_commands_build.md](references/harness_commands_build.md) | Build every lift or one target-qualified function with CMake |
| `harness.commands.build_payload` | [references/harness_commands_build_payload.md](references/harness_commands_build_payload.md) | Build a verified hybrid executable or resident EMI payload |
| `harness.commands.campaign` | [references/harness_commands_campaign.md](references/harness_commands_campaign.md) | ``bin/harness lift campaign``: delta-based lift campaign bookkeeping |
| `harness.commands.clone` | [references/harness_commands_clone.md](references/harness_commands_clone.md) | ``bin/harness lift clone``: generate a self-contained clone of a duplicate lift |
| `harness.commands.companion_check` | [references/harness_commands_companion_check.md](references/harness_commands_companion_check.md) | Evidence gate CLI for a caller's declared EMI companion static calls |
| `harness.commands.compiler_variants` | [references/harness_commands_compiler_variants.md](references/harness_commands_compiler_variants.md) | Compiler variant catalog inspection and lifecycle commands |
| `harness.commands.data_scan` | [references/harness_commands_data_scan.md](references/harness_commands_data_scan.md) | Report unlabeled in-image data regions referenced by lifted functions |
| `harness.commands.decomp_status` | [references/harness_commands_decomp_status.md](references/harness_commands_decomp_status.md) | Report the live matching status of every tracked C lift |
| `harness.commands.docs.drift` | [references/harness_commands_docs_drift.md](references/harness_commands_docs_drift.md) | Report documentation drift against code and CLI evidence |
| `harness.commands.doctor` | [references/harness_commands_doctor.md](references/harness_commands_doctor.md) | Validate that the local reverse-engineering setup is ready to use |
| `harness.commands.emi_target` | [references/harness_commands_emi_target.md](references/harness_commands_emi_target.md) | Preview or create one conservative EMI analysis target |
| `harness.commands.flag_search` | [references/harness_commands_flag_search.md](references/harness_commands_flag_search.md) | Search the reviewed compiler flag catalog for one target-qualified function |
| `harness.commands.gate` | [references/harness_commands_gate.md](references/harness_commands_gate.md) | Combined per-selector native and target metadata lift gates |
| `harness.commands.index` | [references/harness_commands_index.md](references/harness_commands_index.md) | Rebuild the generated cross-target reverse index |
| `harness.commands.lift` | [references/harness_commands_lift.md](references/harness_commands_lift.md) | Target-qualified entry points for the one-function lifting loop |
| `harness.commands.lift_batch` | [references/harness_commands_lift_batch.md](references/harness_commands_lift_batch.md) | Select a batch of lift lanes across targets with the measured screens |
| `harness.commands.metadata` | [references/harness_commands_metadata.md](references/harness_commands_metadata.md) | List authored function metadata or check it against a fresh native comparison |
| `harness.commands.next_lift` | [references/harness_commands_next_lift.md](references/harness_commands_next_lift.md) | Return the first liftable candidate for a target in one call |
| `harness.commands.patch` | [references/harness_commands_patch.md](references/harness_commands_patch.md) | Expose target-scoped patch operations through the shared harness command runner |
| `harness.commands.permute` | [references/harness_commands_permute.md](references/harness_commands_permute.md) | Prepare and run the repository's explicitly configured decomp-permuter |
| `harness.commands.plans` | [references/harness_commands_plans.md](references/harness_commands_plans.md) | Parse persistent Markdown plans and dispatch reviewed consolidation |
| `harness.commands.psyq` | [references/harness_commands_psyq.md](references/harness_commands_psyq.md) | Narrow compatibility surface for Psy-Q signature evidence |
| `harness.commands.psyq_import` | [references/harness_commands_psyq_import.md](references/harness_commands_psyq_import.md) | Stage the PsyQ 4.7 build-header baseline |
| `harness.commands.rev_query` | [references/harness_commands_rev_query.md](references/harness_commands_rev_query.md) | Query the generated cross-target reverse index |
| `harness.commands.rz_project` | [references/harness_commands_rz_project.md](references/harness_commands_rz_project.md) | ``bin/harness analysis rz-project`` command surface |
| `harness.commands.scratchpad` | [references/harness_commands_scratchpad.md](references/harness_commands_scratchpad.md) | Create a public decomp.me scratch from one target-qualified lift |
| `harness.commands.setup` | [references/harness_commands_setup.md](references/harness_commands_setup.md) | Stage authorized BOF3 media and local reverse-engineering dependencies |
| `harness.commands.splat` | [references/harness_commands_splat.md](references/harness_commands_splat.md) | Run Splat for exactly one manifest-owned target |
| `harness.commands.str_media` | [references/harness_commands_str_media.md](references/harness_commands_str_media.md) | Inspect, validate, or convert one extracted STR stream |
| `harness.commands.sweep` | [references/harness_commands_sweep.md](references/harness_commands_sweep.md) | ``bin/harness lift sweep``: measure many clean-C candidate shapes in one call |
| `harness.commands.symbols` | [references/harness_commands_symbols.md](references/harness_commands_symbols.md) | Target-local symbol map commands |
| `harness.commands.text` | [references/harness_commands_text.md](references/harness_commands_text.md) | ``bin/harness text``: repository-owned BOF3 area dialogue text tooling |
| `harness.commands.textures` | [references/harness_commands_textures.md](references/harness_commands_textures.md) | Build and dispatch the Rust BOF3 texture component |
| `harness.commands.tool` | [references/harness_commands_tool.md](references/harness_commands_tool.md) | Dispatch one repository-owned executable toolchain |
| `harness.commands.validate_sources` | [references/harness_commands_validate_sources.md](references/harness_commands_validate_sources.md) | Validate every tracked lift has required metadata and a linked diff |
| `harness.config ActionInput / ActionOutput` | [references/harness_config.md](references/harness_config.md) | Pydantic v2 request/response contracts for CLI and JSON pipe control |
| `harness.emi.archive` | [references/harness_emi_archive.md](references/harness_emi_archive.md) | ``bin/harness emi archive``: repository-owned EMI archive operations |
| `harness.logging` | [references/harness_logging.md](references/harness_logging.md) | unified operational output plus ported llamacpp logging |
| `harness.macros.cli` | [references/harness_macros_cli.md](references/harness_macros_cli.md) | List current macros facts or check their mechanical consistency |
| `harness.media.disc` | [references/harness_media_disc.md](references/harness_media_disc.md) | ``bin/harness media disc``: repository-owned disc inspection and extraction |
| `harness.naming.cli` | [references/harness_naming_cli.md](references/harness_naming_cli.md) | List current naming facts, check their consistency or rename one spelling |
| `harness.pages.cli` | [references/harness_pages_cli.md](references/harness_pages_cli.md) | Command-line interface for progress pages and the main-push hook |
| `harness.reconstruction.cli` | [references/harness_reconstruction_cli.md](references/harness_reconstruction_cli.md) | Adapt reconstruction arguments to preparation, generation and reporting |
| `harness.registry / harness.domain.registry` | [references/harness_registry_cache.md](references/harness_registry_cache.md) | OO in-memory cache adapter and registry lookups |
| `harness.repository` | [references/harness_repository.md](references/harness_repository.md) | sole owner of SQLite CRUD via SQLAlchemy 2.0 ORM and Pydantic v2 schemas |
| `harness.runtime.cli` | [references/harness_runtime_cli.md](references/harness_runtime_cli.md) | Command transport for isolated PCSX-Redux evidence missions |
| `harness.types.cli` | [references/harness_types_cli.md](references/harness_types_cli.md) | List current types facts or check their mechanical consistency |
