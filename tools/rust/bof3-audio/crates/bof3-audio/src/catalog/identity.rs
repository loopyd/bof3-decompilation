use std::{collections::BTreeSet, sync::OnceLock};

use serde::Deserialize;

use super::Source;
use crate::{AudioError, AudioErrorKind, AudioResult};

type Originals = BTreeSet<(&'static str, usize)>;

#[derive(Deserialize)]
struct Disc<'a> {
    release: &'a str,
    #[serde(borrow)]
    files: Vec<File<'a>>,
}

#[derive(Deserialize)]
struct File<'a> {
    size: usize,
    sha256: &'a str,
    emi_entries: Option<usize>,
}

fn originals() -> AudioResult<&'static Originals> {
    static TABLE: OnceLock<Result<Originals, String>> = OnceLock::new();
    TABLE
        .get_or_init(|| {
            let disc: Disc<'static> = serde_json::from_str(include_str!(
                "../../../../../../../config/original-us-disc.json"
            ))
            .map_err(|error| error.to_string())?;
            if disc.release != "SLUS_004.22" {
                return Err("unexpected audio qualification release".into());
            }
            Ok(disc
                .files
                .into_iter()
                .filter(|f| f.emi_entries.is_some())
                .map(|f| (f.sha256, f.size))
                .collect())
        })
        .as_ref()
        .map_err(|error| AudioError::new(AudioErrorKind::Integrity, error))
}

pub(super) fn original(source: &Source) -> AudioResult<bool> {
    let Some(digest) = source.sha256.as_deref() else {
        return Ok(false);
    };
    Ok(originals()?.contains(&(digest, source.bytes)))
}
