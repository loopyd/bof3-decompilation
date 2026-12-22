use std::fs::{self, File, Metadata};
use std::hash::{BuildHasher, RandomState};
use std::io::{ErrorKind, Write};
use std::path::{Component, Path, PathBuf};

use bof3_text::{Error, Result};

fn parent(path: &Path) -> &Path {
    path.parent()
        .filter(|dir| !dir.as_os_str().is_empty())
        .unwrap_or(Path::new("."))
}

fn prepare_parent(destination: &Path) -> Result<()> {
    if destination.file_name().is_none() {
        return Err(Error::invalid(
            "output must name a new file or directory".into(),
        ));
    }
    let mut current = PathBuf::new();
    for component in parent(destination).components() {
        current.push(component);
        match current.symlink_metadata() {
            Ok(metadata) if metadata.is_dir() => {}
            Ok(_) => {
                return Err(Error::invalid(format!(
                    "{}: output parent must be a directory without symlinks",
                    current.display()
                )));
            }
            Err(error) if error.kind() == ErrorKind::NotFound => fs::create_dir(&current)?,
            Err(error) => return Err(error.into()),
        }
    }
    Ok(())
}

fn existing(path: &Path) -> Result<Option<Metadata>> {
    match fs::symlink_metadata(path) {
        Ok(meta) => Ok(Some(meta)),
        Err(error) if error.kind() == ErrorKind::NotFound => Ok(None),
        Err(error) => Err(error.into()),
    }
}

fn require_new(path: &Path) -> Result<()> {
    if existing(path)?.is_some() {
        return Err(Error::invalid(format!(
            "refusing to overwrite existing output: {} (choose a new path)",
            path.display()
        )));
    }
    Ok(())
}

#[cfg(unix)]
fn same_file(a: &Metadata, b: &Metadata) -> bool {
    use std::os::unix::fs::MetadataExt;
    a.dev() == b.dev() && a.ino() == b.ino()
}

#[cfg(not(unix))]
fn same_file(a: &Metadata, b: &Metadata) -> bool {
    a.file_type() == b.file_type() && a.created().is_ok_and(|time| b.created().ok() == Some(time))
}

#[cfg(unix)]
fn single_file(metadata: &Metadata) -> bool {
    use std::os::unix::fs::MetadataExt;
    metadata.is_file() && metadata.nlink() == 1
}

#[cfg(not(unix))]
fn single_file(metadata: &Metadata) -> bool {
    metadata.is_file()
}

fn sibling(destination: &Path) -> PathBuf {
    let nonce = RandomState::new().hash_one(destination);
    parent(destination).join(format!(".bof3-text-{}-{nonce:016x}", std::process::id()))
}

#[derive(Default)]
struct Stage {
    created: Vec<(PathBuf, Metadata)>,
}

impl Drop for Stage {
    fn drop(&mut self) {
        for (path, owned) in self.created.iter().rev() {
            if path
                .symlink_metadata()
                .is_ok_and(|now| same_file(owned, &now))
            {
                if owned.is_dir() {
                    let _ = fs::remove_dir(path);
                } else {
                    let _ = fs::remove_file(path);
                }
            }
        }
    }
}

impl Stage {
    fn directory(&mut self, path: &Path) -> Result<()> {
        fs::create_dir(path)?;
        self.created
            .push((path.to_owned(), path.symlink_metadata()?));
        Ok(())
    }

    fn file(
        &mut self,
        path: &Path,
        bytes: &[u8],
        check: impl FnOnce(&[u8]) -> Result<()>,
    ) -> Result<()> {
        let mut file = File::create_new(path)?;
        let metadata = file.metadata()?;
        self.created.push((path.to_owned(), metadata));
        file.write_all(bytes)?;
        file.sync_all()?;
        let original = file.metadata()?;
        let current = path.symlink_metadata()?;
        if !same_file(&original, &current) || !single_file(&current) {
            return Err(Error::invalid(
                "staged output was replaced or linked".into(),
            ));
        }
        let staged = fs::read(path)?;
        if staged != bytes {
            return Err(Error::invalid(format!(
                "{}: staged bytes changed",
                path.display()
            )));
        }
        check(&staged)
    }

    fn check(&self) -> Result<()> {
        for (path, owned) in &self.created {
            let metadata = path.symlink_metadata()?;
            if !same_file(owned, &metadata) || !(metadata.is_dir() || single_file(&metadata)) {
                return Err(Error::invalid(format!(
                    "{}: staged output was replaced or linked",
                    path.display()
                )));
            }
        }
        Ok(())
    }
}

pub fn file(
    destination: &Path,
    bytes: &[u8],
    check: impl FnOnce(&[u8]) -> Result<()>,
) -> Result<()> {
    prepare_parent(destination)?;
    require_new(destination)?;
    let path = sibling(destination);
    let mut stage = Stage::default();
    stage.file(&path, bytes, check)?;
    stage.check()?;
    fs::hard_link(&path, destination)?;
    Ok(())
}

pub fn cache(
    destination: &Path,
    bytes: &[u8],
    check: impl FnOnce(&[u8]) -> Result<()>,
) -> Result<()> {
    prepare_parent(destination)?;
    let Some(previous) = existing(destination)? else {
        return file(destination, bytes, check);
    };
    if !single_file(&previous) {
        return Err(Error::invalid(format!(
            "{}: refusing to replace a link or non-file",
            destination.display()
        )));
    }
    #[derive(serde::Deserialize)]
    struct Header {
        schema: String,
    }
    let requested: Header = serde_json::from_slice(bytes)?;
    let existing: Header = serde_json::from_reader(File::open(destination)?).map_err(|_| {
        Error::invalid(format!(
            "{}: existing output is not a recognized cache",
            destination.display()
        ))
    })?;
    if requested.schema.rsplit_once("/v").map(|(family, _)| family)
        != existing.schema.rsplit_once("/v").map(|(family, _)| family)
    {
        return Err(Error::invalid(format!(
            "{}: refusing to replace a different artifact",
            destination.display()
        )));
    }
    let path = sibling(destination);
    let mut stage = Stage::default();
    stage.file(&path, bytes, check)?;
    stage.check()?;
    let current = destination.symlink_metadata()?;
    if !single_file(&current) || !same_file(&previous, &current) {
        return Err(Error::invalid(
            "existing cache changed while staging".into(),
        ));
    }
    fs::rename(&path, destination)?;
    stage.created.clear();
    Ok(())
}

pub struct Directory<'a> {
    destination: &'a Path,
    root: PathBuf,
    stage: Stage,
}

impl<'a> Directory<'a> {
    pub fn new(destination: &'a Path) -> Result<Self> {
        prepare_parent(destination)?;
        require_new(destination)?;
        let root = sibling(destination);
        let mut stage = Stage::default();
        stage.directory(&root)?;
        Ok(Self {
            destination,
            root,
            stage,
        })
    }

    pub fn member(
        &mut self,
        relative: &Path,
        bytes: &[u8],
        check: impl FnOnce(&[u8]) -> Result<()>,
    ) -> Result<()> {
        if relative
            .components()
            .any(|part| !matches!(part, Component::Normal(_)))
            || relative.file_name().is_none()
        {
            return Err(Error::invalid("invalid output member name".into()));
        }
        let mut path = self.root.clone();
        for component in relative.parent().into_iter().flat_map(Path::components) {
            path.push(component);
            match existing(&path)? {
                None => self.stage.directory(&path)?,
                Some(meta)
                    if meta.is_dir()
                        && self
                            .stage
                            .created
                            .iter()
                            .any(|(dir, owned)| dir == &path && same_file(&meta, owned)) => {}
                _ => {
                    return Err(Error::invalid(format!(
                        "{}: unexpected staging member",
                        path.display()
                    )));
                }
            }
        }
        self.stage.file(&self.root.join(relative), bytes, check)
    }

    pub fn publish(mut self) -> Result<()> {
        self.stage.check()?;
        let mut count = 1;
        for (path, metadata) in &self.stage.created {
            if metadata.is_dir() {
                for member in fs::read_dir(path)? {
                    member?;
                    count += 1;
                }
            }
        }
        if count != self.stage.created.len() {
            return Err(Error::invalid("unowned staging member".into()));
        }
        require_new(self.destination)?;
        fs::rename(&self.root, self.destination)?;
        self.stage.created.clear();
        Ok(())
    }
}
