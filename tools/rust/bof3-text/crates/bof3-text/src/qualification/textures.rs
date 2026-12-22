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
        let source = report
            .source
            .ok_or_else(|| invalid("original source was not qualified"))?;
        if source.size != bytes.len() || source.sha256 != digest {
            return Err(invalid("range source does not match the current bytes"));
        }
        validate_ranges(&source.executable_ranges, bytes.len())?;
        if original_us {
            let entries = crate::lexagraph::entries(bytes)?;
            if entries.len() != source.entries.len() || !source.executable_ranges.is_empty() {
                return Err(invalid("range entry inventory does not match the archive"));
            }
            for ((entry, payload), supplied) in entries.iter().zip(&source.entries) {
                if entry != &supplied.entry || supplied.sha256 != sha256_hex(payload) {
                    return Err(invalid(
                        "range descriptor or payload does not match the archive",
                    ));
                }
                validate_ranges(&supplied.ranges, payload.len())?;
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

fn validate_ranges(ranges: &[NontextRange], size: usize) -> Result<()> {
    let mut spans = Vec::with_capacity(ranges.len());
    for range in ranges {
        let end = range
            .offset
            .checked_add(range.length)
            .filter(|&end| end <= size && range.length > 0 && !range.evidence.is_empty())
            .ok_or_else(|| invalid("range is empty or outside its source"))?;
        spans.push((range.offset, end));
    }
    spans.sort_unstable();
    if spans.windows(2).any(|pair| pair[0].1 > pair[1].0) {
        return Err(invalid("range report contains overlapping fields"));
    }
    Ok(())
}
