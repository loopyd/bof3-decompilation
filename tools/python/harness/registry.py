"""Declarative harness domain/action registry; execution stays with each owner."""

from __future__ import annotations

from collections.abc import Mapping, Sequence
from types import MappingProxyType

from .repository.memory import InMemoryCache
from .common.dispatch import Action, Domain

_LIFT = "harness.commands.lift"


def _lift(name: str, help: str) -> Action:
    return Action(
        help,
        _LIFT,
        kind="passthrough",
    )


_PRUNE_TABLES = """calls cross_target_calls data_references duplicate_groups duplicate_members
function_candidates functions relocation_fingerprints
macro_definitions macro_input_fingerprints macro_templates macro_uses metadata pi_events pi_files pi_grams
pi_metric_dimensions pi_metrics pi_postings psyq_evidence rename_metadata rename_plans rename_receipts
rename_records selected_map_fingerprints source_fingerprints status_inspections status_metadata status_results
symbols targets type_candidates type_conflicts type_constraints type_declaration_occurrences type_declarations
type_fields type_input_fingerprints type_occurrences type_usages unconfirmed_candidates unresolved_calls xrefs""".split()


DOMAINS: Mapping[str, Domain] = {
    "database": Domain(
        "report and prune the central reverse store",
        task_delegation="database maintenance and model-scoped pruning",
        workflow="Report first. Apply only a reviewed plan with the same scope and explicit apply:true.",
        actions={
            "maintenance": Action(
                "inspect all models and optionally prune or compact",
                "harness.commands.database",
                kind="passthrough",
            ),
            "prune": Action(
                "inspect or prune one model",
                "harness.commands.database",
                kind="passthrough",
            ),
            **{
                f"prune-{table.replace('_', '-')}": Action(
                    f"inspect or prune {table}",
                    "harness.commands.database",
                    kind="passthrough",
                )
                for table in _PRUNE_TABLES
            },
        },
    ),
    "pi": Domain(
        "inspect authorized Pi session ledgers",
        task_delegation="session metrics and indexed tool-event search",
        workflow=(
            "Use ledger with an explicit parent and time window. Use search with "
            "one or more keywords for scoped event metadata, not message bodies."
        ),
        actions={
            "ledger": Action(
                "summarize scoped Pi sessions and child runs", "harness.pi.cli"
            ),
            "search": Action(
                "search indexed Pi events by keyword", "harness.pi.search"
            ),
            "aggregate": Action(
                "group scoped session metrics by indexed dimensions",
                "harness.pi.aggregate",
            ),
        },
    ),
    "cleanup": Domain(
        "assess or remove disposable local outputs",
        task_delegation="repository output cleanup and workspace hygiene",
        actions={},
        passthrough=Action(
            "remove stale outputs with optional history, evidence and worktree scopes",
            "harness.cleanup.cli",
            kind="passthrough",
        ),
    ),
    "pages": Domain(
        "export and publish decompilation progress",
        task_delegation="progress page export and publishing",
        actions={},
        passthrough=Action(
            "build progress pages or export reviewed public data",
            "harness.pages.cli",
            kind="passthrough",
        ),
    ),
    "setup": Domain(
        "prepare and build repository toolchains",
        task_delegation="toolchain setup and component installation",
        actions={},
        passthrough=Action(
            "prepare repository toolchains",
            "harness.commands.setup",
            kind="passthrough",
        ),
    ),
    "doctor": Domain(
        "inspect repository prerequisites and built tools",
        task_delegation="environment and prerequisite diagnostics",
        actions={},
        passthrough=Action(
            "inspect setup health",
            "harness.commands.doctor",
            kind="passthrough",
        ),
    ),
    "catalog": Domain(
        "inspect live harness actions and fields",
        task_delegation="action discovery, input fields and examples",
        actions={},
        passthrough=Action(
            "list actions or describe one node without executing it",
            "harness.commands.catalog",
            kind="passthrough",
        ),
    ),
    "runtime": Domain(
        "bounded PCSX-Redux command and capture missions",
        workflow=(
            "Read mission bounds (`$psx-emulator`). Use `command=run` "
            "with BIOS, fresh output, one mission or script and an entry point. Pass mission "
            "strings in `argument`. Inspect the receipt in `result`."
        ),
        task_delegation="emulator mission control and capture",
        actions={},
        passthrough=Action(
            "inspect or execute an emulator mission",
            "harness.runtime.cli",
            kind="passthrough",
        ),
    ),
    "context": Domain(
        "instruction evidence for one agent mission",
        task_delegation="one role prefill and targeted evidence refill",
        actions={},
        passthrough=Action(
            "assemble bounded worker/cleanup/reverse/review context",
            "harness.commands.agent",
            kind="passthrough",
        ),
    ),
    "analysis": Domain(
        "cross-target index, query and readiness evidence",
        task_delegation="cross-target analysis, queries and leaf inspection",
        actions={
            "index": Action(
                "rebuild or recover the fresh cross-target query cache",
                "harness.commands.index",
            ),
            "query": Action(
                "query fresh indexed evidence",
                "harness.commands.rev_query",
            ),
            "readiness": Action(
                "bounded aggregate readiness over fresh evidence",
                "harness.commands.analysis_readiness",
            ),
            "boundary": Action(
                "research function/global conflicts without the reverse index",
                "harness.commands.boundary",
            ),
            "scan": Action(
                "scan an image for structured data",
                "harness.commands.data_scan",
            ),
            "data-labels": Action(
                "flag asm subsegments whose bytes are decisively data",
                "harness.analysis.datalabels",
            ),
            "data-candidates": Action(
                "rank unlifted asm ranges that look like data, not functions",
                "harness.analysis.datacandidates",
            ),
            "carve": Action(
                "probe a bin->asm carve in isolation (evidence only)",
                "harness.analysis.carve",
            ),
            "scratchpad": Action(
                "manage decomp.me scratchpad artifacts",
                "harness.commands.scratchpad",
            ),
            "rz-project": Action(
                "isolated Rizin analyze/status/open",
                "harness.commands.rz_project",
            ),
            "rizin": Action(
                "run the pinned local Rizin analyzer",
                "harness.commands.tool",
                kind="fixed",
                name="rizin",
            ),
            "spimdisasm": Action(
                "run the pinned spimdisasm disassembler",
                "harness.commands.tool",
                kind="fixed",
                name="spimdisasm",
            ),
            "machinecode": Action(
                "derive bounded MIPS-I leaf schedules from function bytes",
                "harness.commands.analysis_machinecode",
            ),
        },
    ),
    "audio": Domain(
        "build, run and package the Rust BOF3 audio tools",
        workflow=(
            "Extract banks or music, edit the package, pack into a fresh directory and verify "
            "against the original. Keep archive and cue identities."
        ),
        task_delegation="audio toolchain build and operation dispatch",
        actions={
            "build": Action(
                "build the audio workspace and optionally run an audio operation",
                "harness.commands.audio",
                entry="build_main",
            ),
            "export-driver": Action(
                "build the standalone audio driver for development",
                "harness.commands.audio",
                entry="driver_main",
            ),
            **{
                name: Action(
                    f"run Rust audio {name}",
                    "harness.commands.audio",
                    kind="passthrough",
                )
                for name in (
                    "package",
                    "doctor",
                    "index",
                    "query",
                    "map",
                    "extract",
                    "render",
                    "pack",
                    "compile",
                    "verify",
                )
            },
        },
    ),
    "build": Domain(
        "compile all lifts, one target, or one function",
        task_delegation="compilation, payloads, variants, object inspection and prelude",
        actions={
            "payload": Action(
                "build a verified hybrid executable or resident EMI payload",
                "harness.commands.build_payload",
            ),
            "variants": Action(
                "resolve and stage per-object compiler variants",
                "harness.commands.compiler_variants",
            ),
            "object": Action(
                "inspect or extract one ELF32 MIPS relocatable object",
                "harness.commands.build_object",
            ),
            "prelude": Action(
                "emit or stage the explicit C89 typedef prelude",
                "harness.commands.build_prelude",
            ),
        },
        passthrough=Action(
            "build all lifts, one TARGET, or one TARGET@0xADDRESS",
            "harness.commands.build",
            kind="passthrough",
        ),
    ),
    "combiner": Domain(
        "source membership, relationships and native checks",
        task_delegation="source grouping, membership and native checks",
        actions={},
        passthrough=Action(
            "list invocation_families by target, definition and compiler profile; review variant_candidates and source_members; check native consumers with explicit selectors",
            "harness.combiner.cli",
            kind="passthrough",
        ),
    ),
    "decomp": Domain(
        "deterministic parent-owned lift diagnosis and audit",
        task_delegation="decompilation diagnosis and audit",
        actions={
            "diagnose": Action(
                "diagnose one parent lift request",
                "harness.commands.agent_run",
                kind="passthrough",
            ),
            "audit": Action(
                "audit retained lift candidates",
                "harness.commands.agent_run",
                kind="passthrough",
            ),
        },
    ),
    "emi": Domain(
        "EMI target and archive operations",
        task_delegation="EMI target and archive operations",
        actions={
            "target": Action(
                "preview or create one EMI target",
                "harness.commands.emi_target",
            ),
            "archive": Action(
                "list, extract or repack EMI archives",
                "harness.emi.archive",
            ),
        },
    ),
    "lift": Domain(
        "target-qualified one-function lifting loop",
        task_delegation="lifting, matching, promotion and campaign selection",
        actions={
            "asm-diff": _lift("asm-diff", "compare one authored lift's assembly"),
            "asm-compare": _lift(
                "asm-compare", "print aligned original and current assembly"
            ),
            "byte-match": _lift("byte-match", "compare one authored lift's bytes"),
            "m2c": _lift("m2c", "emit a C seed for one function"),
            "m2ctx": _lift("m2ctx", "emit the target context for one function"),
            "promote": _lift("promote", "validate a canonical candidate"),
            "flag-search": Action(
                "rank known compiler flag profiles",
                "harness.commands.flag_search",
            ),
            "permute": Action(
                "source-shape search",
                "harness.commands.permute",
            ),
            "status": Action(
                "audit exact/partial/invalid lifts",
                "harness.commands.decomp_status",
            ),
            "companion-check": Action(
                "gate a lift through a declared EMI companion call",
                "harness.commands.companion_check",
            ),
            "gate": Action(
                "run the combined per-selector native gates",
                "harness.commands.gate",
            ),
            "clone": Action(
                "generate a self-contained clone of a byte-identical duplicate lift",
                "harness.commands.clone",
            ),
            "packet": Action(
                "collect pinned lane evidence or finalize a retained source with findings",
                "harness.commands.lane_packet",
            ),
            "first-pass": Action(
                "measure supported compiler probes before model dispatch",
                "harness.commands.first_pass",
            ),
            "family": Action(
                "measure a pinned family of named C edits and report assembly changes",
                "harness.commands.sweep_family",
            ),
            "sweep": Action(
                "measure many clean-C candidate shapes in one call",
                "harness.commands.sweep",
            ),
            "next": Action(
                "select the next easiest lift candidate",
                "harness.commands.next_lift",
            ),
            "batch": Action(
                "select disjoint lift lanes with the data-head and SDK screens",
                "harness.commands.lift_batch",
            ),
            "campaign": Action(
                "delta-based lift campaign bookkeeping",
                "harness.commands.campaign",
            ),
        },
    ),
    "macros": Domain(
        "macro facts and native consumer checks",
        task_delegation="macro facts, templates and consumer checks",
        actions={},
        passthrough=Action(
            "inspect definitions and uses; byte-repeats reports whole-function similarity and ordinal_stems alongside blocks. Check consumers separately from native gates",
            "harness.macros.cli",
            kind="passthrough",
        ),
    ),
    "media": Domain(
        "PS-X disc and STR media operations",
        task_delegation="disc and STR media operations",
        actions={
            "disc": Action(
                "inspect and extract original disc files",
                "harness.media.disc",
            ),
            "str": Action(
                "inspect, validate or convert STR media",
                "harness.commands.str_media",
            ),
        },
    ),
    "naming": Domain(
        "current naming facts and mechanical checks",
        task_delegation="function and symbol identity naming",
        actions={},
        passthrough=Action(
            "list naming facts or check current identities and consumers",
            "harness.naming.cli",
            kind="passthrough",
        ),
    ),
    "plans": Domain(
        "persistent repository plan management",
        task_delegation="persistent repository planning",
        actions={},
        passthrough=Action(
            "persistent repository plan management",
            "harness.commands.plans",
            kind="passthrough",
        ),
    ),
    "psyq": Domain(
        "PsyQ signature evidence and build header staging",
        task_delegation="PsyQ signature scanning and import",
        actions={
            "scan": Action(
                "scan reused PsyQ signatures",
                "harness.commands.psyq",
                kind="passthrough",
            ),
            "calls": Action(
                "list PsyQ signature calls",
                "harness.commands.psyq",
                kind="passthrough",
            ),
            "proposal": Action(
                "emit a PsyQ signature proposal",
                "harness.commands.psyq",
                kind="passthrough",
            ),
            "import": Action(
                "stage PsyQ build headers",
                "harness.commands.psyq_import",
            ),
        },
    ),
    "source": Domain(
        "generated split/symbol inputs and source validation",
        task_delegation="source metadata, splat, symbols and validation",
        actions={
            "metadata": Action(
                "list authored function claims or check current native measurements",
                "harness.commands.metadata",
            ),
            "splat": Action(
                "regenerate reviewed segment output",
                "harness.commands.splat",
            ),
            "symbols": Action(
                "map check/normalize, bindings and PsyQ import",
                "harness.commands.symbols",
            ),
            "validate": Action(
                "validate source ownership and generated snapshots",
                "harness.commands.validate_sources",
            ),
        },
    ),
    "objects": Domain(
        "inspect, edit and verify qualified BOF3 object records",
        workflow="Index original EMI archives. Export records, change edits.json and import into a fresh directory. Verify the candidate against the originals.",
        task_delegation="object catalog, reconstruction and verification",
        actions={
            "build": Action(
                "build the objects component",
                "harness.commands.objects",
                entry="build_main",
            ),
            "index": Action(
                "index entries and supported AREA geometry",
                "harness.commands.objects",
                kind="passthrough",
            ),
            "query": Action(
                "select an entry or mesh",
                "harness.commands.objects",
                kind="passthrough",
            ),
            "export": Action(
                "export an editable object package",
                "harness.commands.objects",
                kind="passthrough",
            ),
            "import": Action(
                "rebuild archives from field edits",
                "harness.commands.objects",
                kind="passthrough",
            ),
            "verify": Action(
                "compare candidate archives with requested edits",
                "harness.commands.objects",
                kind="passthrough",
            ),
            "package": Action(
                "export Rust sources and native headers",
                "harness.commands.objects",
                kind="passthrough",
            ),
        },
    ),
    "textures": Domain(
        "index, query, verify, unpack, and pack BOF3 graphics",
        workflow=(
            "Unpack a classified source. Edit its PNG or APNG, preserve palette and layout, pack "
            "to fresh output, then reopen and verify."
        ),
        task_delegation="texture build, packaging, extraction and verification",
        actions={
            "build": Action(
                "build the texture component",
                "harness.commands.textures",
                entry="build_main",
            ),
            "categories": Action(
                "list graphics categories",
                "harness.commands.textures",
                kind="passthrough",
            ),
            "ranges": Action(
                "report qualified physical graphics fields",
                "harness.commands.textures",
                kind="passthrough",
            ),
            "index": Action(
                "index original US graphics",
                "harness.commands.textures",
                kind="passthrough",
            ),
            "query": Action(
                "query a fresh graphics catalog",
                "harness.commands.textures",
                kind="passthrough",
            ),
            "unpack": Action(
                "export a self-contained editable asset package",
                "harness.commands.textures",
                kind="passthrough",
            ),
            "pack": Action(
                "reconstruct archives from an asset package",
                "harness.commands.textures",
                kind="passthrough",
            ),
            "frame": Action(
                "publish a rectangle source-frame derivative",
                "harness.commands.textures",
                kind="passthrough",
            ),
            "verify": Action(
                "report independent graphics verification properties",
                "harness.commands.textures",
                kind="passthrough",
            ),
            "coverage": Action(
                "report complete-source and logical graphics coverage",
                "harness.commands.textures",
                kind="passthrough",
            ),
            "package": Action(
                "export Rust sources and build instructions",
                "harness.commands.textures",
                kind="passthrough",
            ),
        },
    ),
    "text": Domain(
        "text extraction, analysis, safe edits, corpus search and source coverage",
        workflow=(
            "Index the original EMI. Extract one entry, edit bank JSON, validate, then pack "
            "against the same original and entry. Preserve control tokens and shared rows. Read "
            "the exported file for dialogue, stdout for status."
        ),
        task_delegation="text builds, packaging, corpus extraction, indexing, query and validation",
        actions={
            "build": Action(
                "build the text workspace",
                "harness.commands.text",
                entry="build_main",
            ),
            "package": Action(
                "export Rust sources and build instructions",
                "harness.commands.text",
                kind="passthrough",
            ),
            "coverage": Action(
                "account for complete extracted inputs and unresolved text coverage",
                "harness.commands.text",
                kind="passthrough",
            ),
            "extract-corpus": Action(
                "export supported text layouts into a new destination tree",
                "harness.commands.text",
                kind="passthrough",
            ),
            "analyze": Action(
                "describe original text allocations, commands and shared references",
                "harness.commands.text",
                kind="passthrough",
            ),
            "prepare": Action(
                "prepare corpus search artifacts from extracted US archives",
                "harness.commands.text",
                kind="passthrough",
            ),
            "index": Action(
                "list the text subfiles of an EMI archive and their classes",
                "harness.commands.text",
                kind="passthrough",
            ),
            "extract": Action(
                "write one text block or raw-text instance as an editable JSON document",
                "harness.commands.text",
                kind="passthrough",
            ),
            "validate": Action(
                "check an edited dialogue text document",
                "harness.commands.text",
                kind="passthrough",
            ),
            "scan": Action(
                "latch candidate raw-text runs in every subfile (heuristic leads)",
                "harness.commands.text",
                kind="passthrough",
            ),
            "probe": Action(
                "probe every subfile for text-bank structure",
                "harness.commands.text",
                kind="passthrough",
            ),
            "windows": Action(
                "build the classified-window registry",
                "harness.commands.text",
                kind="passthrough",
            ),
            "vocabulary": Action(
                "derive the readability vocabulary from the verified rows",
                "harness.commands.text",
                kind="passthrough",
            ),
            "readability": Action(
                "apply the readability rule to text (a calibration diagnostic)",
                "harness.commands.text",
                kind="passthrough",
            ),
            "payloads": Action(
                "list the payloads the inventory identifies, per archive",
                "harness.commands.text",
                kind="passthrough",
            ),
            "verify": Action(
                "round-trip every text subfile of a known class",
                "harness.commands.text",
                kind="passthrough",
            ),
            "map": Action(
                "map text-versus-data roles across every archive (read-only)",
                "harness.commands.text",
                kind="passthrough",
            ),
            "build-index": Action(
                "build or check the retained corpus text index",
                "harness.commands.text",
                kind="passthrough",
            ),
            "search": Action(
                "search the retained corpus text index",
                "harness.commands.text",
                kind="passthrough",
            ),
            "pack": Action(
                "repack an edited JSON document into a separate EMI output",
                "harness.commands.text",
                kind="passthrough",
            ),
            "query": Action(
                "list, search or scan text; --class heuristic searches raw-text instances",
                "harness.commands.text",
                kind="passthrough",
            ),
        },
    ),
    "types": Domain(
        "current type declarations, uses and representation checks",
        task_delegation="type declarations, usages, constraints and inference",
        actions={},
        passthrough=Action(
            "current type declarations, uses and representation checks",
            "harness.types.cli",
            kind="passthrough",
        ),
    ),
}


class CommandCatalog:
    """Resolve command owners within a single domain catalog."""

    def __init__(self, domains: Mapping[str, Domain]) -> None:
        self.domains = MappingProxyType(dict(domains))
        self.cache: InMemoryCache[tuple[str, ...], Domain | Action | None] = (
            InMemoryCache("harness.registry.commands", maxsize=2048)
        )

    def lookup_domain(self, name: str) -> Domain | None:
        return self.cache.get_or_load(("domain", name), lambda: self.domains.get(name))

    def lookup_action(self, domain_name: str, action_name: str) -> Action | None:
        domain = self.lookup_domain(domain_name)
        if domain is None:
            return None
        return self.cache.get_or_load(
            ("action", domain_name, action_name),
            lambda: domain.actions.get(action_name),
        )

    def lookup_passthrough(self, domain_name: str) -> Action | None:
        domain = self.lookup_domain(domain_name)
        if domain is None:
            return None
        return self.cache.get_or_load(
            ("passthrough", domain_name), lambda: domain.passthrough
        )

    def resolve(self, words: Sequence[str]) -> tuple[str, str | None, Action]:
        if len(words) not in (1, 2):
            raise ValueError(f"invalid registry node: {' '.join(words)}")
        domain = words[0]
        name = words[1] if len(words) == 2 else None
        action = (
            self.lookup_passthrough(domain)
            if name is None
            else self.lookup_action(domain, name)
        )
        if action is None:
            raise ValueError(f"unknown registry node: {' '.join(words)}")
        return domain, name, action


COMMANDS = CommandCatalog(DOMAINS)
