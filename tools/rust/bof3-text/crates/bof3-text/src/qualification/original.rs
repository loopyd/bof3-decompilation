//! Original-US file identity used by coverage and loader-specific payload rules.

use std::sync::OnceLock;

use bof3_textures::ranges::NontextRange;
use serde::Deserialize;

use crate::digest::sha256_hex;
use crate::models::{Entry, Error, Result};

pub const DISC: &str = include_str!("../../../../../../../config/original-us-disc.json");
pub const US_EXECUTABLE_SHA256: &str =
    "0af39fb1ffcf25e4bdf2730173f397b5b5f6c44989114fe9b59b92ab7c0eb21a";

#[derive(Deserialize)]
pub struct Disc {
    pub release: String,
    pub project_sha256: String,
    pub files: Vec<File>,
}

#[derive(Deserialize)]
pub struct File {
    pub path: String,
    pub size: usize,
    pub sha256: String,
    pub emi_entries: Option<usize>,
}

pub fn disc() -> Result<&'static Disc> {
    static ORIGINAL: OnceLock<std::result::Result<Disc, String>> = OnceLock::new();
    ORIGINAL
        .get_or_init(|| serde_json::from_str(DISC).map_err(|error| error.to_string()))
        .as_ref()
        .map_err(|error| Error::invalid(format!("original US disc qualification: {error}")))
}

/// Whole-archive identity, independent of the input's path or regional label.
pub fn archive_identity(data: &[u8]) -> Result<(bool, String)> {
    let original = disc()?;
    let digest = sha256_hex(data);
    let matched = original
        .files
        .iter()
        .any(|file| file.emi_entries.is_some() && file.size == data.len() && file.sha256 == digest);
    Ok((matched, digest))
}

/// Reviewed numeric fields and instruction bodies in exact original executables.
pub fn executable_nontext_ranges(
    data: &[u8],
    textures: &[NontextRange],
    strings: &[crate::executable::Text],
) -> Vec<NontextRange> {
    if data.len() == 122_880
        && sha256_hex(data) == "21b3f791e450ff308a874e3691d0c0c88df428464f9ad08ea2c7a680a6c0dd2c"
    {
        return super::resident::logo(data, strings).unwrap_or_default();
    }
    if data.len() != 1_445_888 || sha256_hex(data) != US_EXECUTABLE_SHA256 {
        return Vec::new();
    }
    let mut ranges = textures.to_vec();
    if let Some(extra) = super::resident::slus(data, strings)
        .and_then(|spans| uncovered_nontext_ranges(data.len(), spans, &ranges))
    {
        ranges.extend(extra);
    }
    ranges
}

pub fn payload_nontext_ranges(
    entry: Entry,
    data: &[u8],
    original_us: bool,
    textures: &[NontextRange],
    entries: &[(Entry, &[u8])],
) -> Option<Vec<NontextRange>> {
    if !original_us {
        return None;
    }
    let mut ranges = textures.to_vec();
    for spans in [
        super::field::nontext(entry, data, entries),
        super::scenario::nontext(entry, data),
        super::battle::nontext(entry, data),
        super::battle_menu::nontext(entry, data),
        super::special::nontext(entry, data),
        super::minigames::nontext(entry, data),
        super::shop::nontext(entry, data),
        super::menus::nontext(entry, data),
    ] {
        if !spans.is_empty() {
            ranges.extend(uncovered_nontext_ranges(data.len(), spans, &ranges)?);
        }
    }

    (!ranges.is_empty()).then_some(ranges)
}

fn uncovered_nontext_ranges(
    size: usize,
    ranges: Vec<NontextRange>,
    previous: &[NontextRange],
) -> Option<Vec<NontextRange>> {
    if previous.is_empty() {
        if ranges.iter().any(|range| {
            range.length == 0
                || range
                    .offset
                    .checked_add(range.length)
                    .is_none_or(|end| end > size)
        }) {
            return None;
        }
        return Some(ranges);
    }
    let mut covered = vec![false; size];
    for range in previous {
        covered
            .get_mut(range.offset..range.offset.checked_add(range.length)?)?
            .fill(true);
    }
    let mut additions = Vec::new();
    for range in ranges {
        let end = range.offset.checked_add(range.length)?;
        let known = covered.get(range.offset..end)?;
        let mut at = 0;
        while at < known.len() {
            if known[at] {
                at += 1;
                continue;
            }
            let start = at;
            while at < known.len() && !known[at] {
                at += 1;
            }
            additions.push(NontextRange {
                offset: range.offset + start,
                length: at - start,
                evidence: range.evidence,
            });
        }
    }
    Some(additions)
}
