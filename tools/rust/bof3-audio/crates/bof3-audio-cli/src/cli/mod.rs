//! CLI dispatch for owned-driver operations and the development player.

use crate::{Result, inputs};
use bof3_audio::{catalog::SourceInput, diagnostics, verification};
use std::{ffi::OsString, path::PathBuf};

const HELP: &str = "bof3-audio — BOF3 audio preservation and playback\n\
usage: bof3-audio <index|query|map|extract|render|pack|verify|doctor|compile|package> [OPTIONS]\n\
  package OUTPUT [--source-root ROOT]   Create a reproducible source ZIP for offline builds.\n\
\nEmbedded driver diagnostics and verification:\n\
  doctor [--json]\n\
  verify --mode audio|music --archive FILE [--against ORIGINAL] [--json]\n\
    Report structure, identity, completeness, whole-file, translation, encoding and rendering evidence separately.\n\
    Missing evidence stays explicit; known truncated XA snapshots fail completeness.\n\
\nPC and bounded US PSX music, SFX and XA rendering are available.\n\
Bank/XA/music packing preserves unchanged files and supports the documented sample, instrument and sequence edits.\n\
Native equivalence covers declared cold and combined playback contexts; hardware fidelity and arbitrary incoming states remain unverified.\n";

pub fn run(arguments: impl Iterator<Item = OsString>) -> Result<u8> {
    let args = arguments.collect::<Vec<_>>();
    if args
        .iter()
        .any(|arg| arg == "--driver" || arg.as_encoded_bytes().starts_with(b"--driver="))
    {
        return Err("--driver was removed. The audio driver is embedded in the library.".into());
    }
    let mut args = args.into_iter().peekable();
    let command = args.next().ok_or("missing operation; use --help")?;
    let operation = command.to_str().ok_or("operation must be UTF-8")?;
    if operation == "--help"
        || operation == "-h"
        || (args.peek().is_some_and(|arg| arg == "--help")
            && matches!(
                operation,
                "index"
                    | "query"
                    | "map"
                    | "extract"
                    | "render"
                    | "pack"
                    | "package"
                    | "compile"
                    | "verify"
                    | "doctor"
            ))
    {
        print!(
            "{HELP}{}{}{}{}{}",
            catalog::HELP,
            extraction::HELP,
            rendering::HELP,
            packing::HELP,
            crate::player::HELP
        );
        return Ok(0);
    }
    match operation {
        "doctor" => diagnose(args),
        "index" | "query" | "map" => catalog::run(operation, args),
        "extract" => extraction::run(args),
        "render" => rendering::run(args),
        "compile" => crate::player::run(args),
        "pack" => packing::run(args),
        "package" => package(args),
        "verify" => verify(args),
        _ => Err(format!("unknown operation {operation:?}").into()),
    }
}

fn package(mut args: impl Iterator<Item = OsString>) -> Result<u8> {
    let output = PathBuf::from(value(&mut args, "package OUTPUT")?);
    let mut root = None;
    while let Some(flag) = args.next() {
        if flag != "--source-root" || root.is_some() {
            return Err(format!("unknown or repeated package option {flag:?}").into());
        }
        root = Some(PathBuf::from(value(&mut args, "--source-root")?));
    }
    let files =
        crate::media_package::package(root.as_deref(), &output, &[crate::source_package::SOURCES])?;
    println!(
        "{}",
        serde_json::json!({"output": output, "source_files": files})
    );
    Ok(0)
}

fn verify(mut args: impl Iterator<Item = OsString>) -> Result<u8> {
    let mut mode = None;
    let mut archive = None;
    let mut against = None;
    let mut json = false;
    while let Some(arg) = args.next() {
        match arg.to_str() {
            Some("--executable" | "--bios") => {
                return Err(
                    "verify uses the embedded driver and no longer accepts --executable or --bios"
                        .into(),
                );
            }
            Some("--mode") if mode.is_none() => mode = Some(value(&mut args, "--mode")?),
            Some("--archive") if archive.is_none() => {
                archive = Some(PathBuf::from(value(&mut args, "--archive")?))
            }
            Some("--against") if against.is_none() => {
                against = Some(PathBuf::from(value(&mut args, "--against")?))
            }
            Some("--json") if !json => json = true,
            _ => return Err(format!("unknown or repeated option {arg:?}").into()),
        }
    }
    let mode = mode.ok_or("--mode audio|music is required")?;
    if mode != "audio" && mode != "music" {
        return Err("--mode must be audio or music".into());
    }
    let path = archive.ok_or("--archive is required")?;
    let bytes = inputs::read(&path)?;
    let original = against.as_deref().map(inputs::read).transpose()?;
    let report = verification::verify(
        SourceInput {
            name: inputs::name(&path)?,
            bytes: &bytes,
        },
        original.as_deref(),
    )?;
    if mode == "music" && report.container == "xa" {
        return Err("XA streams require --mode audio".into());
    }
    if json {
        println!("{}", serde_json::to_string_pretty(&report)?);
    } else {
        println!(
            "{}: {} container valid, {} bytes, {} entries/sectors",
            report.source, report.container, report.bytes, report.entries_or_sectors
        );
        if let Some(comparison) = &report.byte_equality {
            println!(
                "byte equality: {}; first difference: {:?}",
                comparison.equal, comparison.first_difference
            );
        }
        println!("SHA-256: {}", report.sha256);
        for (name, check) in report.checks.categories() {
            println!("{name}: {}. {}", check.status, check.reason);
        }
        if let Some(completeness) = &report.media_completeness {
            println!(
                "Media completeness: {}; {}/{} sectors; {} missing audio sectors",
                completeness.status,
                completeness.actual_sectors,
                completeness.expected_sectors,
                completeness.missing_audio_sectors
            );
        } else {
            println!("Media completeness: not checked (unrecognized whole-file identity)");
        }
        if let Some(profile) = &report.source_profile {
            println!(
                "owned driver source profile: {}; mapping scope: {}",
                profile.id, profile.bootstrap
            );
        }
    }
    Ok(u8::from(report.checks.has_failures()))
}

fn diagnose(args: impl Iterator<Item = OsString>) -> Result<u8> {
    let mut json = false;
    for arg in args {
        match arg.to_str() {
            Some("--json") if !json => json = true,
            _ => {
                return Err(format!(
                    "unknown, repeated or inapplicable audio doctor option {arg:?}"
                )
                .into());
            }
        }
    }
    let report = diagnostics::inspect()?;
    if json {
        println!("{}", serde_json::to_string_pretty(&report)?);
    } else {
        println!(
            "Embedded guest {} has verified mapping and pitch inputs.",
            report.source_profile.id
        );
        println!("Image SHA-256 {}", report.driver.image_sha256);
        println!("Symbols SHA-256 {}", report.driver.symbols_sha256);
        println!("Manifest SHA-256 {}", report.driver.manifest_sha256);
    }
    Ok(0)
}

pub(crate) fn value(args: &mut impl Iterator<Item = OsString>, flag: &str) -> Result<OsString> {
    let value = args
        .next()
        .ok_or_else(|| format!("{flag} requires a value"))?;
    if value.is_empty() || value.as_encoded_bytes().starts_with(b"--") {
        return Err(format!("{flag} requires a value before {value:?}").into());
    }
    Ok(value)
}

pub(crate) fn string(args: &mut impl Iterator<Item = OsString>, flag: &str) -> Result<String> {
    value(args, flag)?
        .into_string()
        .map_err(|_| format!("{flag} must be UTF-8").into())
}

mod catalog;
mod extraction;
mod packing;
mod rendering;
