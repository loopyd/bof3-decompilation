use crate::{Result, digest::sha256_hex, interchange::members::Outputs};
use emi_ex_v2::image::ArchiveImage;
use serde::Serialize;
use std::collections::BTreeMap;

#[derive(Debug, Serialize)]
pub struct ArchiveReport {
    pub source: String,
    pub path: String,
    pub source_sha256: String,
    pub output_sha256: String,
    pub byte_equal: bool,
    pub changed_entries: Vec<usize>,
}

pub(crate) struct Pending {
    pub image: ArchiveImage,
    pub entries: BTreeMap<usize, Vec<u8>>,
}

impl Pending {
    pub(crate) fn merge(
        pending: &mut BTreeMap<String, Self>,
        source: &str,
        image: ArchiveImage,
        edits: impl IntoIterator<Item = (usize, Vec<u8>)>,
    ) -> Result<()> {
        use crate::{AudioError, AudioErrorKind};
        use std::collections::btree_map::Entry;
        let archive = match pending.entry(source.to_owned()) {
            Entry::Vacant(slot) => slot.insert(Self {
                image,
                entries: BTreeMap::new(),
            }),
            Entry::Occupied(slot) if slot.get().image.bytes() == image.bytes() => slot.into_mut(),
            Entry::Occupied(_) => {
                return Err(AudioError::new(
                    AudioErrorKind::Conflict,
                    format!("pack: conflicting preserved archives for source {source}"),
                )
                .into());
            }
        };
        for (entry, bytes) in edits {
            match archive.entries.entry(entry) {
                Entry::Vacant(slot) => { slot.insert(bytes); },
                Entry::Occupied(slot) if slot.get() == &bytes => {},
                Entry::Occupied(_) => return Err(AudioError::new(AudioErrorKind::Conflict,
                    format!("pack: conflicting edits for source {source} entry {entry}; selected songs sharing a bank must agree on rebuilt header/sample data")).into()),
            }
        }
        Ok(())
    }
}

pub(crate) fn rebuild(
    outputs: &mut Outputs,
    pending: BTreeMap<String, Pending>,
) -> Result<Vec<ArchiveReport>> {
    let mut reports = Vec::new();
    for (source, pending) in pending {
        let replacements = pending
            .entries
            .iter()
            .map(|(index, bytes)| (*index, bytes.as_slice()))
            .collect::<Vec<_>>();
        let image = pending.image.replace_entries(&replacements)?;
        let changed_entries = replacements
            .iter()
            .filter_map(|(index, bytes)| {
                (pending.image.entry(*index).ok() != Some(*bytes)).then_some(*index)
            })
            .collect::<Vec<_>>();
        if changed_entries.is_empty() && image.bytes() != pending.image.bytes() {
            return Err("pack: unchanged archive failed whole-file byte equality".into());
        }
        for (index, _) in image.entries().iter().enumerate() {
            let expected = pending
                .entries
                .get(&index)
                .map(Vec::as_slice)
                .unwrap_or(pending.image.entry(index)?);
            if image.entry(index)? != expected {
                return Err(format!("pack: entry {index} verification failed").into());
            }
        }
        let path = format!("archives/{}.EMI", sha256_hex(source.as_bytes()));
        outputs.add(&path, image.bytes())?;
        reports.push(ArchiveReport {
            source,
            path,
            source_sha256: sha256_hex(pending.image.bytes()),
            output_sha256: sha256_hex(image.bytes()),
            byte_equal: image.bytes() == pending.image.bytes(),
            changed_entries,
        });
    }
    Ok(reports)
}
