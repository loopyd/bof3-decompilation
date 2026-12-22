//! Fixed twelve-byte equipment and ability names in the US GAME.EMI tables.

use std::collections::BTreeSet;
use std::path::Path;

use serde::{Deserialize, Serialize};

use crate::digest::sha256_hex;
use crate::models::{Error, Result, invalid, literal_byte, literal_char};

pub const SCHEMA: &str = "bof3.record-text/v1";
use crate::game::{LOAD, NAME_TABLES as TABLES};

#[derive(Serialize, Deserialize)]
#[serde(deny_unknown_fields)]
pub struct Document {
    schema: String,
    pub(crate) source: String,
    pub(crate) source_sha256: String,
    entry: usize,
    load_address: u32,
    equipment_resolver: u32,
    equipment_name_copy_consumer: u32,
    ability_name_copy_consumer: u32,
    pub names: Vec<Name>,
}

#[derive(Serialize, Deserialize)]
#[serde(deny_unknown_fields)]
pub struct Name {
    pub family: String,
    pub index: usize,
    pub file_offset: usize,
    pub address: u32,
    pub(crate) capacity: usize,
    pub text: String,
}

pub fn supports(data: &[u8]) -> bool {
    crate::game::supports_archive(data)
}

pub(crate) fn encode_name(text: &str, capacity: usize) -> Result<Vec<u8>> {
    let bytes: Vec<_> = text
        .chars()
        .map(|character| {
            literal_byte(character).ok_or_else(|| {
                Error::invalid(format!(
                    "name character {character:?} has no literal encoding"
                ))
            })
        })
        .collect::<Result<_>>()?;
    if bytes.len() > capacity {
        return Err(Error::capacity(
            bytes.len(),
            capacity,
            format!("record name exceeds its {capacity}-byte field"),
        ));
    }
    Ok(bytes)
}

pub(crate) fn decode_name(bytes: &[u8], file_offset: usize) -> Result<String> {
    let end = bytes
        .iter()
        .position(|byte| *byte == 0)
        .unwrap_or(bytes.len());
    if bytes[end..].iter().any(|byte| *byte != 0) {
        return invalid(format!(
            "nonzero bytes after name terminator at {file_offset:#x}"
        ));
    }
    bytes[..end]
        .iter()
        .map(|byte| {
            literal_char(*byte).ok_or_else(|| {
                Error::invalid(format!(
                    "unknown literal name byte {byte:#x} at {file_offset:#x}"
                ))
            })
        })
        .collect()
}

fn record_count() -> usize {
    TABLES.iter().map(|(_, _, count, _)| count).sum()
}

fn record_address(file_offset: usize) -> Result<u32> {
    file_offset
        .checked_sub(0x800)
        .filter(|&offset| offset <= crate::game::PAYLOAD_SIZE - 12)
        .and_then(|offset| u32::try_from(offset).ok())
        .and_then(|offset| LOAD.checked_add(offset))
        .ok_or_else(|| Error::invalid("name record address outside the GAME payload".into()))
}

pub fn extract(path: &Path, data: &[u8]) -> Result<Document> {
    if !supports(data) {
        return invalid("unsupported name record layout");
    }
    let mut names = Vec::with_capacity(record_count());
    for &(family, start, count, stride) in TABLES {
        for index in 0..count {
            let file_offset = start + index * stride;
            let bytes = &data[file_offset..file_offset + 12];
            let text = decode_name(bytes, file_offset)?;
            names.push(Name {
                family: family.into(),
                index,
                file_offset,
                address: record_address(file_offset)?,
                capacity: 12,
                text,
            });
        }
    }
    Ok(Document {
        schema: SCHEMA.into(),
        source: path.to_string_lossy().into(),
        source_sha256: sha256_hex(data),
        entry: 0,
        load_address: LOAD,
        equipment_resolver: 0x80165d48,
        equipment_name_copy_consumer: 0x801f1a30,
        ability_name_copy_consumer: 0x801d3d64,
        names,
    })
}

pub fn parse(bytes: &[u8]) -> Result<Document> {
    let document: Document = serde_json::from_slice(bytes)?;
    if document.schema != SCHEMA
        || document.entry != 0
        || document.load_address != LOAD
        || document.equipment_resolver != 0x80165d48
        || document.equipment_name_copy_consumer != 0x801f1a30
        || document.ability_name_copy_consumer != 0x801d3d64
        || document.source_sha256.len() != 64
        || !document
            .source_sha256
            .bytes()
            .all(|byte| byte.is_ascii_hexdigit())
    {
        return invalid("invalid name record document identity");
    }
    let mut seen = BTreeSet::new();
    for row in &document.names {
        let &(_, start, count, stride) = TABLES
            .iter()
            .find(|(family, _, _, _)| *family == row.family)
            .ok_or_else(|| Error::invalid("unknown name family".into()))?;
        if row.index >= count
            || row.file_offset != start + row.index * stride
            || row.capacity != 12
            || row.address != record_address(row.file_offset)?
            || !seen.insert((&row.family, row.index))
        {
            return invalid("unknown or duplicate name record allocation");
        }
        encode_name(&row.text, 12).map_err(|error| {
            error
                .codec()
                .at_rows(None, vec![row.index], Some(row.file_offset))
        })?;
    }
    if seen.len() != record_count() {
        return invalid("name record document must retain every supported name");
    }
    Ok(document)
}

pub fn render(document: &Document) -> Result<Vec<u8>> {
    Ok(serde_json::to_vec_pretty(document)?)
}
