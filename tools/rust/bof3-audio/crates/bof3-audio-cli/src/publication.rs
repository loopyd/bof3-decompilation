use crate::{Result, inputs};
use bof3_audio::interchange::{Delivery, Member};
use serde::Serialize;
#[cfg(unix)]
use std::os::unix::fs::MetadataExt;
use std::{
    fs::{self, OpenOptions},
    io::Write,
    path::{Path, PathBuf},
    sync::atomic::{AtomicU64, Ordering},
};

pub(crate) fn write_new(path: &Path, bytes: &[u8]) -> Result<()> {
    let mut file = OpenOptions::new().write(true).create_new(true).open(path)?;
    file.write_all(bytes)?;
    file.sync_all()?;
    drop(file);
    if inputs::read(path)? != bytes {
        return Err(format!("written file failed verification: {}", path.display()).into());
    }
    Ok(())
}

pub(crate) fn require_absent(path: &Path) -> Result<()> {
    match fs::symlink_metadata(path) {
        Ok(_) => Err(format!("output already exists: {}", path.display()).into()),
        Err(error) if error.kind() == std::io::ErrorKind::NotFound => Ok(()),
        Err(error) => Err(error.into()),
    }
}

pub(crate) fn publish<T: Serialize>(
    output: &Path,
    mut delivery: Delivery<T>,
    report_name: Option<&str>,
) -> Result<T> {
    let transaction = Publication::new(output)?;
    if let Some(name) = report_name {
        let member = delivery
            .files
            .iter_mut()
            .find(|file| file.name == name)
            .ok_or_else(|| format!("missing output report {name:?}"))?;
        member.bytes = serde_json::to_vec_pretty(&delivery.report)?;
    }
    for Member { name, bytes } in delivery.files {
        if name.contains(['\\', ':'])
            || name
                .split('/')
                .any(|component| matches!(component, "" | "." | ".."))
        {
            return Err(format!("invalid output member {name:?}").into());
        }
        let path = transaction.staging.join(name);
        let parent = path.parent().ok_or("output member needs a directory")?;
        fs::create_dir_all(parent)?;
        inputs::check_directory(parent)?;
        write_new(&path, &bytes)?;
    }
    transaction.publish()?;
    Ok(delivery.report)
}

pub(crate) struct Publication {
    pub(crate) staging: PathBuf,
    output: PathBuf,
    committed: bool,
    #[cfg(unix)]
    identity: (u64, u64),
}

impl Publication {
    pub(crate) fn new(output: &Path) -> Result<Self> {
        let name = output.file_name().ok_or("output needs a directory name")?;
        let parent = output
            .parent()
            .filter(|p| !p.as_os_str().is_empty())
            .unwrap_or(Path::new("."));
        require_absent(output)?;
        inputs::check_directory(parent)
            .map_err(|error| format!("output parent directory {}: {error}", parent.display()))?;
        static NEXT: AtomicU64 = AtomicU64::new(0);
        for _ in 0..100 {
            let staging = parent.join(format!(
                ".bof3-extract-{}-{}",
                std::process::id(),
                NEXT.fetch_add(1, Ordering::Relaxed)
            ));
            match fs::create_dir(&staging) {
                Ok(()) => {
                    #[cfg(unix)]
                    let metadata = fs::symlink_metadata(&staging)?;
                    return Ok(Self {
                        #[cfg(unix)]
                        identity: (metadata.dev(), metadata.ino()),
                        staging,
                        committed: false,
                        output: parent.join(name),
                    });
                }
                Err(e) if e.kind() == std::io::ErrorKind::AlreadyExists => continue,
                Err(e) => return Err(e.into()),
            }
        }
        Err("unable to reserve extraction staging directory".into())
    }

    fn verify_stage(&self) -> Result<()> {
        inputs::check_directory(&self.staging)?;
        #[cfg(unix)]
        {
            let metadata = fs::symlink_metadata(&self.staging)?;
            if self.identity != (metadata.dev(), metadata.ino()) {
                return Err("publication staging directory was replaced".into());
            }
        }
        Ok(())
    }

    pub(crate) fn publish(mut self) -> Result<()> {
        self.verify_stage()?;
        require_absent(&self.output)?;
        fs::rename(&self.staging, &self.output)?;
        self.committed = true;
        Ok(())
    }
}

impl Drop for Publication {
    fn drop(&mut self) {
        if !self.committed && self.verify_stage().is_ok() {
            let _ = fs::remove_dir_all(&self.staging);
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn late_member_failure_removes_the_partial_stage() {
        let parent = std::env::temp_dir().join(format!("bof3-late-member-{}", std::process::id()));
        fs::create_dir(&parent).unwrap();
        let target = parent.join("payload");
        let files = ["first", "first/nested"]
            .into_iter()
            .map(|name| Member {
                name: name.into(),
                bytes: vec![1, 2],
            })
            .collect();
        assert!(publish(&target, Delivery { report: (), files }, None).is_err());
        assert!(fs::read_dir(&parent).unwrap().next().is_none());
        fs::remove_dir(parent).unwrap();
    }

    #[cfg(unix)]
    #[test]
    fn replaced_stage_is_neither_published_nor_deleted() {
        let parent = std::env::temp_dir().join(format!("bof3-replaced-{}", std::process::id()));
        fs::create_dir(&parent).unwrap();
        let target = parent.join("payload");
        let transaction = Publication::new(&target).unwrap();
        let stage = transaction.staging.clone();
        let prior = parent.join("prior");
        fs::rename(&stage, &prior).unwrap();
        fs::create_dir(&stage).unwrap();
        write_new(&stage.join("sentinel"), b"other data").unwrap();
        assert!(
            transaction
                .publish()
                .unwrap_err()
                .to_string()
                .contains("replaced")
        );
        assert!(!target.exists());
        assert_eq!(fs::read(stage.join("sentinel")).unwrap(), b"other data");
        fs::remove_file(stage.join("sentinel")).unwrap();
        fs::remove_dir(stage).unwrap();
        fs::remove_dir(prior).unwrap();
        fs::remove_dir(parent).unwrap();
    }

    #[test]
    fn publication_conflict_preserves_destination_and_removes_owned_stage() {
        let parent = std::env::temp_dir();
        let target = parent.join(format!("bof3-publish-test-{}", std::process::id()));
        let transaction = Publication::new(&target).unwrap();
        let stage = transaction.staging.clone();
        write_new(&stage.join("data"), b"verified payload").unwrap();
        fs::create_dir(&target).unwrap();
        write_new(&target.join("sentinel"), b"existing user data").unwrap();
        assert!(
            transaction
                .publish()
                .unwrap_err()
                .to_string()
                .contains("already exists")
        );
        assert_eq!(
            fs::read(target.join("sentinel")).unwrap(),
            b"existing user data"
        );
        assert!(!stage.exists());
        fs::remove_file(target.join("sentinel")).unwrap();
        fs::remove_dir(target).unwrap();
    }
}
