use crate::{Error, Result, digest::sha256_hex};
use serde::{Deserialize, Serialize};
pub const RELEASE: &str = "SLUS_004.22";
pub const QUALIFICATION: &str = include_str!("../../../../../../../config/original-us-disc.json");
pub const MAX_FILE_BYTES: u64 = 128 * 1024 * 1024;

#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct SourceFile {
    pub path: String,
    pub size: u64,
    pub sha256: String,
    pub emi_entries: Option<usize>,
}

#[derive(Deserialize)]
pub struct Qualification {
    pub release: String,
    pub files: Vec<SourceFile>,
}

pub fn qualification() -> Result<Qualification> {
    Ok(serde_json::from_str(QUALIFICATION)?)
}

#[derive(Clone, Copy, Debug)]
pub struct Source<'a> {
    pub name: &'a str,
    pub bytes: &'a [u8],
}

impl SourceFile {
    pub(crate) fn check(&self, bytes: &[u8]) -> Result<()> {
        if self.size > MAX_FILE_BYTES
            || self.size != bytes.len() as u64
            || self.sha256 != sha256_hex(bytes)
        {
            return Err(Error::UnsupportedRelease(format!(
                "{} differs from the qualified original US source",
                self.path
            )));
        }
        Ok(())
    }
}

impl Source<'_> {
    pub fn qualify(self) -> Result<SourceFile> {
        let file = qualification()?
            .files
            .into_iter()
            .find(|file| file.path == self.name)
            .ok_or_else(|| Error::UnsupportedRelease(format!("unknown US source {}", self.name)))?;
        file.check(self.bytes)?;
        Ok(file)
    }
}
