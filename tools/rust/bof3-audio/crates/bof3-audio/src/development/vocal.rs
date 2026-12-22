//! Qualify the original raw disc and the confirmed Japanese vocal cue.

use crate::{
    Result,
    archive::disc::{DiscImage, RAW_SECTOR_BYTES},
    catalog::{model::XaCue, music},
    digest::sha256_hex,
    interchange::Member,
    machine::{image::executable::Executable, reference},
    xa,
};
use serde::Serialize;

const JAPANESE_VOCAL: u16 = 0x2000;
const CDDA_SHA256: &str = "ce5509fad13f6210656c9d29fb536b47abe5f824467177652c91b5c500470c77";

#[derive(Serialize)]
pub(super) struct Media {
    cue_sheet: String,
    cue_sheet_sha256: String,
    tracks: [Track; 2],
    lead_out_lba: u64,
    source_lba: u32,
    source_sectors: usize,
    source_sha256: String,
    pub cue: XaCue,
    pub coding: u8,
}

#[derive(Serialize)]
struct Track {
    number: u8,
    file: String,
    mode: &'static str,
    sha256: String,
    index_01: u64,
    pregap_lba: u64,
    start_lba: u64,
    end_lba: u64,
}

pub(super) fn prepare(
    exe: &Executable,
    sheet: Member,
    data: Member,
    cdda: Member,
) -> Result<Media> {
    let (data_sha256, data_sectors) =
        qualify_track(&data, 442_938_048, &music::disc_evidence()?.track_sha256)?;
    let (cdda_sha256, cdda_sectors) = qualify_track(&cdda, 37_396_800, CDDA_SHA256)?;
    let cue = reference::mapping::read_cues(exe)?
        .into_iter()
        .find(|cue| cue.packed_id == JAPANESE_VOCAL)
        .ok_or("vocal compile: original selector lacks the qualified Japanese cue")?;
    let disc = DiscImage::from_bytes(data.bytes)?;
    let entry = disc
        .files()
        .get(cue.disc_path)
        .ok_or("vocal compile: missing VOICE.STR")?;
    let source_lba = entry.lba;
    let source_sectors = entry.sector_count();
    if u64::from(source_lba) + cue.sector_start as u64 != u64::from(cue.runtime_start_lba) {
        return Err("vocal compile: mounted source LBA disagrees with original selector".into());
    }
    let source = disc.read_xa(cue.disc_path)?;
    let source_sha256 = sha256_hex(source.bytes());
    xa::reference::identify(&source_sha256)
        .filter(|record| !record.is_truncated() && record.reference_source == cue.disc_path)
        .ok_or("vocal compile: expected the complete original VOICE.STR extent")?;
    let coding = source
        .sectors()
        .get(cue.sector_start)
        .ok_or("vocal compile: cue starts outside the source")?
        .coding;
    for index in 0..cue.sector_count {
        let sector = source
            .sectors()
            .get(cue.sector_start + index * cue.sector_stride)
            .ok_or("vocal compile: cue extends outside the source")?;
        if [sector.file, sector.channel, sector.coding] != [cue.filter_file, cue.channel, coding]
            || sector.submode & 0x64 != 0x64
        {
            return Err("vocal compile: selected sectors disagree with the original cue".into());
        }
    }
    let lead_out_lba = data_sectors + cdda_sectors;
    Ok(Media {
        cue_sheet: sheet.name,
        cue_sheet_sha256: sha256_hex(&sheet.bytes),
        tracks: [
            Track {
                number: 1,
                file: data.name,
                mode: "MODE2/2352",
                sha256: data_sha256,
                index_01: 0,
                pregap_lba: 0,
                start_lba: 0,
                end_lba: data_sectors,
            },
            Track {
                number: 2,
                file: cdda.name,
                mode: "AUDIO",
                sha256: cdda_sha256,
                index_01: 150,
                pregap_lba: data_sectors,
                start_lba: data_sectors + 150,
                end_lba: lead_out_lba,
            },
        ],
        lead_out_lba,
        source_lba,
        source_sectors,
        source_sha256,
        cue,
        coding,
    })
}

fn qualify_track(track: &Member, bytes: u64, expected: &str) -> Result<(String, u64)> {
    if track.bytes.len() as u64 != bytes {
        return Err(format!("vocal compile: wrong raw track size for {}", track.name).into());
    }
    let hash = sha256_hex(&track.bytes);
    if hash != expected {
        return Err(format!("vocal compile: wrong US track SHA-256 for {}", track.name).into());
    }
    Ok((hash, bytes / RAW_SECTOR_BYTES))
}
