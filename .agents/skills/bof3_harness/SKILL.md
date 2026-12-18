---
name: bof3-harness
description: Operate BOF3 Python harness via bin/harness argv or JSON ActionInput/ActionOutput pipe; module references for fast correct calls.
---

# BOF3 Harness

Purpose: Route BOF3 reverse-engineering, lifting, naming, media and validation work through harness command tree, repository storage, and Pydantic contracts.

Basic instructions: run commands through `sh .agents/skills/bof3_harness/scripts/run.sh <domain> <action> ...` or `bin/harness`; read matching reference before invoking module; use JSON pipe control when structured output or automated control is needed.

## Elements

| Element | Reference | Purpose |
| --- | --- | --- |
| `harness.analysis.carve` | [references/harness_analysis_carve.md](references/harness_analysis_carve.md) | cross-target index, query and readiness evidence |
| `harness.analysis.datacandidates` | [references/harness_analysis_datacandidates.md](references/harness_analysis_datacandidates.md) | cross-target index, query and readiness evidence |
| `harness.analysis.datalabels` | [references/harness_analysis_datalabels.md](references/harness_analysis_datalabels.md) | cross-target index, query and readiness evidence |
| `harness.cleanup.cli` | [references/harness_cleanup_cli.md](references/harness_cleanup_cli.md) | assess or remove disposable local outputs |
| `harness.combiner.cli` | [references/harness_combiner_cli.md](references/harness_combiner_cli.md) | source membership, relationships and native checks |
| `harness.command` | [references/harness_command.md](references/harness_command.md) | Pydantic CommandNode/CommandRegistry decorator CLI framework adapted from llamacpp: `add_command_nodes`, `dispatch_parser`, `@registry |
| `harness.commands.agent` | [references/harness_commands_agent.md](references/harness_commands_agent.md) | instruction evidence for one agent mission |
| `harness.commands.agent_run` | [references/harness_commands_agent_run.md](references/harness_commands_agent_run.md) | deterministic parent-owned lift diagnosis and audit |
| `harness.commands.analysis_readiness` | [references/harness_commands_analysis_readiness.md](references/harness_commands_analysis_readiness.md) | cross-target index, query and readiness evidence |
| `harness.commands.audio` | [references/harness_commands_audio.md](references/harness_commands_audio.md) | build, run and package the Rust BOF3 audio tools |
| `harness.commands.boundary` | [references/harness_commands_boundary.md](references/harness_commands_boundary.md) | cross-target index, query and readiness evidence |
| `harness.commands.build` | [references/harness_commands_build.md](references/harness_commands_build.md) | compile all lifts, one target, or one function |
| `harness.commands.build_payload` | [references/harness_commands_build_payload.md](references/harness_commands_build_payload.md) | compile all lifts, one target, or one function |
| `harness.commands.campaign` | [references/harness_commands_campaign.md](references/harness_commands_campaign.md) | target-qualified one-function lifting loop |
| `harness.commands.clone` | [references/harness_commands_clone.md](references/harness_commands_clone.md) | target-qualified one-function lifting loop |
| `harness.commands.companion_check` | [references/harness_commands_companion_check.md](references/harness_commands_companion_check.md) | target-qualified one-function lifting loop |
| `harness.commands.compiler_variants` | [references/harness_commands_compiler_variants.md](references/harness_commands_compiler_variants.md) | compile all lifts, one target, or one function |
| `harness.commands.data_scan` | [references/harness_commands_data_scan.md](references/harness_commands_data_scan.md) | cross-target index, query and readiness evidence |
| `harness.commands.decomp_status` | [references/harness_commands_decomp_status.md](references/harness_commands_decomp_status.md) | target-qualified one-function lifting loop |
| `harness.commands.docs.drift` | [references/harness_commands_docs_drift.md](references/harness_commands_docs_drift.md) | generated split/symbol inputs and source validation |
| `harness.commands.doctor` | [references/harness_commands_doctor.md](references/harness_commands_doctor.md) | inspect repository prerequisites and built tools |
| `harness.commands.emi_target` | [references/harness_commands_emi_target.md](references/harness_commands_emi_target.md) | EMI target and archive operations |
| `harness.commands.flag_search` | [references/harness_commands_flag_search.md](references/harness_commands_flag_search.md) | target-qualified one-function lifting loop |
| `harness.commands.gate` | [references/harness_commands_gate.md](references/harness_commands_gate.md) | target-qualified one-function lifting loop |
| `harness.commands.index` | [references/harness_commands_index.md](references/harness_commands_index.md) | cross-target index, query and readiness evidence |
| `harness.commands.lift` | [references/harness_commands_lift.md](references/harness_commands_lift.md) | target-qualified one-function lifting loop |
| `harness.commands.lift_batch` | [references/harness_commands_lift_batch.md](references/harness_commands_lift_batch.md) | target-qualified one-function lifting loop |
| `harness.commands.metadata` | [references/harness_commands_metadata.md](references/harness_commands_metadata.md) | generated split/symbol inputs and source validation |
| `harness.commands.next_lift` | [references/harness_commands_next_lift.md](references/harness_commands_next_lift.md) | target-qualified one-function lifting loop |
| `harness.commands.patch` | [references/harness_commands_patch.md](references/harness_commands_patch.md) | list, apply, check and revert target patch folders |
| `harness.commands.permute` | [references/harness_commands_permute.md](references/harness_commands_permute.md) | target-qualified one-function lifting loop |
| `harness.commands.plans` | [references/harness_commands_plans.md](references/harness_commands_plans.md) | persistent repository plan management |
| `harness.commands.psyq` | [references/harness_commands_psyq.md](references/harness_commands_psyq.md) | PsyQ signature evidence and build header staging |
| `harness.commands.psyq_import` | [references/harness_commands_psyq_import.md](references/harness_commands_psyq_import.md) | PsyQ signature evidence and build header staging |
| `harness.commands.rev_query` | [references/harness_commands_rev_query.md](references/harness_commands_rev_query.md) | cross-target index, query and readiness evidence |
| `harness.commands.rz_project` | [references/harness_commands_rz_project.md](references/harness_commands_rz_project.md) | cross-target index, query and readiness evidence |
| `harness.commands.scratchpad` | [references/harness_commands_scratchpad.md](references/harness_commands_scratchpad.md) | cross-target index, query and readiness evidence |
| `harness.commands.setup` | [references/harness_commands_setup.md](references/harness_commands_setup.md) | prepare and build repository toolchains |
| `harness.commands.splat` | [references/harness_commands_splat.md](references/harness_commands_splat.md) | generated split/symbol inputs and source validation |
| `harness.commands.str_media` | [references/harness_commands_str_media.md](references/harness_commands_str_media.md) | PS-X disc and STR media operations |
| `harness.commands.sweep` | [references/harness_commands_sweep.md](references/harness_commands_sweep.md) | target-qualified one-function lifting loop |
| `harness.commands.symbols` | [references/harness_commands_symbols.md](references/harness_commands_symbols.md) | generated split/symbol inputs and source validation |
| `harness.commands.text` | [references/harness_commands_text.md](references/harness_commands_text.md) | text extraction, analysis, safe edits, corpus search and source coverage |
| `harness.commands.textures` | [references/harness_commands_textures.md](references/harness_commands_textures.md) | index, query, verify, unpack, and pack BOF3 graphics |
| `harness.commands.tool` | [references/harness_commands_tool.md](references/harness_commands_tool.md) | cross-target index, query and readiness evidence |
| `harness.commands.validate_sources` | [references/harness_commands_validate_sources.md](references/harness_commands_validate_sources.md) | generated split/symbol inputs and source validation |
| `harness.config ActionInput / ActionOutput` | [references/harness_config.md](references/harness_config.md) | JSON argv CLI contract and ActionInput/ActionOutput Pydantic models |
| `harness.emi.archive` | [references/harness_emi_archive.md](references/harness_emi_archive.md) | EMI target and archive operations |
| `harness.logging` | [references/harness_logging.md](references/harness_logging.md) | Operational HarnessLog JSON/text/receipt emission plus Logger singleton/ColorFormatter |
| `harness.macros.cli` | [references/harness_macros_cli.md](references/harness_macros_cli.md) | macro facts and native consumer checks |
| `harness.media.disc` | [references/harness_media_disc.md](references/harness_media_disc.md) | PS-X disc and STR media operations |
| `harness.naming.cli` | [references/harness_naming_cli.md](references/harness_naming_cli.md) | current naming facts and mechanical checks |
| `harness.pages.cli` | [references/harness_pages_cli.md](references/harness_pages_cli.md) | export and publish decompilation progress |
| `harness.reconstruction.cli` | [references/harness_reconstruction_cli.md](references/harness_reconstruction_cli.md) | prepare the 118-function corpus or run a bounded plugin pilot |
| `harness.registry / harness.domain.registry` | [references/harness_registry_cache.md](references/harness_registry_cache.md) | Command tree and domain resolution with OO InMemoryCache adapter |
| `harness.repository` | [references/harness_repository.md](references/harness_repository.md) | SQLAlchemy/Pydantic SQLite repository storage: reverse index, status cache, rename receipts |
| `harness.runtime.cli` | [references/harness_runtime_cli.md](references/harness_runtime_cli.md) | bounded PCSX-Redux command and capture missions |
| `harness.types.cli` | [references/harness_types_cli.md](references/harness_types_cli.md) | current type declarations, uses and representation checks |
