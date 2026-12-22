//! US music cue lookup with independently verified disc-file identities.
//! Media identities and owned cue records preserve original source provenance.

use crate::catalog::model::{Cue, DiscEvidence, MusicMap};
use crate::{
    Result,
    catalog::{
        mapping::Mapping,
        model::{AssetData, Catalog},
    },
    machine::image::profile::US_EXE_SHA256,
};
use std::collections::{BTreeMap, BTreeSet};

fn has_disc_path(source: &str, path: &str) -> bool {
    source == path || source.ends_with(&format!("/{path}"))
}

pub const CUE_TABLE: u32 = 0x8018_1eb8;
pub const FILE_TABLE: u32 = 0x8018_2444;
pub const SUPPORTED_CUES: u16 = 165;

pub fn disc_evidence() -> Result<DiscEvidence> {
    let evidence: DiscEvidence = serde_json::from_str(include_str!("music.json"))?;
    if evidence.schema != "bof3.audio-us-music-files/v1"
        || evidence.executable_sha256 != US_EXE_SHA256
        || evidence.file_lba_table != FILE_TABLE
        || evidence.files.len() != 81
    {
        return Err("invalid compiled US disc identity metadata".into());
    }
    let mut slots = BTreeSet::new();
    for file in &evidence.files {
        if !slots.insert(file.slot)
            || !(209..=289).contains(&file.slot)
            || file.sha256.len() != 64
            || !file.sha256.bytes().all(|b| b.is_ascii_hexdigit())
        {
            return Err("invalid or duplicate compiled US music identity".into());
        }
    }
    Ok(evidence)
}

pub fn resolve(catalog: &mut Catalog, mapping: &Mapping) -> Result<MusicMap> {
    let profile = &mapping.profile;
    let evidence = disc_evidence()?;
    for asset in &mut catalog.assets {
        asset.game_song_ids.clear();
    }
    let files: BTreeMap<_, _> = evidence
        .files
        .iter()
        .map(|file| (file.slot, file))
        .collect();
    let mut source_cues: BTreeMap<_, Vec<u16>> = catalog
        .assets
        .iter()
        .filter(|asset| matches!(asset.data, AssetData::Song { .. }))
        .map(|asset| (asset.id.clone(), Vec::new()))
        .collect();
    let mut cues = Vec::new();
    let mut reached_files = BTreeSet::new();
    for game_song_id in 0..SUPPORTED_CUES {
        let address = CUE_TABLE + u32::from(game_song_id) * 4;
        let at = usize::from(game_song_id) * 4;
        let file_slot = u16::from_le_bytes(mapping.music[at..at + 2].try_into()?);
        let bank = mapping.music[at + 2];
        let sequence = mapping.music[at + 3];
        let file = files
            .get(&file_slot)
            .ok_or("US cue points outside the verified music file slots")?;
        if bank >= 7 || sequence >= 4 {
            return Err("US music cue has unsupported bank/sequence fields".into());
        }
        reached_files.insert(file_slot);
        let sources: BTreeSet<_> = catalog
            .sources
            .iter()
            .filter(|source| {
                source.bytes == file.bytes && source.sha256.as_deref() == Some(file.sha256.as_str())
            })
            .filter(|source| {
                // A known original file retains its identity when its identical
                // peer is absent. Only unqualified paths offer content aliases.
                let identified = evidence.files.iter().any(|known| {
                    source.bytes == known.bytes
                        && source.sha256.as_deref() == Some(known.sha256.as_str())
                        && has_disc_path(&source.source, &known.path)
                });
                !identified || has_disc_path(&source.source, &file.path)
            })
            .map(|source| source.source.as_str())
            .collect();
        // Distinct shipped filenames can have byte-identical contents (BGMBAT00/02).
        // Preserve a supplied disc-qualified identity before offering content aliases.
        let qualified: BTreeSet<_> = sources
            .iter()
            .copied()
            .filter(|source| has_disc_path(source, &file.path))
            .collect();
        let path_matched = !qualified.is_empty();
        let mut sequence_assets = Vec::new();
        let mut songs = BTreeSet::new();
        for asset in &mut catalog.assets {
            if !sources.contains(asset.source.as_str())
                || asset.game_bank_id != Some(u16::from(bank))
            {
                continue;
            }
            if let AssetData::Sequence { song, metadata } = &asset.data
                && metadata.sequence_index == usize::from(sequence)
            {
                source_cues
                    .get_mut(song)
                    .ok_or("sequence parent is absent")?
                    .push(game_song_id);
                if path_matched && !qualified.contains(asset.source.as_str()) {
                    continue;
                }
                asset.game_song_ids.push(game_song_id);
                sequence_assets.push(asset.id.clone());
                songs.insert(song.clone());
            }
        }
        for asset in &mut catalog.assets {
            if songs.contains(&asset.id) {
                asset.game_song_ids.push(game_song_id);
            }
        }
        let resolution = match sequence_assets.len() {
            0 if sources.is_empty() => "original_source_not_supplied",
            0 => "sequence_association_unresolved",
            1 if path_matched => "disc_path_and_whole_file_identity_match",
            1 => "whole_file_identity_match",
            _ => "ambiguous_supplied_sources",
        };
        cues.push(Cue {
            id: format!("{}#cue={game_song_id}", profile.id),
            game_song_id,
            record_address: address,
            file_slot,
            disc_lba: file.lba,
            disc_path: file.path.clone(),
            game_bank_id: bank,
            sequence_index: sequence,
            sequence_assets,
            resolution,
        });
    }
    if reached_files.len() != 81 {
        return Err("US supported cues do not cover all verified music files".into());
    }
    let next_slot = u16::from_le_bytes(mapping.music[660..662].try_into()?);
    if files.contains_key(&next_slot) {
        return Err("US cue prefix ends before another recognized music record".into());
    }
    for asset in &mut catalog.assets {
        asset.game_song_ids.sort_unstable();
        asset.game_song_ids.dedup();
    }
    Ok(MusicMap {
        cue_table: CUE_TABLE,
        supported_cues: SUPPORTED_CUES,
        extent_evidence: "165 consecutive media-backed records cover all 81 BGM files; next record is not a supported music file; caller bounds remain unverified",
        disc_evidence: evidence,
        cues,
        source_cues,
    })
}
