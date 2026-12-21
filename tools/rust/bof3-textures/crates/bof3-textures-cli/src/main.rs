mod arguments;
mod image;
mod source_package;

use std::io::{self, Read, Write};
use std::path::PathBuf;
use std::process::ExitCode;

use bof3_textures::{
    Error, Result,
    catalog::{self, Filter, Index},
    interchange, ranges,
    targets::{self, files},
    verification,
};
use clap::Parser;

use arguments::{Cli, Command};

fn print_json(value: &impl serde::Serialize) -> Result<()> {
    let mut stdout = io::BufWriter::new(io::stdout().lock());
    serde_json::to_writer(&mut stdout, value)?;
    writeln!(stdout)?;
    stdout.flush()?;
    Ok(())
}

fn run(cli: Cli) -> Result<bool> {
    match cli.command {
        Command::Ranges {
            input,
            stdin,
            identity,
            ..
        } => {
            if identity {
                print_json(ranges::identity())?;
            } else {
                let bytes = if stdin {
                    let mut bytes = Vec::new();
                    io::stdin()
                        .take(targets::MAX_FILE_BYTES + 1)
                        .read_to_end(&mut bytes)?;
                    bytes
                } else {
                    let path = input.ok_or_else(|| {
                        Error::Invalid("ranges requires a file, --stdin or --identity".into())
                    })?;
                    files::read_bounded(&path, targets::MAX_FILE_BYTES)?
                };
                print_json(&ranges::classify(bytes)?)?;
            }
        }
        Command::Package {
            output,
            source_root,
        } => {
            let default_root = PathBuf::from(env!("CARGO_MANIFEST_DIR")).join("../../../../..");
            let files = source_package::source_package(
                source_root.as_deref().unwrap_or(&default_root),
                &output,
            )?;
            print_json(&serde_json::json!({"output": output, "source_files": files}))?;
        }
        Command::Unpack {
            input,
            output,
            source,
            package,
            selection,
            ..
        } => {
            if selection.target.is_some() {
                print_json(&image::unpack(&input, &output, selection)?)?;
                return Ok(true);
            }
            let published = if let Some(package_root) = package {
                interchange::unpack_output(&input, &package_root, &output)?
            } else {
                interchange::unpack(&files::qualify(&input, source.as_deref())?, &output)?
            };
            let manifest = published.manifest;
            print_json(&serde_json::json!({
                "schema": manifest.schema,
                "output": output.to_string_lossy(),
                "files": manifest.snapshots.len(),
                "resources": manifest.exports.len(),
                "full_support": published.full_support,
            }))?;
        }
        Command::Pack {
            input,
            output,
            image,
            ..
        } => {
            if let Some(image) = image {
                print_json(&image::pack(&input, &image, &output)?)?;
            } else {
                if input.is_file() {
                    return Err(Error::Invalid(
                        "a companion requires --image <edited PNG or APNG>".into(),
                    ));
                }
                print_json(&interchange::pack(&input, &output)?)?;
            }
        }
        Command::Frame {
            input,
            asset,
            context,
            output,
        } => {
            let context = serde_json::from_slice(&files::read_bounded(&context, 64 * 1024)?)?;
            print_json(&interchange::frame(&input, &asset, context, &output)?)?;
        }
        Command::Categories { .. } => {
            print_json(&catalog::categories())?;
        }
        Command::Index {
            input,
            output,
            source,
        } => {
            let index = catalog::build(&files::qualify(&input, source.as_deref())?)?;
            interchange::publish_json(&output, &input, &index)?;
        }
        Command::Query {
            index,
            category,
            source,
            asset,
            storage,
            kind,
            palette,
            animation,
            dependency,
            evidence,
            records,
            ..
        } => {
            let index = Index::load(&index)?;
            let filter = Filter {
                category: category.as_deref(),
                source: source.as_deref(),
                asset: asset.as_deref(),
                storage: storage.as_deref(),
                kind: kind.as_deref(),
                palette: palette.as_deref(),
                animation: animation.as_deref(),
                dependency: dependency.as_deref(),
                evidence: evidence.as_deref(),
            };
            print_json(&index.query(&filter, records)?)?;
        }
        Command::Coverage {
            input,
            source,
            strict,
            ..
        } => {
            let index = catalog::build(&files::qualify(&input, source.as_deref())?)?;
            let coverage = verification::coverage(&index);
            print_json(&coverage)?;
            return Ok(!strict || coverage.full_support);
        }
        Command::Verify {
            input,
            source,
            package,
            ..
        } => {
            let report = if let Some(package) = package {
                verification::output(&input, &package)?
            } else {
                verification::original(&files::qualify(&input, source.as_deref())?)?
            };
            print_json(&report)?;
            return Ok(report.complete);
        }
    }
    Ok(true)
}

fn main() -> ExitCode {
    match run(Cli::parse()) {
        Ok(true) => ExitCode::SUCCESS,
        Ok(false) => ExitCode::from(1),
        Err(error) => {
            eprintln!(
                "{}",
                serde_json::json!({"error": {"code": error.code(), "message": error.to_string()}})
            );
            ExitCode::from(2)
        }
    }
}
