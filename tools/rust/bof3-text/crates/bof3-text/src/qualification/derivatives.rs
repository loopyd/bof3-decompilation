use std::collections::BTreeMap;

use crate::{
    Result,
    coverage::FileRecord,
    digest::sha256_hex,
    models::Entry,
    original::{Disc, File},
};

const PROJECT: &str = "Breath of Fire III (USA).xml";
const LICENSE: &str = "license_data.dat";
const AUDIO: &str = "track02.wav";
const LICENSE_SHA256: &str = "6f76a9947cfacfca9ccffc68953de17a1e17bc0f4e72b35b8b11938b41b174b5";
const AUDIO_SHA256: &str = "8e4a881152ec055823afd1c6275220c960cba2a57391cd920a37e6fb2e99a11b";

struct Expected {
    sha256: String,
    source: String,
    status: &'static str,
}

#[derive(Default)]
pub(crate) struct Exports {
    expected: BTreeMap<String, Expected>,
}

impl Exports {
    pub(crate) fn for_disc(disc: &Disc) -> Self {
        let mut exports = Self::default();
        for (path, digest, source, status) in [
            (
                PROJECT,
                disc.project_sha256.as_str(),
                "US ISO directory records and CUE name (bof3-disk metadata::write_project)",
                "verified-disc-export",
            ),
            (
                LICENSE,
                LICENSE_SHA256,
                "US DATA track sectors 0..12, bytes 16..2352 per sector (bof3-disk Image::read_license)",
                "verified-disc-export",
            ),
            (
                AUDIO,
                AUDIO_SHA256,
                "US CDDA track 2 PCM export (bof3-disk cue::extract_audio_tracks)",
                "verified-audio-export",
            ),
        ] {
            exports.expected.insert(
                path.into(),
                Expected {
                    sha256: digest.into(),
                    source: source.into(),
                    status,
                },
            );
        }
        exports
    }

    pub(crate) fn register_archive(
        &mut self,
        file: &File,
        version: u32,
        entries: &[(Entry, &[u8])],
    ) -> Result<()> {
        let Some(base) = file.path.strip_suffix(".EMI") else {
            return Ok(());
        };
        let mut descriptions = Vec::with_capacity(entries.len());
        for (entry, payload) in entries {
            let name = format!("{}.bin", entry.index);
            descriptions.push(serde_json::json!({
                "first4":entry.check_word, "index":entry.index, "name":name,
                "ram_ptr":entry.ram_ptr, "size":entry.size, "type":entry.transfer_mode
            }));
            self.expected.insert(
                format!("{base}/{name}"),
                Expected {
                    sha256: sha256_hex(payload),
                    source: format!("{}#{}", file.path, entry.index),
                    status: "verified-derivative",
                },
            );
        }
        let metadata = serde_json::to_vec_pretty(&serde_json::json!({
            "archive_version":version,"entries":descriptions,"version":1
        }))?;
        self.expected.insert(
            format!("{base}/emi.json"),
            Expected {
                sha256: sha256_hex(&metadata),
                source: file.path.clone(),
                status: "verified-derivative",
            },
        );
        Ok(())
    }

    pub(crate) fn account(&self, record: &mut FileRecord) -> bool {
        if let Some(expected) = self.expected.get(&record.path)
            && expected.sha256 == record.sha256
        {
            record.status = expected.status.into();
            record.derived_from = Some(expected.source.clone());
            return true;
        }
        false
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn record(name: &str, digest: &str) -> FileRecord {
        FileRecord {
            path: name.into(),
            size: 0,
            sha256: digest.into(),
            status: "unresolved".into(),
            ranges: vec![],
            derived_from: None,
        }
    }

    #[test]
    fn extraction_names_alone_and_renamed_bytes_have_no_authority() {
        let disc = crate::original::disc().unwrap();
        let exports = Exports::for_disc(disc);
        for (path, hash) in [
            (LICENSE, LICENSE_SHA256),
            (AUDIO, AUDIO_SHA256),
            (PROJECT, disc.project_sha256.as_str()),
        ] {
            let mut item = record(path, hash);
            assert!(exports.account(&mut item));
            assert!(item.ranges.is_empty());
            assert!(item.derived_from.is_some());
            assert!(!exports.account(&mut record(path, &sha256_hex(b"changed"))));
            assert!(!exports.account(&mut record("missing", hash)));
        }
    }
}
