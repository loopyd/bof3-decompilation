use bof3_text::catalog::Source;
use bof3_text::{Error, Result};
use std::fs;
use std::path::{Path, PathBuf};
/// Enumerate regular inputs without following symlinks or silently skipping unreadable data.
pub fn files_under(root: &Path) -> Result<Vec<PathBuf>> {
    if !fs::symlink_metadata(root)?.is_dir() {
        return Err(Error::invalid("corpus root must be a directory".into()));
    }
    let mut files = Vec::new();
    let mut pending = vec![root.to_path_buf()];
    while let Some(directory) = pending.pop() {
        for entry in fs::read_dir(&directory)? {
            let entry = entry?;
            let kind = entry.file_type()?;
            if kind.is_dir() {
                pending.push(entry.path());
            } else if kind.is_file() {
                files.push(entry.path());
            } else {
                return Err(Error::invalid(format!(
                    "{}: symlinks and special files are not corpus inputs",
                    entry.path().display()
                )));
            }
        }
    }
    files.sort();
    Ok(files)
}

pub(crate) fn relative(root: &Path, path: &Path) -> Result<String> {
    let components: Result<Vec<_>> = path
        .strip_prefix(root)
        .map_err(|_| Error::invalid("corpus path escapes root".into()))?
        .components()
        .map(|component| {
            component.as_os_str().to_str().ok_or_else(|| {
                Error::invalid(format!("{}: corpus paths must be UTF-8", path.display()))
            })
        })
        .collect();
    Ok(components?.join("/"))
}

pub fn coverage(root: &Path, policy: &Path) -> Result<bof3_text::coverage::Report> {
    let inputs = files_under(root)?
        .into_iter()
        .map(|path| Ok((relative(root, &path)?, fs::read(&path)?)))
        .collect::<Result<Vec<_>>>()?;
    let sources = inputs
        .iter()
        .map(|(name, bytes)| Source::new(name, bytes))
        .collect::<Result<Vec<_>>>()?;
    bof3_text::coverage::report(&sources, &fs::read(policy)?)
}

use bof3_text::discovery::{KnownPayload, Vocabulary, WindowIndex};
/// Load the classified-window registry, or the empty one when the caller opted out. A missing registry
/// fails closed: an unavailable ownership source must not silently become "no barriers".
pub fn load_windows(path: &Path, opt_out: bool) -> Result<WindowIndex> {
    if opt_out {
        return Ok(WindowIndex::none());
    }
    if !path.is_file() {
        return Err(Error::invalid(format!(
            "classified-window registry {} is missing; build it with `bin/harness text windows`, or pass --no-windows to latch without the check",
            path.display()
        )));
    }
    WindowIndex::parse(&fs::read(path)?)
}

/// Load the payload inventory, or the empty one when the caller opted out. A missing inventory is an
/// error on the searching path rather than "nothing is excluded".
pub fn load_payloads(path: &Path, opt_out: bool) -> Result<KnownPayload> {
    if opt_out {
        return Ok(KnownPayload::empty());
    }
    if !path.is_file() {
        return Err(Error::invalid(format!(
            "payload inventory {} is missing; run `bin/harness text prepare` to prepare the default corpus artifacts, or provide --payloads PATH",
            path.display()
        )));
    }
    KnownPayload::parse(&fs::read(path)?)
}

/// Load the vocabulary, or the empty one when the caller opted out. A missing vocabulary would make the
/// rule attest nothing, so it fails closed instead.
pub fn load_vocabulary(path: &Path, opt_out: bool) -> Result<Vocabulary> {
    if opt_out {
        return Ok(Vocabulary::empty());
    }
    if !path.is_file() {
        return Err(Error::invalid(format!(
            "vocabulary {} is missing; run `bin/harness text prepare` to derive it from the extracted corpus, or provide --vocabulary PATH",
            path.display()
        )));
    }
    Vocabulary::parse(&fs::read(path)?)
}

pub fn is_archive(path: &Path) -> bool {
    path.extension()
        .is_some_and(|extension| extension.eq_ignore_ascii_case("EMI"))
}

pub fn archives(root: &Path) -> Result<Vec<PathBuf>> {
    Ok(files_under(root)?
        .into_iter()
        .filter(|path| is_archive(path))
        .collect())
}

pub fn indexed(path: &Path) -> Result<bool> {
    use std::io::Read;
    if is_archive(path) {
        return Ok(true);
    }
    let mut header = Vec::with_capacity(8);
    fs::File::open(path)?.take(8).read_to_end(&mut header)?;
    Ok(Source::new("header", &header)?.is_executable())
}

pub struct Corpus {
    inputs: Vec<(String, Vec<u8>)>,
}

impl Corpus {
    pub fn load(root: &Path) -> Result<Self> {
        let mut inputs = Vec::new();
        for path in files_under(root)? {
            if indexed(&path)? {
                inputs.push((relative(root, &path)?, fs::read(path)?));
            }
        }
        Ok(Self { inputs })
    }

    pub fn sources(&self) -> Result<Vec<Source<'_>>> {
        self.inputs
            .iter()
            .map(|(name, bytes)| Source::new(name, bytes))
            .collect()
    }
}
