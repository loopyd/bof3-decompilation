use crate::publication;
use bof3_text::{
    Error, Result,
    catalog::Source,
    discovery::ScanFilters,
    search::{self, Index},
};
use log::info;
use std::{fs, path::Path};

pub fn load(path: &Path) -> Result<Index> {
    let bytes =
        fs::read(path).map_err(|error| Error::invalid(format!("{}: {error}", path.display())))?;
    search::parse(&bytes)
}

pub fn write(index: &Index, path: &Path) -> Result<()> {
    let mut bytes = serde_json::to_vec(index)?;
    bytes.push(b'\n');
    publication::cache(path, &bytes, |staged| search::parse(staged).map(drop))
}

pub fn fresh_index(
    index_path: &Path,
    root: &Path,
    sources: &[Source<'_>],
    filters: &ScanFilters<'_>,
) -> Result<(Index, bool)> {
    let existing = load(index_path).ok();
    let current = search::current_hash(&root.to_string_lossy(), sources)?;
    let filters_hash = filters.fingerprint()?;
    if let Some(index) = existing {
        if index.is_fresh(&current, &filters_hash) {
            return Ok((index, false));
        }
        let detail = search::manifest_diff(&index.inputs.manifest, &current.manifest, 3);
        info!(
            "{} is stale ({}); regenerating it",
            index_path.display(),
            if index.inputs.filters_hash != filters_hash {
                "selection policy changed".to_string()
            } else if detail.is_empty() {
                format!("content digest {} -> {}", index.inputs.hash, current.hash)
            } else {
                detail.join("; ")
            }
        );
    } else {
        info!("{} is missing; building it", index_path.display());
    }
    let rebuilt = search::build(&root.to_string_lossy(), sources, filters)?;
    write(&rebuilt, index_path)?;
    info!(
        "regenerated {}: {} instance(s) over {} archive(s)",
        index_path.display(),
        rebuilt.instance_count(),
        rebuilt.inputs.archives
    );
    Ok((rebuilt, true))
}
