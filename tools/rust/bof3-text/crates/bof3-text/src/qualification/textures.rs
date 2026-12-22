//! Consume source-bound graphics roles from the texture component.

use bof3_textures::ranges::{self, Identity, NontextRange, Source};

use crate::digest::sha256_hex;
use crate::models::{Entry, Error, Result};

#[derive(Clone, Debug)]
pub struct Owner {
    identity: &'static Identity,
}

pub struct ArchiveContext {
    pub original_us: bool,
    source: Option<Source>,
}

fn invalid(message: impl Into<String>) -> Error {
    Error::invalid(format!("texture owner: {}", message.into()))
}

impl Owner {
    pub fn load() -> Result<Self> {
        let identity = ranges::identity();
        if identity.schema != "bof3.texture-ranges/v1"
            || identity.qualification_sha256 != sha256_hex(crate::original::DISC.as_bytes())
            || identity.interpretation_sha256.len() != 64
            || !identity
                .interpretation_sha256
                .bytes()
                .all(|byte| byte.is_ascii_hexdigit())
        {
            return Err(invalid(
                "unsupported range protocol or source qualification",
            ));
        }
        Ok(Self { identity })
    }

    pub fn fingerprint(&self) -> Result<String> {
        serde_json::to_vec(self.identity)
            .map(|bytes| sha256_hex(&bytes))
            .map_err(|error| invalid(error.to_string()))
    }

    fn classify(&self, bytes: &[u8], digest: &str, original_us: bool) -> Result<Source> {
        let report = ranges::classify(bytes).map_err(|error| invalid(error.to_string()))?;
        if report.identity != self.identity {
            return Err(invalid(
                "range interpretation changed during the text operation",
            ));
        }
        let mut source = report
            .source
            .ok_or_else(|| invalid("original source was not qualified"))?;
        if source.size != bytes.len() || source.sha256 != digest {
            return Err(invalid("range source does not match the current bytes"));
        }
        validate_ranges(&mut source.executable_ranges, bytes.len())?;
        if original_us {
            let entries = crate::lexagraph::entries(bytes)?;
            if entries.len() != source.entries.len() || !source.executable_ranges.is_empty() {
                return Err(invalid("range entry inventory does not match the archive"));
            }
            for ((entry, payload), supplied) in entries.iter().zip(&mut source.entries) {
                if entry != &supplied.entry || supplied.sha256 != sha256_hex(payload) {
                    return Err(invalid(
                        "range descriptor or payload does not match the archive",
                    ));
                }
                validate_ranges(&mut supplied.ranges, payload.len())?;
            }
        } else if !source.entries.is_empty() {
            return Err(invalid("executable ranges contain archive entries"));
        }
        Ok(source)
    }
}

impl ArchiveContext {
    pub fn load(bytes: &[u8], owner: Option<&Owner>) -> Result<Self> {
        let (original_us, digest) = crate::original::archive_identity(bytes)?;
        let source = if let Some(owner) = owner
            && (original_us || digest == crate::original::US_EXECUTABLE_SHA256)
        {
            Some(owner.classify(bytes, &digest, original_us)?)
        } else {
            None
        };
        Ok(Self {
            original_us,
            source,
        })
    }

    pub fn whole_vram_tiles(&self, entry: Entry) -> bool {
        self.source
            .as_ref()
            .and_then(|source| source.payload(entry))
            .is_some_and(|payload| payload.whole_vram_tiles)
    }

    pub fn payload_ranges(&self, entry: Entry) -> &[NontextRange] {
        self.source
            .as_ref()
            .and_then(|source| source.payload(entry))
            .map_or(&[], |payload| &payload.ranges)
    }

    pub fn executable_ranges(&self) -> &[NontextRange] {
        self.source
            .as_ref()
            .map_or(&[], |source| &source.executable_ranges)
    }
}

fn validate_ranges(ranges: &mut Vec<NontextRange>, size: usize) -> Result<()> {
    ranges.sort_unstable_by_key(|range| range.offset);
    let mut end = 0;
    for range in ranges.iter_mut() {
        if range.offset < end {
            return Err(invalid("range report contains overlapping fields"));
        }
        end = range
            .offset
            .checked_add(range.length)
            .filter(|&end| end <= size && range.length > 0 && !range.evidence.is_empty())
            .ok_or_else(|| invalid("range is empty or outside its source"))?;
        range.evidence = "Nontext storage verified by the texture library";
    }
    ranges.dedup_by(|next, previous| {
        if previous.offset + previous.length != next.offset {
            return false;
        }
        previous.length += next.length;
        true
    });
    Ok(())
}
