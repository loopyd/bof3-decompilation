use super::{
    Changes, Inputs, MAX_IMAGE_BYTES, Request, Resolved, Source,
    companion::{self, Opened},
    plan::Plan,
};
use crate::{
    Error, Result, interchange,
    verification::targets::{Check, compare},
};

#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Export {
    pub image: Vec<u8>,
    pub companion: Vec<u8>,
    pub resolved: Resolved,
}

#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Archive {
    pub name: String,
    pub bytes: Vec<u8>,
}

impl Archive {
    pub fn as_source(&self) -> Source<'_> {
        Source {
            name: &self.name,
            bytes: &self.bytes,
        }
    }
}

/// Resolve a qualified ID or physical location and its dependencies without encoding the image.
pub fn resolve(sources: &[Source<'_>], request: &Request) -> Result<Resolved> {
    let inputs = Inputs::new(sources, request)?;
    Ok(Plan::bind(&inputs, request)?.resolved)
}

/// Encode a PNG or APNG and a companion containing complete private source files.
pub fn export(sources: &[Source<'_>], request: &Request) -> Result<Export> {
    let inputs = Inputs::new(sources, request)?;
    let plan = Plan::bind(&inputs, request)?;
    let image = plan.encode()?;
    let companion = companion::encode(&inputs, &plan.metadata()?)?;
    Ok(Export {
        image,
        companion,
        resolved: plan.resolved,
    })
}

fn import<T>(
    image: &[u8],
    companion: &[u8],
    apply: impl FnOnce(&Inputs<'_>, &Resolved, Changes<'_>) -> Result<T>,
) -> Result<T> {
    if image.is_empty() || image.len() > MAX_IMAGE_BYTES {
        return Err(Error::Invalid("empty or oversized image".into()));
    }
    let pair = Opened::read(companion)?;
    let inputs = Inputs::new(&pair.sources()?, pair.request())?;
    let plan = Plan::bind(&inputs, pair.request())?;
    pair.check(&plan.metadata()?)?;
    let changes = plan.changes(image)?;
    apply(&inputs, &plan.resolved, changes)
}

/// Reclassify the embedded originals, apply exact edits, and check every output byte.
/// An unchanged image returns every original archive in the companion, including padding.
pub fn repack(image: &[u8], companion: &[u8]) -> Result<Vec<Archive>> {
    import(image, companion, |inputs, resolved, changes| {
        let mut archives = Vec::with_capacity(resolved.sources.len());
        for (source, original) in inputs.originals() {
            let mut replacements = Vec::new();
            for edit in changes
                .replacements
                .iter()
                .filter(|e| e.resource.source == source.path)
            {
                let slot = edit.resource.entry.ok_or_else(|| {
                    Error::Invalid("image edit requires classified entry storage".into())
                })?;
                replacements.push((slot, edit.payload.as_slice()));
            }
            let bytes = interchange::rebuild(source, original.to_vec(), &replacements, None)?;
            interchange::validation::validate_baseline(&inputs.index, source, original, &bytes)?;
            archives.push(Archive {
                name: source.path.clone(),
                bytes,
            });
        }
        let actual = archives.iter().map(Archive::as_source).collect::<Vec<_>>();
        compare(inputs, resolved, changes, &actual)?;
        Ok(archives)
    })
}

/// Check a caller's complete named file set against the original sources and image intent.
/// This report covers one selection. The first byte mismatch identifies the source and offset.
pub fn verify(image: &[u8], companion: &[u8], archives: &[Source<'_>]) -> Result<Check> {
    import(image, companion, |inputs, resolved, changes| {
        compare(inputs, resolved, changes, archives)
    })
}
