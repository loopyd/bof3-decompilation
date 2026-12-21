use serde::{Deserialize, Serialize};

use super::{
    MAX_COMPANION_BYTES, MAX_SOURCES, Request, Resolved, Source, SourceFile, selection::Inputs,
};
use crate::{Error, Result, catalog, interchange::animated::AnimationMetadata};

const SIGNATURE: &[u8; 8] = b"BOF3TEX\0";
const VERSION: u32 = 1;
const MAX_METADATA: usize = 8 * 1024 * 1024;
const PREFIX: usize = 16;

#[derive(Serialize)]
struct Description<'a> {
    resolved: &'a Resolved,
    animation: Option<&'a AnimationMetadata>,
}

#[derive(Deserialize)]
struct Header {
    resolved: Binding,
}

#[derive(Deserialize)]
struct Binding {
    request: Request,
    sources: Vec<SourceFile>,
    interpretation_sha256: String,
}

pub(super) struct Opened<'a> {
    binding: Binding,
    metadata: &'a [u8],
    payload: &'a [u8],
}

pub(super) fn metadata(
    target: &Resolved,
    animation: Option<&AnimationMetadata>,
) -> Result<Vec<u8>> {
    let json = serde_json::to_vec(&Description {
        resolved: target,
        animation,
    })?;
    if json.len() > MAX_METADATA {
        return Err(Error::Invalid(
            "target metadata exceeds the companion limit".into(),
        ));
    }
    Ok(json)
}

pub(super) fn encode(inputs: &Inputs<'_>, description: &[u8]) -> Result<Vec<u8>> {
    let size = inputs
        .originals()
        .try_fold(PREFIX + description.len(), |n, (_, bytes)| {
            n.checked_add(bytes.len())
        })
        .filter(|&n| n <= MAX_COMPANION_BYTES)
        .ok_or_else(|| Error::Invalid("companion size exceeds the export limit".into()))?;
    let mut data = Vec::with_capacity(size);
    data.extend_from_slice(SIGNATURE);
    data.extend_from_slice(&VERSION.to_le_bytes());
    data.extend_from_slice(&(description.len() as u32).to_le_bytes());
    data.extend_from_slice(description);
    for (_, bytes) in inputs.originals() {
        data.extend_from_slice(bytes);
    }
    Ok(data)
}

impl<'a> Opened<'a> {
    pub fn read(data: &'a [u8]) -> Result<Self> {
        let invalid = || Error::Invalid("invalid or truncated .bof3tex companion".into());
        if data.len() > MAX_COMPANION_BYTES || !data.starts_with(SIGNATURE) {
            return Err(invalid());
        }
        let fields = data.get(8..PREFIX).ok_or_else(invalid)?.as_chunks::<4>().0;
        if u32::from_le_bytes(fields[0]) != VERSION {
            return Err(Error::Invalid(
                "unsupported .bof3tex version. Export the target again".into(),
            ));
        }
        let length = u32::from_le_bytes(fields[1]) as usize;
        if length > MAX_METADATA {
            return Err(invalid());
        }
        let (metadata, payload) = data[PREFIX..]
            .split_at_checked(length)
            .ok_or_else(invalid)?;
        let binding = serde_json::from_slice::<Header>(metadata)?.resolved;
        if binding.interpretation_sha256 != catalog::interpretation_hash() {
            return Err(Error::StaleIndex(
                "companion interpretation changed. Export again from the original sources".into(),
            ));
        }
        if !(1..=MAX_SOURCES).contains(&binding.sources.len()) {
            return Err(invalid());
        }
        Ok(Self {
            binding,
            metadata,
            payload,
        })
    }

    pub fn request(&self) -> &Request {
        &self.binding.request
    }

    pub fn sources(&self) -> Result<Vec<Source<'_>>> {
        let names = self.request().source_names()?;
        if !names
            .into_iter()
            .eq(self.binding.sources.iter().map(|file| file.path.as_str()))
        {
            return Err(Error::Invalid(
                "duplicate, missing or out-of-order companion source".into(),
            ));
        }
        let mut payload = self.payload;
        let mut sources = Vec::new();
        for file in &self.binding.sources {
            let invalid = || Error::Invalid(format!("invalid companion bounds for {}", file.path));
            let size = usize::try_from(file.size).map_err(|_| invalid())?;
            let (bytes, rest) = payload.split_at_checked(size).ok_or_else(invalid)?;
            file.check(bytes)?;
            sources.push(Source {
                name: &file.path,
                bytes,
            });
            payload = rest;
        }
        if !payload.is_empty() {
            return Err(Error::Invalid("extra bytes after companion sources".into()));
        }
        Ok(sources)
    }

    pub fn check(&self, expected: &[u8]) -> Result<()> {
        if self.metadata != expected {
            return Err(Error::Invalid(
                "companion bindings, extents or layout differ from the original classification"
                    .into(),
            ));
        }
        Ok(())
    }
}
