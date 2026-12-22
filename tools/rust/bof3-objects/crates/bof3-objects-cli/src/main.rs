mod exchange;
#[path = "../../../../media_package.rs"]
mod media_package;
mod source_package;
#[path = "../../../../bof3-textures/crates/bof3-textures-cli/src/source_package.rs"]
mod texture_package;
use bof3_objects::catalog;
use bof3_textures::targets::{MAX_FILE_BYTES, files};
use clap::{Args, Parser, Subcommand};
use std::collections::BTreeMap;
use std::path::PathBuf;
use std::process::ExitCode;

#[derive(Parser)]
#[command(version, about = "Inspect qualified original BOF3 archives")]
struct Cli {
    #[command(subcommand)]
    command: Command,
}

#[derive(Args)]
struct Inputs {
    #[arg(required = true)]
    paths: Vec<PathBuf>,
    #[arg(long)]
    json: bool,
}

#[derive(Subcommand)]
enum Command {
    #[command(about = "Package Rust sources, dependencies, header and consumer tests")]
    Package {
        output: PathBuf,
        #[arg(long)]
        source_root: Option<PathBuf>,
    },
    #[command(about = "List original entries, AREA records and unresolved ranges")]
    Index(Inputs),
    #[command(about = "Write editable records and a blank edit document")]
    Export {
        #[command(flatten)]
        inputs: Inputs,
        #[arg(long)]
        output: PathBuf,
    },
    #[command(about = "Rebuild archives and publish only verified replacements")]
    Import {
        #[command(flatten)]
        inputs: Inputs,
        #[arg(long)]
        package: PathBuf,
        #[arg(long)]
        output: PathBuf,
    },
    #[command(about = "Compare staged archives with originals and requested edits")]
    Verify {
        #[command(flatten)]
        inputs: Inputs,
        #[arg(long, required_unless_present = "synthetic_quad")]
        package: Option<PathBuf>,
        #[arg(long,conflicts_with_all=["package","require"],help="Compare one generated 40-byte quad without qualifying a game archive")]
        synthetic_quad: bool,
        #[arg(long)]
        candidate: PathBuf,
        #[arg(long)]
        require: Vec<String>,
    },
    #[command(about = "Select one qualified entry or local AREA mesh")]
    Query {
        #[command(flatten)]
        inputs: Inputs,
        #[arg(long, required_unless_present = "object")]
        entry: Option<usize>,
        #[arg(long)]
        object: Option<u8>,
        #[arg(long)]
        source: Option<String>,
    },
}

fn originals(inputs: &Inputs) -> Result<BTreeMap<String, PathBuf>, Box<dyn std::error::Error>> {
    let mut paths = BTreeMap::new();
    for path in &inputs.paths {
        if path.symlink_metadata()?.is_symlink() {
            return Err("input must not be a symlink".into());
        }
        let input = files::qualify(path, None)?;
        for file in input.files {
            if file.emi_entries.is_none() {
                continue;
            }
            let file_path = if input.is_tree {
                input.path.join(&file.path)
            } else {
                input.path.clone()
            };
            if paths.insert(file.path, file_path).is_some() {
                return Err("duplicate source".into());
            }
        }
    }
    if paths.is_empty() {
        return Err("no original EMI sources selected".into());
    }
    Ok(paths)
}

fn run(command: Command) -> Result<(), Box<dyn std::error::Error>> {
    let (inputs, query) = match command {
        Command::Package {
            output,
            source_root,
        } => {
            let files = media_package::package(
                source_root.as_deref(),
                &output,
                &[source_package::SOURCES, texture_package::SOURCES],
            )?;
            println!(
                "{}",
                serde_json::json!({"output":output,"source_files":files})
            );
            return Ok(());
        }
        Command::Export { inputs, output } => {
            return exchange::run(inputs, exchange::Action::Export(output));
        }
        Command::Import {
            inputs,
            package,
            output,
        } => return exchange::run(inputs, exchange::Action::Import(package, output)),
        Command::Verify {
            inputs,
            package,
            candidate,
            require,
            synthetic_quad,
        } => {
            if synthetic_quad {
                return exchange::synthetic(inputs, &candidate);
            }
            let package = package.ok_or("missing package")?;
            return exchange::run(
                inputs,
                exchange::Action::Verify(package, candidate, require),
            );
        }
        Command::Index(inputs) => (inputs, None),
        Command::Query {
            inputs,
            entry,
            source,
            object,
        } => (inputs, Some((entry, source, object))),
    };
    let paths = originals(&inputs)?;
    let mut archives = Vec::new();
    for (name, path) in paths {
        let bytes = files::read_bounded(&path, MAX_FILE_BYTES)?;
        archives.push(catalog::inspect(&name, &bytes)?);
    }
    let graph = bof3_objects::links::dependencies(&archives)?;
    let selected = if let Some((index, name, object)) = query {
        if let Some(selector) = object {
            let result = catalog::select_object(&archives, selector, name.as_deref(), index)?;
            if inputs.json {
                println!(
                    "{}",
                    serde_json::json!({"schema":bof3_objects::SCHEMA,"selection":result})
                );
            } else {
                let record = &result.object.record;
                println!(
                    "{} {} entry_offset={:#x} offset={:#x} length={}",
                    result.entry, record.id, result.entry_offset, record.offset, record.size
                );
            }
            return Ok(());
        }
        let index = index.ok_or("missing entry")?;
        Some(catalog::select_entry(&archives, index, name.as_deref())?)
    } else {
        None
    };
    if inputs.json {
        let output = if let Some((archive, entry)) = selected {
            let id = format!(
                "{}:{}#entry-{:03}",
                archive.profile, archive.name, entry.index
            );
            serde_json::json!({"schema":bof3_objects::SCHEMA,"entry":entry,"profile":archive.profile,"source_sha256":archive.sha256,"consumers":graph.consumers.get(id.as_str()).map_or(&[][..],Vec::as_slice)})
        } else {
            serde_json::json!({"schema":bof3_objects::SCHEMA,"archives":archives,"dependencies":graph})
        };
        println!("{}", serde_json::to_string(&output)?);
    } else {
        for a in &archives {
            for entry in &a.entries {
                if selected.is_none_or(|(_, e)| e.identity == entry.identity) {
                    println!(
                        "{} offset={:#x} length={} {:?} {}",
                        entry.identity, entry.offset, entry.length, entry.coverage, entry.evidence
                    );
                    for object in &entry.objects {
                        println!("  {} size={}", object.record.id, object.record.size);
                    }
                }
            }
        }
    }
    Ok(())
}

fn main() -> ExitCode {
    match run(Cli::parse().command) {
        Ok(()) => ExitCode::SUCCESS,
        Err(e) => {
            eprintln!("{e}");
            ExitCode::FAILURE
        }
    }
}
