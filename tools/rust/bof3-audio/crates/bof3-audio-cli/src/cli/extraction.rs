//! Bank, XA and explicitly approximate music extraction arguments.

use super::{string, value};
use crate::{Result, inputs, publication};
use bof3_audio::interchange::{
    self, Arithmetic, BankOptions, InitialHistory, MusicOptions, SoundFontOptions, XaKind,
    XaOptions,
};
use std::{ffi::OsString, path::PathBuf};

pub const HELP: &str = "\n extract --mode audio --kind bank (--disc-root DIR | --archive FILE...)\n\
   --output NEW_DIR [--id ID] [--type sfx] [--reference-rate HZ] [--json]\n\
 Writes one WAV/XML folder per selected bank and a root audio.xml manifest.\n\
 --type sfx selects source-qualified bank references; every sample in each bank is exported.\n\
 Default reference rate: 44100 Hz (SPU pitch 4096); unity note 60 is an export convention.\n\
 Full original EMI bytes are preserved inside each bank.xml. Output must not exist.\n\
 Unfiltered extraction also preserves supplied EMI files without audio assets in audio.xml.\n\
 XA: --kind xa_stream|xa_cue|xa_views --xa-arithmetic split-floor|combined-rounded\n\
     --xa-history zero|continuous --output NEW_DIR [--id ID]\n\
 XA streams retain known cue placements.\n\
 xa_views exports both kinds and requires continuous history.\n\
 XA history is zero per asset or carried from preceding sectors of the selected coded stream.\n\
 XA uses its encoded rate. Game seek/reset history is unverified; known truncated STRs fail.\n\
 SoundFont: --mode music --kind bank --allow-approximations\n\
   (--disc-root DIR | --archive FILE...) --output NEW_DIR [--id BANK_ID] [--pitch-context CONTEXT_JSON]\n\
 Writes bank.sf2 and soundfont.xml for one bank, including banks without a song.\n\
 Music: --mode music [--kind song] --allow-approximations\n\
   (--disc-root DIR | --archive FILE...) --output NEW_DIR [--id SONG_ID_OR_QUALIFIED_SEQUENCE_ID] [--loops N]\n\
   [--pitch-context CONTEXT_JSON] overrides initialized US pitch. Use the same file for packing.\n\
 One SF2 and independent format-1 MIDI files per song; loops default to two traversals.\n\
 Full playback fidelity remains unverified. Vocal observations are exposed by index/query.\n";

pub fn run(mut args: impl Iterator<Item = OsString>) -> Result<u8> {
    let mut mode = None;
    let mut kind = None;
    let mut disc_root = None;
    let mut archives = Vec::new();
    let mut pitch_context = None;
    let mut output = None;
    let mut id = None;
    let mut role = None;
    let mut rate = None;
    let mut arithmetic = None;
    let mut history = None;
    let mut json = false;
    let mut approximations = false;
    let mut loops = None;
    while let Some(arg) = args.next() {
        match arg.to_str() {
            Some("--executable" | "--bios" | "--pitch-ram") => return Err("removed original-input option. The driver is embedded. Use --pitch-context JSON for frozen tuning.".into()),
            Some("--pitch-context") if pitch_context.is_none() => {
                pitch_context = Some(PathBuf::from(value(&mut args, "--pitch-context")?));
            }
            Some("--mode") if mode.is_none() => mode = Some(string(&mut args, "--mode")?),
            Some("--kind") if kind.is_none() => kind = Some(string(&mut args, "--kind")?),
            Some("--disc-root") if disc_root.is_none() => {
                disc_root = Some(PathBuf::from(value(&mut args, "--disc-root")?))
            }
            Some("--archive") => archives.push(PathBuf::from(value(&mut args, "--archive")?)),
            Some("--output") if output.is_none() => {
                output = Some(PathBuf::from(value(&mut args, "--output")?))
            }
            Some("--id") if id.is_none() => id = Some(string(&mut args, "--id")?),
            Some("--reference-rate") if rate.is_none() => {
                rate = Some(string(&mut args, "--reference-rate")?.parse()?)
            }
            Some("--xa-arithmetic") if arithmetic.is_none() => {
                arithmetic = Some(match string(&mut args, "--xa-arithmetic")?.as_str() {
                    "split-floor" => Arithmetic::SplitFloor,
                    "combined-rounded" => Arithmetic::CombinedRounded,
                    _ => {
                        return Err(
                            "--xa-arithmetic requires split-floor or combined-rounded".into()
                        )
                    }
                });
            }
            Some("--xa-history") if history.is_none() => {
                history = Some(match string(&mut args, "--xa-history")?.as_str() {
                    "zero" => InitialHistory::Zero,
                    "continuous" => InitialHistory::Continuous,
                    _ => return Err("--xa-history requires zero or continuous".into()),
                });
            }
            Some("--json") if !json => json = true,
            Some("--allow-approximations") if !approximations => approximations = true,
            Some("--loops") if loops.is_none() => {
                loops = Some(string(&mut args, "--loops")?.parse()?)
            }
            Some("--type") if role.is_none() => {
                role = Some(string(&mut args, "--type")?);
            }
            _ => return Err(format!("unknown or repeated extract option {arg:?}").into()),
        }
    }
    if let Some(role) = &role {
        if mode.as_deref() != Some("audio") || kind.as_deref() != Some("bank") {
            return Err("extract --type requires --mode audio --kind bank".into());
        }
        match role.as_str() {
            "sfx" => {}
            "vocals" => return Err("bank extraction supports only --type sfx; use index/query --type vocals for observed XA cues and select a qualified XA cue ID for extraction".into()),
            _ => return Err("--type requires sfx or vocals".into()),
        }
    }
    if pitch_context.is_some() && mode.as_deref() != Some("music") {
        return Err("extract: --pitch-context requires --mode music".into());
    }
    if mode.as_deref() == Some("music") {
        if kind
            .as_deref()
            .is_some_and(|k| !matches!(k, "song" | "bank"))
            || rate.is_some()
            || arithmetic.is_some()
            || history.is_some()
        {
            return Err(
                "music extract accepts --kind song or bank without rate or XA options".into(),
            );
        }
        let standalone = kind.as_deref() == Some("bank");
        if standalone && loops.is_some() {
            return Err("music extract: --loops applies only to songs".into());
        }
        let output = output.ok_or("music extract requires --output")?;
        let pitch_context = pitch_context.as_deref().map(inputs::read).transpose()?;
        let media = inputs::media(disc_root.as_deref(), &archives)?;
        if standalone {
            let mut delivery = interchange::export_soundfont(
                &inputs::sources(&media),
                &SoundFontOptions {
                    pitch_context: pitch_context.as_deref(),
                    id,
                    allow_approximations: approximations,
                },
            )?;
            delivery.report.output = output.display().to_string();
            let report = publication::publish(&output, delivery, Some("extract.json"))?;
            if json {
                println!("{}", serde_json::to_string_pretty(&report)?);
            } else {
                println!(
                    "Wrote {} to {}/bank.sf2 and soundfont.xml",
                    report.bank, report.output
                );
                for approximation in report.playback_approximations {
                    println!("{approximation}");
                }
            }
            return Ok(0);
        }
        let mut delivery = interchange::export_music(
            &inputs::sources(&media),
            &MusicOptions {
                pitch_context: pitch_context.as_deref(),
                id,
                loops: loops.unwrap_or(2),
                allow_approximations: approximations,
            },
        )?;
        delivery.report.output = output.display().to_string();
        let report = publication::publish(&output, delivery, Some("extract.json"))?;
        if json {
            println!("{}", serde_json::to_string_pretty(&report)?);
        } else {
            println!(
                "{}: {} song folders, {} independently selectable MIDI sequences",
                report.output,
                report.songs.len(),
                report
                    .songs
                    .iter()
                    .map(|s| s.sequences.len())
                    .sum::<usize>()
            );
            for limitation in report.limitations {
                println!("Limitation: {limitation}");
            }
        }
        return Ok(0);
    }
    if mode.as_deref() != Some("audio") {
        return Err("extract requires --mode audio or music".into());
    }
    if approximations || loops.is_some() {
        return Err("--allow-approximations and --loops apply only to music extraction".into());
    }
    if matches!(kind.as_deref(), Some("xa_stream" | "xa_cue" | "xa_views")) {
        if rate.is_some() {
            return Err("--reference-rate is for banks; XA is exported at its encoded rate".into());
        }
        let output = output.ok_or("extract requires --output")?;
        let options = XaOptions {
            id,
            kind: match kind.as_deref() {
                Some("xa_cue") => XaKind::Cue,
                Some("xa_views") => XaKind::Views,
                _ => XaKind::Stream,
            },
            arithmetic: arithmetic.ok_or(
                "XA extraction requires explicit --xa-arithmetic split-floor|combined-rounded",
            )?,
            history: history
                .ok_or("XA extraction requires explicit --xa-history zero|continuous")?,
        };
        let media = inputs::media(disc_root.as_deref(), &archives)?;
        let mut delivery = interchange::export_xa(&inputs::sources(&media), &options)?;
        delivery.report.output = output.display().to_string();
        let report = publication::publish(&output, delivery, None)?;
        if json {
            println!("{}", serde_json::to_string_pretty(&report)?);
        } else {
            println!(
                "{}: {} sources, {} XA assets, {} selected sectors, {} PCM frames",
                report.output, report.sources, report.assets, report.sectors, report.pcm_frames
            );
            println!(
                "Arithmetic: {:?}; history: {}",
                report.arithmetic, report.initial_history
            );
            for source in report.unverified_sources {
                println!("Extent not verified: {source}");
            }
            for source in report.unselected_sources {
                println!("No selected assets: {source}");
            }
            for assumption in report.assumptions {
                println!("Note: {assumption}");
            }
        }
        return Ok(0);
    }
    if kind.as_deref() != Some("bank") || arithmetic.is_some() || history.is_some() {
        return Err(
            "extract requires --kind bank|xa_stream|xa_cue|xa_views; --xa-arithmetic and --xa-history apply only to XA"
                .into(),
        );
    }
    let output = output.ok_or("extract requires --output")?;
    let media = inputs::media(disc_root.as_deref(), &archives)?;
    let mut delivery = interchange::export_banks(
        &inputs::sources(&media),
        &BankOptions {
            id,
            role,
            reference_rate: rate.unwrap_or(44100),
        },
    )?;
    delivery.report.output = output.display().to_string();
    let report = publication::publish(&output, delivery, None)?;
    if json {
        println!("{}", serde_json::to_string_pretty(&report)?);
    } else {
        println!(
            "{}: {} EMI archives, {} banks, {} WAV samples, {} PCM frames at reference {} Hz",
            report.output,
            report.archives,
            report.banks,
            report.samples,
            report.pcm_frames,
            report.reference_rate
        );
        println!(
            "{} archives without audio assets preserved in audio.xml",
            report.preserved_archives
        );
        println!(
            "{} fixed PCM loops approximate continuing ADPCM predictor history",
            report.approximate_loops
        );
        for selection in &report.selected_banks {
            println!("Selected bank: {}", selection.bank);
            for role in &selection.roles {
                crate::cli::catalog::print_role(role);
            }
        }
        for assumption in report.assumptions {
            println!("Note: {assumption}");
        }
    }
    Ok(0)
}
