use super::manifest::Snapshot;
use crate::{Error, Result, catalog};
use serde::Serialize;
use std::collections::BTreeSet;
use std::fs;
use std::io::{self, ErrorKind, Write};
#[cfg(unix)]
use std::os::unix::fs::MetadataExt;
use std::path::{Component, Path, PathBuf};
use std::process::Command;
use std::sync::Mutex;
use std::time::{SystemTime, UNIX_EPOCH};

pub fn read_member(root: &Path, member: &str, limit: u64) -> Result<Vec<u8>> {
    let relative = safe_relative(member)?;
    let path = checked_path(root, relative)?;
    crate::targets::files::read_bounded(&path, limit)
}

fn checked_path(root: &Path, relative: &Path) -> Result<PathBuf> {
    let mut path = root.to_path_buf();
    for component in relative.components() {
        path.push(component);
        let metadata = fs::symlink_metadata(&path).map_err(|error| {
            io::Error::new(error.kind(), format!("{}: {error}", path.display()))
        })?;
        if metadata.is_symlink() {
            return Err(Error::Invalid(format!(
                "{} traverses a symlink",
                path.display()
            )));
        }
        #[cfg(unix)]
        if metadata.is_file() && metadata.nlink() != 1 {
            return Err(Error::Invalid(format!("{} has hard links", path.display())));
        }
    }
    Ok(path)
}

fn safe_relative(member: &str) -> Result<&Path> {
    let path = Path::new(member);
    if member.split('/').any(|part| part.is_empty() || part == ".")
        || member.contains('\\')
        || !path
            .components()
            .all(|part| matches!(part, Component::Normal(_)))
    {
        return Err(Error::Invalid(format!("unsafe package member {member:?}")));
    }
    Ok(path)
}

pub struct Stage {
    temporary: PathBuf,
    pub(super) destination: PathBuf,
    snapshots: Mutex<BTreeSet<String>>,
}

impl Stage {
    pub fn directory(&self) -> &Path {
        &self.temporary
    }

    pub fn destination(&self) -> &Path {
        &self.destination
    }

    pub fn new(destination: &Path, input: &Path) -> Result<Self> {
        Self::with_inputs(destination, &[input])
    }

    pub fn with_inputs(destination: &Path, inputs: &[&Path]) -> Result<Self> {
        if inputs.is_empty() {
            return Err(Error::Invalid("at least one input is required".into()));
        }
        if destination.try_exists()? || fs::symlink_metadata(destination).is_ok() {
            return Err(Error::Invalid(format!(
                "destination {} already exists",
                destination.display()
            )));
        }
        let parent = destination
            .parent()
            .filter(|path| !path.as_os_str().is_empty())
            .unwrap_or(Path::new("."));
        let parent = fs::canonicalize(checked_path(Path::new(""), parent)?)?;
        let name = destination
            .file_name()
            .ok_or_else(|| Error::Invalid("destination requires a directory name".into()))?;
        if name == "." || name == ".." {
            return Err(Error::Invalid("invalid destination name".into()));
        }
        let destination = parent.join(name);
        let mut seen = BTreeSet::new();
        for input in inputs {
            let input = fs::canonicalize(checked_path(Path::new(""), input)?)?;
            if destination.starts_with(&input) || input.starts_with(&destination) {
                return Err(Error::Invalid("input/output overlap is refused".into()));
            }
            if !seen.insert(input) {
                return Err(Error::Invalid("inputs must refer to distinct paths".into()));
            }
        }
        let nonce = SystemTime::now()
            .duration_since(UNIX_EPOCH)
            .map_err(|_| Error::Invalid("invalid host clock".into()))?
            .as_nanos();
        let temporary = parent.join(format!(".bof3-textures-{}-{nonce}", std::process::id()));
        fs::create_dir(&temporary)?;
        Ok(Self {
            temporary,
            destination,
            snapshots: Mutex::default(),
        })
    }

    pub(super) fn snapshot(&self, snapshot: &Snapshot, bytes: &[u8]) -> Result<()> {
        if self
            .snapshots
            .lock()
            .map_err(|_| Error::Invalid("snapshot export failed".into()))?
            .insert(snapshot.member.clone())
        {
            self.write(&snapshot.member, bytes)?;
        }
        Ok(())
    }

    pub fn write(&self, member: &str, bytes: &[u8]) -> Result<()> {
        let relative = safe_relative(member)?;
        let mut directory = self.temporary.clone();
        if let Some(parent) = relative.parent() {
            for component in parent.components() {
                directory.push(component);
                if let Err(error) = fs::create_dir(&directory)
                    && (error.kind() != ErrorKind::AlreadyExists
                        || !fs::symlink_metadata(&directory)?.is_dir())
                {
                    return Err(error.into());
                }
            }
        }
        fs::File::create_new(self.temporary.join(relative))?.write_all(bytes)?;
        Ok(())
    }

    pub fn publish(self) -> Result<()> {
        // GNU mv uses no-replace rename for -n. Both paths share a parent/filesystem;
        // --no-copy refuses any fallback that could publish a partial tree.
        let result = Command::new("mv")
            .args(["--no-clobber", "--no-copy", "--no-target-directory", "--"])
            .arg(&self.temporary)
            .arg(&self.destination)
            .output()
            .map_err(|error| {
                io::Error::new(
                    error.kind(),
                    format!("directory publication requires GNU mv: {error}"),
                )
            })?;
        if !result.status.success() {
            return Err(Error::Io(io::Error::other(format!(
                "directory publication failed with GNU mv ({}): {}",
                result.status,
                String::from_utf8_lossy(&result.stderr).trim()
            ))));
        }
        if self.temporary.try_exists()? {
            return Err(Error::Invalid("destination already exists".into()));
        }
        Ok(())
    }

    pub fn publish_file(self, member: &str) -> Result<()> {
        let source = checked_path(&self.temporary, safe_relative(member)?)?;
        fs::hard_link(source, &self.destination)?;
        Ok(())
    }
}

impl Drop for Stage {
    fn drop(&mut self) {
        let _ = fs::remove_dir_all(&self.temporary);
    }
}

pub fn publish_json(destination: &Path, input: &Path, value: &impl Serialize) -> Result<()> {
    let stage = Stage::new(destination, input)?;
    stage.write("document.json", &bounded_json(value)?)?;
    stage.publish_file("document.json")
}

pub(super) fn bounded_json(value: &impl Serialize) -> Result<Vec<u8>> {
    let bytes = serde_json::to_vec(value)?;
    if bytes.len() as u64 > catalog::MAX_INDEX_BYTES {
        return Err(Error::Invalid(
            "serialized document exceeds catalog size limit".into(),
        ));
    }
    Ok(bytes)
}
