use crate::Result;
use bof3_audio::{catalog::SourceInput, interchange::Member};
use std::{
    fs,
    path::{Path, PathBuf},
};

pub(crate) fn check_directory(path: &Path) -> Result<()> {
    for part in path.ancestors().filter(|part| !part.as_os_str().is_empty()) {
        let metadata = fs::symlink_metadata(part)?;
        if metadata.is_symlink() {
            return Err(format!("refusing symlink directory: {}", part.display()).into());
        }
        if !metadata.is_dir() {
            return Err(format!("expected directory: {}", part.display()).into());
        }
    }
    Ok(())
}

pub(crate) fn read(path: &Path) -> Result<Vec<u8>> {
    read_bounded(path, u64::MAX)
}

pub(crate) fn read_bounded(path: &Path, maximum: u64) -> Result<Vec<u8>> {
    if let Some(parent) = path.parent() {
        check_directory(parent)?;
    }
    let metadata = fs::symlink_metadata(path).map_err(|e| format!("{}: {e}", path.display()))?;
    if !metadata.is_file() {
        return Err(format!(
            "expected regular file, refusing symlinks: {}",
            path.display()
        )
        .into());
    }
    #[cfg(unix)]
    {
        use std::os::unix::fs::MetadataExt;
        if metadata.nlink() != 1 {
            return Err(format!("refusing hardlinked file: {}", path.display()).into());
        }
    }
    if metadata.len() > maximum {
        return Err(format!("{} exceeds the {maximum}-byte limit", path.display()).into());
    }
    use std::io::Read;
    let mut bytes = Vec::new();
    bytes.try_reserve_exact(usize::try_from(metadata.len())?)?;
    fs::File::open(path)?
        .take(maximum.saturating_add(1))
        .read_to_end(&mut bytes)?;
    if metadata.len() != bytes.len() as u64 {
        return Err(format!("{} changed size during read", path.display()).into());
    }
    Ok(bytes)
}

pub(crate) fn name(path: &Path) -> Result<&str> {
    path.to_str()
        .ok_or_else(|| "media identity path must be UTF-8".into())
}

pub(crate) fn sources(members: &[Member]) -> Vec<SourceInput<'_>> {
    members.iter().map(Member::input).collect()
}

pub(crate) fn media(root: Option<&Path>, archives: &[PathBuf]) -> Result<Vec<Member>> {
    match (root, archives.is_empty()) {
        (Some(root), true) => {
            check_directory(root)?;
            tree(root, |path| {
                path.extension()
                    .and_then(|ext| ext.to_str())
                    .is_some_and(|ext| {
                        ["emi", "str", "xa"]
                            .iter()
                            .any(|known| ext.eq_ignore_ascii_case(known))
                    })
            })
        }
        (None, false) => archives
            .iter()
            .map(|path| {
                let bytes = read(path)?;
                let name = name(&path.canonicalize()?)?.to_owned();
                Ok(Member { name, bytes })
            })
            .collect(),
        _ => Err("provide either --disc-root or one or more --archive paths".into()),
    }
}

pub(crate) fn extraction(root: &Path) -> Result<Vec<Member>> {
    check_directory(root)?;
    tree(root, |_| true)
}

fn tree(root: &Path, include: impl Fn(&Path) -> bool) -> Result<Vec<Member>> {
    let mut folders = vec![root.to_path_buf()];
    let mut files = Vec::new();
    while let Some(folder) = folders.pop() {
        for item in fs::read_dir(folder)? {
            let item = item?;
            let kind = item.file_type()?;
            let path = item.path();
            if kind.is_dir() {
                folders.push(path);
            } else if !kind.is_file() {
                return Err(
                    format!("refusing symlinks and special files: {}", path.display()).into(),
                );
            } else if include(&path) {
                let name = name(path.strip_prefix(root)?)?.replace(std::path::MAIN_SEPARATOR, "/");
                files.push(Member {
                    name,
                    bytes: read(&path)?,
                });
            }
        }
    }
    files.sort_unstable_by(|a, b| a.name.cmp(&b.name));
    Ok(files)
}
