//! Read-only catalog command surface.

use super::{string, value};
use crate::{Result, inputs};
use bof3_audio::catalog::{Asset, Catalog, Kind, Mode, Report, Role, RoleEvidence, Selector};
use serde::Serialize;
use std::{ffi::OsString, path::PathBuf};

pub const HELP: &str = "\n index --mode audio|music (--disc-root DIR | --archive FILE...) [--kind KIND] [--json]\n\
 query --mode audio|music (--disc-root DIR | --archive FILE...) --id ID [--kind KIND] [--json]\n\
 map --mode audio|music (--disc-root DIR | --archive FILE...) [--json]\n\
 Every catalog includes verified US loader associations from the embedded driver.\n\
 Music query accepts --cue NUMBER instead of --id, supported US cues: 0..164.\n\
 KIND: bank, sample, song, sequence, xa_stream, xa_cue. Repeat --archive for multiple files.\n\
 Numeric IDs: bank/song entry number, sample ID, SEP sequence ID, XA channel, packed XA cue ID (decimal or 0x-prefixed hex).\n\
 Ambiguous numbers require a qualified ID from index; sequence qualified IDs use sequence index.\n\
 Disc-root identities use relative paths; explicit archives use canonical absolute paths.\n\
 Audio index/query accept --type sfx|vocals. SFX roles identify local bank/sample references.\n\
 Vocals selects only source-qualified XA cues with direct listening evidence; other XA content remains unresolved.\n\
 Roles do not establish active context or accepted playback.\n\
 Original music archives resolve by whole-file SHA-256. Other song identities,\n\
 active runtime layout, and XA scheduler endpoints remain unresolved.\n";

pub fn run(operation: &str, mut args: impl Iterator<Item = OsString>) -> Result<u8> {
    let mut mode = None;
    let mut root = None;
    let mut archives = Vec::new();
    let mut kind = None;
    let mut role = None;
    let mut id = None;
    let mut cue = None;
    let mut json = false;
    while let Some(arg) = args.next() {
        match arg.to_str() {
            Some("--mode") if mode.is_none() => mode = Some(string(&mut args, "--mode")?),
            Some("--disc-root") if root.is_none() => {
                root = Some(PathBuf::from(value(&mut args, "--disc-root")?))
            }
            Some("--archive") => archives.push(PathBuf::from(value(&mut args, "--archive")?)),
            Some("--kind") if operation != "map" && kind.is_none() => {
                kind = Some(string(&mut args, "--kind")?)
            }
            Some("--executable" | "--bios") => return Err("catalog commands use the embedded driver and no longer accept --executable or --bios".into()),
            Some("--id") if operation == "query" && id.is_none() => {
                id = Some(string(&mut args, "--id")?)
            }
            Some("--cue") if operation == "query" && cue.is_none() => {
                cue = Some(string(&mut args, "--cue")?.parse::<u16>()?)
            }
            Some("--json") if !json => json = true,
            Some("--type") if operation != "map" && role.is_none() => {
                role = Some(string(&mut args, "--type")?)
            }
            _ => return Err(format!("unknown, repeated, or inapplicable option {arg:?}").into()),
        }
    }
    let mode = match mode.as_deref() {
        Some("music") => Mode::Music,
        Some("audio") => Mode::Audio,
        Some(_) => return Err("--mode must be audio or music".into()),
        None => return Err("--mode required".into()),
    };
    if let Some(role) = &role {
        if mode != Mode::Audio {
            return Err("--type requires --mode audio".into());
        }
        if !matches!(role.as_str(), "sfx" | "vocals") {
            return Err("--type requires sfx or vocals".into());
        }
    }
    let kind = match kind.as_deref() {
        Some("bank") => Some(Kind::Bank),
        Some("sample") => Some(Kind::Sample),
        Some("song") => Some(Kind::Song),
        Some("sequence") => Some(Kind::Sequence),
        Some("xa_stream") => Some(Kind::XaStream),
        Some("xa_cue") => Some(Kind::XaCue),
        None => None,
        _ => {
            return Err(
                "unknown --kind; use bank, sample, song, sequence, xa_stream, or xa_cue".into(),
            );
        }
    };
    if matches!(
        (mode, kind),
        (Mode::Audio, Some(Kind::Song | Kind::Sequence))
            | (Mode::Music, Some(Kind::XaStream | Kind::XaCue))
    ) {
        return Err("--kind conflicts with --mode".into());
    }
    if operation == "query" && id.is_some() == cue.is_some() {
        return Err("query requires exactly one of --id or --cue".into());
    }
    if cue.is_some() && (mode != Mode::Music || kind.is_some_and(|k| k != Kind::Sequence)) {
        return Err("--cue requires --mode music and sequence kind (if specified)".into());
    }
    let media = inputs::media(root.as_deref(), &archives)?;
    let mut catalog = Catalog::from_sources(&inputs::sources(&media))?;
    if operation == "map" {
        let mapping = catalog.mapping()?;
        if json {
            println!("{}", serde_json::to_string_pretty(mapping)?);
        } else {
            println!("{}: {}", mapping.schema, mapping.profile.id);
            for reference in &mapping.references {
                println!(
                    "{}@0x{:08X} (EXE +0x{:X}): {}",
                    reference.target,
                    reference.address,
                    reference.executable_file_offset,
                    reference.role
                );
            }
            for association in &mapping.associations {
                println!(
                    "{}: load slot {}, game bank {}, bodies [{}], songs [{}]",
                    association.bank,
                    association.load_slot,
                    association
                        .game_bank_id
                        .map_or_else(|| "unresolved".to_owned(), |id| id.to_string()),
                    association.body_entries.join(", "),
                    association.songs.join(", ")
                );
            }
            for group in &mapping.shared_banks {
                println!(
                    "Identical bank payloads: {} (VH {} bytes, VB {} bytes; game identities remain separate)",
                    group.banks.join(", "),
                    group.header_bytes,
                    group.body_bytes
                );
            }
            for cue in &mapping.music.cues {
                println!(
                    "{}: {} -> bank {}, sequence {} [{}] {}",
                    cue.id,
                    cue.disc_path,
                    cue.game_bank_id,
                    cue.sequence_index,
                    cue.sequence_assets.join(", "),
                    cue.resolution
                );
            }
            for record in &mapping.xa.cues {
                for binding in &record.bindings {
                    println!(
                        "XA {:#06x}: {} file {}, channel {}, sectors {}..={} stride {}: {} missing sectors; {}",
                        record.cue.packed_id,
                        binding.source,
                        record.cue.filter_file,
                        record.cue.channel,
                        record.cue.sector_start,
                        record.cue.last_sector,
                        record.cue.sector_stride,
                        binding.missing_selected_sectors,
                        binding.asset.as_deref().unwrap_or("unavailable")
                    );
                }
            }
            for unresolved in &mapping.unresolved {
                println!("Unresolved: {unresolved}");
            }
        }
        return Ok(0);
    }
    if let Some(role) = &role {
        catalog
            .assets
            .retain(|asset| asset.roles.iter().any(|evidence| evidence.role == role));
    }
    if operation == "query" {
        let selector = match cue {
            Some(cue) => Selector::MusicCue(cue),
            None => Selector::Asset {
                mode,
                kind,
                id: id.as_deref().ok_or("missing query ID")?,
            },
        };
        let asset = catalog.resolve(selector)?;
        if json {
            #[derive(Serialize)]
            struct Query<'a> {
                schema: &'static str,
                asset: &'a Asset,
                unresolved: &'a [&'static str],
                runtime_mapping: Option<&'a Report>,
            }
            println!(
                "{}",
                serde_json::to_string_pretty(&Query {
                    schema: "bof3.audio-query/v1",
                    asset,
                    unresolved: &catalog.unresolved,
                    runtime_mapping: catalog.runtime_mapping.as_ref(),
                })?
            );
        } else {
            print_asset(asset);
            println!("{}", serde_json::to_string_pretty(&asset.data)?);
            print_unresolved(&catalog);
        }
    } else {
        catalog.assets.retain(|a| {
            a.matches_mode(mode.name()) && kind.is_none_or(|kind| a.kind() == kind.name())
        });
        if json {
            println!("{}", serde_json::to_string_pretty(&catalog)?);
        } else {
            println!(
                "{}: {} sources, {} assets",
                catalog.schema,
                catalog.sources.len(),
                catalog.assets.len()
            );
            for asset in &catalog.assets {
                print_asset(asset);
            }
            print_unresolved(&catalog);
        }
    }
    Ok(0)
}

fn print_asset(asset: &Asset) {
    println!(
        "{}\t{}\tcontent={}\tgame_bank={:?}\tgame_songs={:?}",
        asset.id,
        asset.kind(),
        asset.content_type,
        asset.game_bank_id,
        asset.game_song_ids
    );
    for evidence in &asset.roles {
        print_role(evidence);
    }
}

pub(crate) fn print_role(evidence: &Role) {
    match &evidence.evidence {
        RoleEvidence::LocalDispatch {
            auxiliary_entry,
            reference_rows,
            target,
            dispatcher,
            dispatcher_file_offset,
            handler,
            handler_file_offset,
            sample_references,
        } => {
            println!(
                "Role {}: {} via {} rows {:?}; {}@0x{:08X} (EXE +0x{:X}) -> 0x{:08X} (EXE +0x{:X}); {}",
                evidence.role,
                evidence.scope,
                auxiliary_entry,
                reference_rows,
                target,
                dispatcher,
                dispatcher_file_offset,
                handler,
                handler_file_offset,
                evidence.playback
            );
            for sample in sample_references {
                println!(
                    "Sample reference: row {}, layer {}, program {}, physical tone {}, VH +0x{:X}; {}@0x{:08X} (EXE +0x{:X})",
                    sample.row,
                    sample.layer,
                    sample.program,
                    sample.tone,
                    sample.header_offset,
                    target,
                    sample.sample_reader,
                    sample.sample_reader_file_offset
                );
            }
        }
        RoleEvidence::XaContentObservation {
            source_sha256,
            reference_source,
            cue,
            coding,
            observer,
            observation,
            language,
            wav_sha256,
            pcm_frames,
            sample_rate,
            channels,
            initial_history,
            arithmetic,
        } => {
            println!(
                "Role {}: {} via {} cue {:#06x}, file {}, channel {}, coding {:#04x}, sectors {}..={} stride {}; {}: {}; language {}; {}",
                evidence.role,
                evidence.scope,
                reference_source,
                cue.packed_id,
                cue.filter_file,
                cue.channel,
                coding,
                cue.sector_start,
                cue.last_sector,
                cue.sector_stride,
                observer,
                observation,
                language,
                evidence.playback
            );
            println!(
                "Content evidence: source SHA-256 {source_sha256}; WAV SHA-256 {wav_sha256}; {pcm_frames} frames, {sample_rate} Hz, {channels} channel(s), {initial_history}, {arithmetic}"
            );
        }
    }
}

fn print_unresolved(catalog: &Catalog) {
    for message in &catalog.unresolved {
        println!("Unresolved: {message}");
    }
}
