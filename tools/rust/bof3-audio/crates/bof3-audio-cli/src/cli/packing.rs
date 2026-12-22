//! Command-line bank, XA and music packing from preserved extraction manifests.
use super::{string, value};
use crate::{Result, inputs, publication};
use bof3_audio::interchange::{self, PackReport, RepackOptions, XaPadding};
use std::{ffi::OsString, path::PathBuf};

pub const HELP: &str = "
Audio packing:
  pack --mode audio --input FOLDER --output NEW_DIR [--json]
  Bank folders/roots and XA roots preserve unchanged EMI/STR bytes.
  Unfiltered bank roots also retain supplied EMI archives without audio assets.
  WAV edits must fit allocations; XA cues require compatible history boundaries.
  XA roots accept --xa-padding reject|zero (default reject) for shorter WAV input.
Music packing:
  pack --mode music --input FOLDER --output NEW_DIR [--pitch-context CONTEXT_JSON] [--json]
  Music uses initialized US pitch. If extraction used --pitch-context, supply the same file.
  A standalone SoundFont folder contains bank.sf2 and soundfont.xml.
  Song folders/music roots support fixed-layout MIDI, SF2 PCM/loops and invertible tone gain/pan.
  Topology, tuning, envelope, timing/channel and inconsistent shared edits fail explicitly.
";

pub fn run(mut args: impl Iterator<Item = OsString>) -> Result<u8> {
    let (mut mode, mut input, mut output) = (None, None, None);
    let mut json = false;
    let mut padding = None;
    let mut pitch_context = None;
    while let Some(arg) = args.next() {
        match arg.to_str() {
            Some("--executable" | "--bios" | "--pitch-ram") => return Err("removed original-input option. The driver is embedded. Use --pitch-context JSON for frozen tuning.".into()),
            Some("--pitch-context") if pitch_context.is_none() => {
                pitch_context = Some(PathBuf::from(
                    value(&mut args,"--pitch-context")?,
                ));
            }
            Some("--mode") if mode.is_none() => {
                mode = Some(value(&mut args,"--mode")?)
            }
            Some("--input") if input.is_none() => {
                input = Some(PathBuf::from(value(&mut args,"--input")?))
            }
            Some("--output") if output.is_none() => {
                output = Some(PathBuf::from(
                    value(&mut args,"--output")?,
                ))
            }
            Some("--xa-padding") if padding.is_none() => {
                padding = Some(
                    match string(&mut args,"--xa-padding")?.as_str() {
                        "reject" => XaPadding::Reject,
                        "zero" => XaPadding::Zero,
                        _ => return Err("pack: --xa-padding requires reject or zero".into()),
                    },
                );
            }
            Some("--json") if !json => json = true,
            _ => return Err(format!("pack: unknown or repeated option {arg:?}").into()),
        }
    }
    let mode = mode.ok_or("--mode audio or music is required")?;
    if mode != "audio" && mode != "music" {
        return Err("pack: unsupported mode; choose audio or music".into());
    }
    let input = input.ok_or("--input is required")?;
    let output = output.ok_or("--output is required")?;
    if pitch_context.is_some() && mode != "music" {
        return Err("pack: --pitch-context requires --mode music".into());
    }
    let pitch_context = pitch_context.as_deref().map(inputs::read).transpose()?;
    let members = inputs::extraction(&input)?;
    let mut delivery = interchange::repack(
        &inputs::sources(&members),
        &RepackOptions {
            music: mode == "music",
            pitch_context: pitch_context.as_deref(),
            padding,
        },
    )?;
    delivery.report.set_output(output.display().to_string());
    let report = publication::publish(&output, delivery, Some("pack.json"))?;
    if json {
        println!("{}", serde_json::to_string_pretty(&report)?);
        return Ok(0);
    }
    match report {
        PackReport::Music(report) => {
            println!(
                "Published {} EMI archives from {} songs and {} standalone SoundFonts to {}",
                report.archives.len(),
                report.songs.len(),
                report.soundfonts.len(),
                report.output
            );
            for archive in &report.archives {
                println!(
                    "{} -> {}: byte equality {}; {} changed entries",
                    archive.source,
                    archive.path,
                    archive.byte_equal,
                    archive.changed_entries.len()
                );
            }
            println!(
                "Reconstruction and verification details: {}/pack.json",
                report.output
            );
            for limitation in report.limitations {
                println!("Limitation: {limitation}");
            }
        }
        PackReport::Xa(report) => {
            println!(
                "Published {} STR sources from {} assets to {}",
                report.sources.len(),
                report.assets.len(),
                report.output
            );
            for source in &report.sources {
                println!(
                    "{} -> {}: byte equality {}; {} changed sectors",
                    source.source,
                    source.path,
                    source.byte_equal,
                    source.changed_sectors.len()
                );
            }
            for asset in &report.assets {
                if let Some(padding) = &asset.padding {
                    println!(
                        "{}: {} input frames, {} zero-padding frames; per-channel losses in pack.json",
                        asset.id, padding.input_frames, padding.padded_frames
                    );
                }
            }
            println!(
                "Encoding loss and verification details: {}/pack.json",
                report.output
            );
            for limitation in report.limitations {
                println!("Limitation: {limitation}");
            }
        }
        PackReport::Banks(report) => {
            let changed = report
                .banks
                .iter()
                .flat_map(|b| &b.samples)
                .filter(|s| s.changed)
                .count();
            println!(
                "Published {} EMI archives from {} banks to {}; {changed} samples encoded",
                report.archives.len(),
                report.banks.len(),
                report.output
            );
            for archive in &report.archives {
                println!(
                    "{} -> {}: byte equality {}",
                    archive.source, archive.path, archive.byte_equal
                );
            }
            println!(
                "Encoding loss and verification details: {}/pack.json",
                report.output
            );
            for limitation in report.limitations {
                println!("Limitation: {limitation}");
            }
        }
    }
    Ok(0)
}
