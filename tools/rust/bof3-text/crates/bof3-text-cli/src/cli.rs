//! Command line interface for the dialogue text tool.

use std::fs;
use std::path::{Path, PathBuf};

use clap::{ArgAction, Parser, Subcommand};

use crate::{inputs, logging};
use artifacts::{
    known_payloads, run_payloads, run_prepare, run_readability, run_vocabulary, run_windows,
    vocabulary, window_index,
};
use bof3_text::{
    Error, Result,
    catalog::{Source, TextClass},
    discovery,
    search::SearchQuery,
};
use edits::{run_extract, run_pack, run_validate};
use reports::{QueryOptions, run_index, run_map, run_probe, run_query, run_scan, run_verify};
use retained::{run_build_index, run_search};

mod artifacts;
mod edits;
mod reports;
mod retained;

/// BOF3 text banks (dialogue and battle/system): index, extract, validate, query, pack.
#[derive(Debug, Parser)]
#[command(name = "bof3-text", version, about, long_about = None)]
pub struct Cli {
    /// Payload inventory: families known not to be text, skipped before they are parsed
    #[arg(
        long,
        global = true,
        default_value = "out/text-payloads/inventory.json"
    )]
    pub payloads: PathBuf,
    /// Search without the payload exclusion (for comparison only)
    #[arg(long, global = true)]
    pub no_payloads: bool,
    /// Report every candidate the scanner forms, without the readability floor (comparison only)
    #[arg(long, global = true)]
    pub no_readable: bool,
    /// Vocabulary the readability rule checks its words against
    #[arg(
        long,
        global = true,
        default_value = "out/text-vocabulary/vocabulary.json"
    )]
    pub vocabulary: PathBuf,
    /// Report words without checking them against the vocabulary (comparison only)
    #[arg(long, global = true)]
    pub no_vocabulary: bool,

    /// Increase log verbosity: -v info, -vv debug, -vvv/-vvvv trace
    #[arg(short = 'v', long = "verbose", action = ArgAction::Count, global = true)]
    pub verbose: u8,
    /// Disable coloured output (also honours NO_COLOR)
    #[arg(short = 'n', long = "no-color", global = true)]
    pub no_color: bool,
    /// Emit JSON for command output and for log records
    #[arg(long = "json", global = true)]
    pub json: bool,
    #[command(subcommand)]
    pub mode: Mode,
}

#[derive(Debug, Subcommand)]
pub enum Mode {
    #[command(about = "Create a reproducible source ZIP for offline builds")]
    Package {
        output: PathBuf,
        #[arg(long)]
        source_root: Option<PathBuf>,
    },
    /// Account for every extracted file and EMI payload, preserving unresolved coverage
    Coverage {
        /// Complete extracted disc tree, including executable and non-EMI files
        #[arg(long, default_value = "out/extracted")]
        root: PathBuf,
        /// Fail after reporting if any source or range remains unresolved
        #[arg(long)]
        strict: bool,
    },
    /// Extract supported banks, record names and executable strings into a new tree
    ExtractCorpus {
        #[arg(long, default_value = "out/extracted")]
        root: PathBuf,
        #[arg(short = 'o', long)]
        output: PathBuf,
    },
    /// Describe original allocations, encoded commands, and shared references
    Analyze { archive: PathBuf },
    /// Prepare corpus search artifacts from extracted US archives
    Prepare {
        /// Directory containing extracted archives
        #[arg(long, default_value = "out/extracted/BIN")]
        root: PathBuf,
        /// Target configuration containing reviewed textbin records
        #[arg(long, default_value = "config/targets/emi")]
        targets: PathBuf,
        /// Parent directory for the text artifact directories
        #[arg(long, default_value = "out")]
        out_dir: PathBuf,
    },
    /// Latch candidate raw-text runs in every subfile (heuristic leads)
    Scan {
        /// Archive to scan
        archive: PathBuf,
        /// Minimum decoded characters that can latch a run
        #[arg(long, default_value_t = discovery::MIN_RUN)]
        min_run: usize,
        /// Restrict to subfiles of one text class; other subfiles are the heuristic ones
        #[arg(long, value_parser = class_value_parser())]
        class: Option<String>,
        /// Restrict to one TOC entry index
        #[arg(short = 'e', long)]
        entry: Option<usize>,
        /// Classified-window registry; a window is a barrier latching must leave alone
        #[arg(long, default_value = "out/text-windows/registry.json")]
        windows: PathBuf,
        /// Latch without the classified-window check (for comparison only)
        #[arg(long)]
        no_windows: bool,
    },
    /// List the payloads the inventory identifies, per archive, for the registry generator
    Payloads {
        /// Directory of extracted archives
        #[arg(long, default_value = "out/extracted/BIN")]
        root: PathBuf,
    },
    /// Build the classified-window registry: the byte ranges an existing owner already accounts for
    Windows {
        /// Directory of extracted archives
        #[arg(long, default_value = "out/extracted/BIN")]
        root: PathBuf,
        /// Target configuration root holding the reviewed records
        #[arg(long, default_value = "config/targets/emi")]
        targets: PathBuf,
        /// Registry to write
        #[arg(long, default_value = "out/text-windows/registry.json")]
        out: PathBuf,
        /// Print the summary as JSON instead of a table
        #[arg(long)]
        json: bool,
    },
    /// Derive the readability vocabulary from the verified rows (the artifact the rule reads)
    Vocabulary {
        /// Index holding the verified rows the words come from
        #[arg(long, default_value = "out/text-index/index.json")]
        index: PathBuf,
        /// Where to write the vocabulary
        #[arg(long, default_value = "out/text-vocabulary/vocabulary.json")]
        out: PathBuf,
    },
    /// Apply the readability rule to text and report the verdicts (a calibration diagnostic)
    Readability {
        /// Text to judge, repeatable. With none, every verified row's reading from the index.
        #[arg(long = "text")]
        text: Vec<String>,
        /// Index holding the verified rows to judge when no text is given
        #[arg(long, default_value = "out/text-index/index.json")]
        index: PathBuf,
    },
    /// Map text-versus-data roles across every archive (read-only report, no config edits)
    Map {
        /// Directory walked recursively for EMI archives
        #[arg(long, default_value = "out/extracted/BIN")]
        root: PathBuf,
        /// Report destination
        #[arg(long, default_value = "out/text-format/segment-map.json")]
        out: PathBuf,
        /// Classified-window registry; a window is a barrier latching must leave alone
        #[arg(long, default_value = "out/text-windows/registry.json")]
        windows: PathBuf,
        /// Latch without the classified-window check (for comparison only)
        #[arg(long)]
        no_windows: bool,
    },
    /// Round-trip every text subfile of a known class across the corpus
    Verify {
        /// Directory walked recursively for EMI archives
        #[arg(long, default_value = "out/extracted/BIN")]
        root: PathBuf,
    },
    /// Probe every subfile of an archive for text-bank structure, whatever its class
    Probe {
        /// Archive to probe
        archive: PathBuf,
        /// Also try an unedited round trip and report whether it reproduces the payload
        #[arg(long)]
        round_trip: bool,
    },
    /// Search the retained corpus text index over every archive
    Search {
        /// Index artifact to query
        #[arg(long, default_value = "out/text-index/index.json")]
        index: PathBuf,
        /// Directory the index was built from, for the freshness check
        #[arg(long, default_value = "out/extracted/BIN")]
        root: PathBuf,
        /// Text to find. Control commands and their operands are transparent, so a
        /// phrase may span a command and raw command bytes are never matched
        #[arg(long)]
        grep: Option<String>,
        /// Match ASCII letters case-insensitively
        #[arg(short = 'i', long)]
        ignore_case: bool,
        /// Restrict to one text class
        #[arg(long, value_parser = class_value_parser())]
        class: Option<String>,
        /// Restrict to one Unicode script, e.g. `Latin`
        #[arg(long)]
        script: Option<String>,
        /// Restrict to one language code reported as reliable, e.g. `eng`
        #[arg(long)]
        language: Option<String>,
        /// Restrict to one TOC entry index
        #[arg(short = 'e', long)]
        entry: Option<usize>,
        /// Restrict to archives whose relative path contains this text
        #[arg(long)]
        archive: Option<String>,
        /// Report at most this many hits; 0 reports every hit
        #[arg(long, default_value_t = 0)]
        limit: usize,
        /// Report the match start instead of the start of the containing string
        #[arg(long)]
        match_offset: bool,
        /// Classified-window registry, used when the index has to be regenerated
        #[arg(long, default_value = "out/text-windows/registry.json")]
        windows: PathBuf,
        /// Regenerate without the classified-window check (for comparison only)
        #[arg(long)]
        no_windows: bool,
        /// Resolve every selected instance against its archive and prove it reproduces;
        /// an integrity check for the index, not a text search
        #[arg(long)]
        verify_entries: bool,
    },
    /// Build or check the retained corpus text index over many archives
    BuildIndex {
        /// Directory walked recursively for EMI archives and PS-X executables
        #[arg(long, default_value = "out/extracted/BIN")]
        root: PathBuf,
        /// Index artifact to write, or to check when `--check` is given
        #[arg(long, default_value = "out/text-index/index.json")]
        out: PathBuf,
        /// Only report whether the existing index still matches the inputs; never write
        #[arg(long)]
        check: bool,
        /// Rebuild even when the index is already fresh
        #[arg(long)]
        force: bool,
        /// Classified-window registry; a window is a barrier latching must leave alone
        #[arg(long, default_value = "out/text-windows/registry.json")]
        windows: PathBuf,
        /// Latch without the classified-window check (for comparison only)
        #[arg(long)]
        no_windows: bool,
    },
    /// List supported text layouts in an EMI archive or PS-X executable
    Index {
        /// Archive to inspect
        archive: PathBuf,
        /// Restrict to one text class
        #[arg(long, value_parser = class_value_parser())]
        class: Option<String>,
        /// Restrict to one TOC entry index
        #[arg(short = 'e', long)]
        entry: Option<usize>,
    },
    /// Write text objects as JSON: one archive, many entries, or all of them
    Extract {
        /// Archive to read
        archive: PathBuf,
        /// Destination file (single entry) or directory (many)
        #[arg(short = 'o', long = "output")]
        output: PathBuf,
        /// Entry index, comma-separated list, or `all`
        #[arg(short = 'e', long = "entry", default_value = "all")]
        entry: String,
        /// Select a literal layout when an entry contains more than one
        #[arg(long, value_parser = ["record-names", "inline"])]
        layout: Option<String>,
        /// Restrict to one text class
        #[arg(long, value_parser = class_value_parser())]
        class: Option<String>,
        /// Raw-text instance extent `ENTRY:OFFSET+LENGTH` (heuristic class only)
        #[arg(long)]
        latch: Option<String>,
    },
    /// Check one JSON text-object document
    Validate {
        /// Document to check
        document: PathBuf,
        /// Print one summary line per non-empty row
        #[arg(long)]
        commands: bool,
    },
    /// List or search verified banks and literal allocations
    Query {
        /// Source file to read
        archive: PathBuf,
        /// Entry index, comma-separated list, or `all`
        #[arg(short = 'e', long = "entry", default_value = "all")]
        entry: String,
        /// Restrict to one text class
        #[arg(long, value_parser = class_value_parser())]
        class: Option<String>,
        /// Text to find. Control commands and their operands are transparent, so a
        /// phrase may span a command and raw command bytes are never matched
        #[arg(long)]
        grep: Option<String>,
        /// Match ASCII letters case-insensitively
        #[arg(short = 'i', long)]
        ignore_case: bool,
        /// Print a command-usage histogram instead of rows
        #[arg(long)]
        commands: bool,
        /// Report the match start instead of the start of the containing string
        #[arg(long)]
        match_offset: bool,
        /// Classified-window registry; a window is a barrier latching must leave alone
        #[arg(long, default_value = "out/text-windows/registry.json")]
        windows: PathBuf,
        /// Latch without the classified-window check (for comparison only)
        #[arg(long)]
        no_windows: bool,
    },
    /// Repack edited text objects into a separate EMI or supported executable output
    Pack {
        /// Original archive the documents came from
        #[arg(long)]
        original: PathBuf,
        /// Edited document (single entry) or directory of `<entry>.json` files
        #[arg(long)]
        text: PathBuf,
        /// Destination archive (created; never overwritten)
        #[arg(short = 'o', long = "output")]
        output: PathBuf,
        /// Entry index, comma-separated list, or `all`
        #[arg(short = 'e', long = "entry", default_value = "all")]
        entry: String,
        /// Restrict to one text class
        #[arg(long, value_parser = class_value_parser())]
        class: Option<String>,
        /// Raw-text instance extent `ENTRY:OFFSET+LENGTH` (heuristic class only)
        #[arg(long)]
        latch: Option<String>,
    },
}

/// Argument vector with the `-nc` spelling of `--no-color` normalised.
pub fn normalise_args(args: Vec<std::ffi::OsString>) -> Vec<std::ffi::OsString> {
    args.into_iter()
        .map(|arg| {
            if arg == "-nc" {
                std::ffi::OsString::from("--no-color")
            } else {
                arg
            }
        })
        .collect()
}

pub fn main(argv: Vec<std::ffi::OsString>) -> i32 {
    let cli = match Cli::try_parse_from(normalise_args(argv)) {
        Ok(cli) => cli,
        Err(error) => {
            let _ = error.print();
            return if error.use_stderr() { 2 } else { 0 };
        }
    };
    logging::init(cli.verbose, cli.no_color, cli.json);
    match run(&cli) {
        Ok(()) => 0,
        Err(error) => {
            eprintln!("{} {error}", logging::failure("error:"));
            1
        }
    }
}

fn run(cli: &Cli) -> Result<()> {
    match &cli.mode {
        Mode::Package {
            output,
            source_root,
        } => {
            let files = crate::media_package::package(
                source_root.as_deref(),
                output,
                &[
                    crate::source_package::SOURCES,
                    crate::texture_package::SOURCES,
                ],
            )?;
            println!(
                "{}",
                serde_json::json!({"output": output, "source_files": files})
            );
            Ok(())
        }
        Mode::Coverage { root, strict } => {
            use std::io::{self, BufWriter, Write};
            if cli.no_payloads {
                return Err(Error::invalid(
                    "coverage requires the payload inventory".into(),
                ));
            }
            let report = inputs::coverage(root, &cli.payloads)?;
            let mut output = BufWriter::new(io::stdout().lock());
            serde_json::to_writer_pretty(&mut output, &report)?;
            writeln!(output)?;
            output.flush()?;
            if *strict && !report.complete {
                return Err(Error::invalid(
                    "US text coverage is incomplete; inspect unresolved sources and ranges".into(),
                ));
            }
            Ok(())
        }
        Mode::ExtractCorpus { root, output } => {
            let report = crate::corpus::extract(root, output)?;
            println!(
                "{}",
                serde_json::to_string_pretty(&report)
                    .map_err(|error| Error::invalid(error.to_string()))?
            );
            if report.failures > 0 {
                return invalid("corpus extraction has failures; inspect the reported sources");
            }
            Ok(())
        }
        Mode::Analyze { archive } => {
            let data = read(archive, "archive")?;
            let report = bof3_text::analysis::report(Source::new(&archive_label(archive), &data)?)?;
            println!(
                "{}",
                serde_json::to_string_pretty(&report)
                    .map_err(|error| Error::invalid(error.to_string()))?
            );
            Ok(())
        }
        Mode::Prepare {
            root,
            targets,
            out_dir,
        } => run_prepare(cli, root, targets, out_dir),
        Mode::Payloads { root } => run_payloads(cli, root),
        Mode::Windows {
            root,
            targets,
            out,
            json,
        } => run_windows(root, targets, out, &cli.payloads, *json, false),
        Mode::Vocabulary { index, out } => run_vocabulary(index, out),
        Mode::Readability { text, index } => run_readability(cli, text, index),
        Mode::Map {
            root,
            out,
            windows,
            no_windows,
        } => run_map(
            cli,
            root,
            out,
            &window_index(windows, *no_windows)?,
            &known_payloads(&cli.payloads, cli.no_payloads)?,
            &vocabulary(&cli.vocabulary, cli.no_vocabulary)?,
        ),
        Mode::Verify { root } => run_verify(cli, root),
        Mode::Probe {
            archive,
            round_trip,
        } => run_probe(cli, archive, *round_trip),
        Mode::Search {
            index,
            root,
            grep,
            ignore_case,
            class,
            script,
            language,
            entry,
            archive,
            limit,
            match_offset,
            windows,
            no_windows,
            verify_entries,
        } => run_search(
            cli,
            index,
            root,
            &SearchQuery {
                needle: grep.as_deref(),
                ignore_case: *ignore_case,
                class: resolve_class(class.as_deref())?,
                script: script.as_deref(),
                language: language.as_deref(),
                entry: *entry,
                archive: archive.as_deref(),
                limit: *limit,
                match_offset: *match_offset,
                verify_entries: *verify_entries,
            },
            &window_index(windows, *no_windows)?,
            &known_payloads(&cli.payloads, cli.no_payloads)?,
            &vocabulary(&cli.vocabulary, cli.no_vocabulary)?,
        ),
        Mode::BuildIndex {
            root,
            out,
            check,
            force,
            windows,
            no_windows,
        } => {
            let windows = window_index(windows, *no_windows)?;
            let payloads = known_payloads(&cli.payloads, cli.no_payloads)?;
            let vocabulary = vocabulary(&cli.vocabulary, cli.no_vocabulary)?;
            let filters = discovery::compose(
                &windows,
                &payloads,
                &vocabulary,
                discovery::Readability::of_opt_out(cli.no_readable),
            );
            run_build_index(cli, root, out, *check, *force, &filters)
        }
        Mode::Index {
            archive,
            class,
            entry,
        } => run_index(cli, archive, class.as_deref(), *entry),
        Mode::Scan {
            archive,
            min_run,
            class,
            entry,
            windows,
            no_windows,
        } => {
            let windows = window_index(windows, *no_windows)?;
            let payloads = known_payloads(&cli.payloads, cli.no_payloads)?;
            let vocabulary = vocabulary(&cli.vocabulary, cli.no_vocabulary)?;
            let filters = discovery::compose(
                &windows,
                &payloads,
                &vocabulary,
                discovery::Readability::of_opt_out(cli.no_readable),
            );
            run_scan(cli, archive, *min_run, class.as_deref(), *entry, &filters)
        }
        Mode::Extract {
            archive,
            output,
            entry,
            class,
            latch,
            layout,
        } => run_extract(
            cli,
            archive,
            output,
            entry,
            class.as_deref(),
            latch.as_deref(),
            layout.as_deref(),
        ),
        Mode::Validate { document, commands } => run_validate(cli, document, *commands),
        Mode::Query {
            archive,
            entry,
            grep,
            ignore_case,
            commands,
            class,
            match_offset,
            windows,
            no_windows,
        } => run_query(
            cli,
            archive,
            &QueryOptions {
                entry_spec: entry,
                needle: grep.as_deref(),
                commands: *commands,
                class_filter: class.as_deref(),
                ignore_case: *ignore_case,
                match_offset: *match_offset,
            },
            &window_index(windows, *no_windows)?,
            &known_payloads(&cli.payloads, cli.no_payloads)?,
            &vocabulary(&cli.vocabulary, cli.no_vocabulary)?,
        ),
        Mode::Pack {
            original,
            text,
            output,
            entry,
            class,
            latch,
        } => run_pack(
            cli,
            original,
            text,
            output,
            entry,
            class.as_deref(),
            latch.as_deref(),
        ),
    }
}
fn read(path: &Path, label: &str) -> Result<Vec<u8>> {
    fs::read(path).map_err(|error| Error::invalid(format!("{label} {}: {error}", path.display())))
}

/// Accepted `--class` values, derived from the enum so that the accepted set, the help text
/// and the parser can never disagree.
fn class_value_parser() -> clap::builder::PossibleValuesParser {
    clap::builder::PossibleValuesParser::new(TextClass::ALL.iter().map(|class| class.name()))
}

/// Resolve an optional `--class` selector.
fn resolve_class(value: Option<&str>) -> Result<Option<TextClass>> {
    match value {
        None => Ok(None),
        Some(text) => TextClass::parse(text).map(Some).ok_or_else(|| {
            Error::invalid(format!(
                "unknown text class {text:?}; expected dialogue, battle or heuristic"
            ))
        }),
    }
}

fn invalid<T>(message: impl Into<String>) -> Result<T> {
    Err(Error::invalid(message.into()))
}

fn archive_label(path: &Path) -> String {
    path.to_string_lossy().replace('\\', "/")
}

fn parse_selection(spec: &str) -> Result<Vec<usize>> {
    let trimmed = spec.trim();
    if trimmed.eq_ignore_ascii_case("all") || trimmed.is_empty() {
        return Ok(Vec::new());
    }
    let mut indices = Vec::new();
    for part in trimmed.split(',') {
        let part = part.trim();
        let index: usize = part
            .parse()
            .map_err(|_| Error::invalid(format!("invalid --entry value {part:?}")))?;
        indices.push(index);
    }
    if indices.is_empty() {
        return invalid("--entry selected no entries");
    }
    Ok(indices)
}
fn executable_selection(entry: &str, class: Option<&str>, latch: Option<&str>) -> Result<()> {
    if entry != "all" || class.is_some() || latch.is_some() {
        return invalid(
            "executable ASCII uses all supported allocations; EMI entry, class and latch selectors do not apply",
        );
    }
    Ok(())
}
