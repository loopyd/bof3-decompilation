use std::{
    collections::BTreeSet,
    fs::{self, File, Metadata},
    hash::{BuildHasher, RandomState},
    io::{Error, ErrorKind, Read, Result, Write},
    path::{Path, PathBuf},
    process::Command,
    time::{Duration, UNIX_EPOCH},
};

#[cfg(unix)]
use std::os::unix::fs::MetadataExt;

const TOOL: &str = env!("CARGO_BIN_NAME");
const ZIP_EPOCH: Duration = Duration::from_secs(315_532_800);
const MAX_SOURCE_BYTES: u64 = 16 * 1024 * 1024;
const COMMON: &[&str] = &[
    "config/original-us-disc.json",
    "tools/rust/media_package.rs",
    "tools/rust/media_package_tests.rs",
    "tools/rust/emi-ex/README.md",
    "tools/rust/emi-ex/Cargo.toml",
    "tools/rust/emi-ex/Cargo.lock",
    "tools/rust/emi-ex/src/lib.rs",
    "tools/rust/emi-ex/src/main.rs",
    "tools/rust/emi-ex/src/image.rs",
];

pub(crate) struct Workspace {
    pub(crate) name: &'static str,
    pub(crate) required: &'static [&'static str],
    pub(crate) external: &'static [&'static str],
    pub(crate) audit_dirs: &'static [&'static str],
}

pub(crate) fn package(
    root: Option<&Path>,
    output: &Path,
    workspaces: &[Workspace],
) -> Result<usize> {
    let root = root
        .or_else(|| Path::new(env!("CARGO_MANIFEST_DIR")).ancestors().nth(5))
        .ok_or_else(|| Error::other("specify the repository with --source-root"))?;
    directory(root, false)?;
    let root = root.canonicalize()?;
    let mut sources: BTreeSet<PathBuf> = COMMON.iter().map(PathBuf::from).collect();
    for dir in ["src", "tests"] {
        scan(
            &root,
            &Path::new("tools/rust/emi-ex").join(dir),
            Some(&mut sources),
        )?;
    }
    for workspace in workspaces {
        workspace.collect(&root, &mut sources)?;
    }
    for source in &sources {
        checked_file(&root.join(source))?;
    }
    let stage = Stage::new(&root, output)?;
    let mut files = Vec::with_capacity(sources.len());
    for source in sources {
        let member = Path::new(TOOL).join(&source);
        let path = stage.path.join(&member);
        directory(
            path.parent()
                .ok_or_else(|| Error::other("invalid member"))?,
            true,
        )?;
        let mut file = File::create_new(&path)?;
        file.write_all(&read_source(&root.join(source))?)?;
        file.set_modified(UNIX_EPOCH + ZIP_EPOCH)?;
        files.push(member);
    }
    stage.archive(&files)?;
    stage.publish(output)?;
    Ok(files.len())
}

impl Workspace {
    fn collect(&self, root: &Path, sources: &mut BTreeSet<PathBuf>) -> Result<()> {
        let base = Path::new("tools/rust").join(self.name);
        sources.extend(self.external.iter().map(PathBuf::from));
        for name in [
            "Cargo.lock",
            "Cargo.toml",
            "README.md",
            "LICENSE",
            "rust-toolchain.toml",
        ]
        .iter()
        .chain(self.required)
        {
            sources.insert(base.join(name));
        }
        for suffix in ["", "-cli", "-capi"] {
            let member = base.join("crates").join(format!("{}{suffix}", self.name));
            sources.insert(member.join("Cargo.toml"));
            sources.insert(member.join(if suffix == "-cli" {
                "src/main.rs"
            } else {
                "src/lib.rs"
            }));
            for dir in ["src", "tests", "examples"] {
                scan(root, &member.join(dir), Some(sources))?;
            }
        }
        for dir in self.audit_dirs {
            scan(root, &base.join(dir), None)?;
        }
        Ok(())
    }
}

fn scan(root: &Path, dir: &Path, mut rust: Option<&mut BTreeSet<PathBuf>>) -> Result<()> {
    let path = root.join(dir);
    match directory(&path, false) {
        Err(error) if error.kind() == ErrorKind::NotFound => return Ok(()),
        result => result?,
    }
    for entry in fs::read_dir(path)? {
        let entry = entry?;
        let relative = dir.join(entry.file_name());
        let kind = entry.file_type()?;
        if kind.is_symlink() {
            return Err(Error::other(format!(
                "source input is a symlink: {}",
                relative.display()
            )));
        }
        let name = entry.file_name();
        let Some(name) = name.to_str() else {
            return Err(Error::other("non-UTF-8 source name"));
        };
        if name.ends_with(".py") {
            return Err(Error::other(format!(
                "Python belongs in harness integration tests: {}",
                relative.display()
            )));
        }
        let stem = name.strip_suffix(".rs").unwrap_or(name);
        if name.starts_with('.')
            || matches!(
                stem.to_ascii_lowercase().as_str(),
                "private" | "credentials" | "secrets"
            )
            || (kind.is_dir() && matches!(name, "target" | "build" | "out" | "exports" | "inputs"))
        {
            continue;
        }
        if (kind.is_dir() || name.ends_with(".rs"))
            && !stem
                .bytes()
                .all(|ch| ch.is_ascii_alphanumeric() || b"_-".contains(&ch))
        {
            return Err(Error::other(format!(
                "unsafe source name: {}",
                relative.display()
            )));
        }
        if kind.is_dir() {
            scan(root, &relative, rust.as_deref_mut())?;
        } else if let Some(sources) = rust.as_deref_mut()
            && name.ends_with(".rs")
        {
            sources.insert(relative);
        }
    }
    Ok(())
}

fn directory(path: &Path, create: bool) -> Result<()> {
    let mut current = PathBuf::new();
    for part in path.components() {
        current.push(part);
        match current.symlink_metadata() {
            Ok(meta) if meta.is_dir() => {}
            Ok(_) => {
                return Err(Error::other(format!(
                    "symlink or invalid directory: {}",
                    current.display()
                )));
            }
            Err(err) if create && err.kind() == ErrorKind::NotFound => fs::create_dir(&current)?,
            Err(err) => return Err(err),
        }
    }
    Ok(())
}

fn checked_file(path: &Path) -> Result<Metadata> {
    let parent = path
        .parent()
        .ok_or_else(|| Error::other("missing file name"))?;
    let metadata = directory(parent, false)
        .and_then(|()| path.symlink_metadata())
        .map_err(|err| {
            Error::new(
                err.kind(),
                format!("missing or inaccessible input {}: {err}", path.display()),
            )
        })?;
    if !metadata.is_file() || metadata.len() > MAX_SOURCE_BYTES {
        return Err(Error::other(format!(
            "symlink, non-file or oversized input: {}",
            path.display()
        )));
    }
    #[cfg(unix)]
    if metadata.nlink() != 1 {
        return Err(Error::other(format!(
            "source input has a hard link: {}",
            path.display()
        )));
    }
    Ok(metadata)
}

fn read_source(path: &Path) -> Result<Vec<u8>> {
    let metadata = checked_file(path)?;
    let file = File::open(path)?;
    if !same_file(&metadata, &file.metadata()?) {
        return Err(Error::other(format!(
            "input was replaced: {}",
            path.display()
        )));
    }
    let mut bytes = Vec::with_capacity(usize::try_from(metadata.len()).map_err(Error::other)?);
    file.take(MAX_SOURCE_BYTES + 1).read_to_end(&mut bytes)?;
    if !same_file(&metadata, &checked_file(path)?) || bytes.len() as u64 != metadata.len() {
        return Err(Error::other(format!(
            "source changed while packaging: {}",
            path.display()
        )));
    }
    Ok(bytes)
}

fn same_file(a: &Metadata, b: &Metadata) -> bool {
    #[cfg(unix)]
    {
        a.dev() == b.dev() && a.ino() == b.ino()
    }
    #[cfg(not(unix))]
    {
        a.file_type() == b.file_type() && a.created().is_ok_and(|t| b.created().ok() == Some(t))
    }
}

struct Stage {
    path: PathBuf,
    identity: Metadata,
}

impl Stage {
    fn new(root: &Path, output: &Path) -> Result<Self> {
        if output.file_name().is_none() || output.to_str().is_none() {
            return Err(Error::other("output must be a new UTF-8 file name"));
        }
        match output.symlink_metadata() {
            Err(err) if err.kind() == ErrorKind::NotFound => {}
            Err(err) => return Err(err),
            Ok(_) => {
                return Err(Error::new(
                    ErrorKind::AlreadyExists,
                    format!("destination {} already exists", output.display()),
                ));
            }
        }
        let parent = output
            .parent()
            .filter(|dir| !dir.as_os_str().is_empty())
            .unwrap_or(Path::new("."));
        directory(parent, false)?;
        let parent = parent.canonicalize()?;
        if parent.starts_with(root.join("tools/rust")) || parent.starts_with(root.join("config")) {
            return Err(Error::other(
                "source package destination overlaps an input directory",
            ));
        }
        let nonce = RandomState::new().hash_one(output);
        let path = parent.join(format!(".{TOOL}-{nonce:016x}"));
        fs::create_dir(&path)?;
        let identity = path.symlink_metadata()?;
        Ok(Self { path, identity })
    }

    fn run(&self, cmd: &mut Command) -> Result<Vec<u8>> {
        let name = cmd.get_program().to_string_lossy().into_owned();
        let output = cmd
            .current_dir(&self.path)
            .env("TZ", "UTC0")
            .env_remove("ZIP")
            .env_remove("ZIPOPT")
            .env_remove("UNZIP")
            .env_remove("UNZIPOPT")
            .env_remove("ZIPINFO")
            .env_remove("ZIPINFOOPT")
            .output()
            .map_err(|err| {
                Error::new(
                    err.kind(),
                    format!("source packaging requires {name}: {err}"),
                )
            })?;
        if !output.status.success() {
            return Err(Error::other(format!(
                "source packaging failed with {name} ({}): {}",
                output.status,
                String::from_utf8_lossy(&output.stderr).trim()
            )));
        }
        Ok(output.stdout)
    }

    fn archive(&self, files: &[PathBuf]) -> Result<()> {
        self.run(Command::new("zip").args(["-Xq", "source.zip"]).args(files))?;
        let listed = self.run(Command::new("unzip").args(["-Z1", "source.zip"]))?;
        let names = std::str::from_utf8(&listed).map_err(Error::other)?;
        if names.lines().map(Path::new).ne(files) {
            return Err(Error::other("ZIP member list differs from source manifest"));
        }
        self.run(Command::new("unzip").args(["-tqq", "source.zip"]))?;
        self.run(Command::new("unzip").args(["-q", "source.zip", "-d", "verified"]))?;
        for file in files {
            if read_source(&self.path.join(file))?
                != read_source(&self.path.join("verified").join(file))?
            {
                return Err(Error::other(format!(
                    "ZIP content mismatch: {}",
                    file.display()
                )));
            }
        }
        Ok(())
    }

    fn publish(&self, output: &Path) -> Result<()> {
        if !same_file(&self.identity, &self.path.symlink_metadata()?) {
            return Err(Error::other(
                "source package staging directory was replaced",
            ));
        }
        let archive = self.path.join("source.zip");
        checked_file(&archive)?;
        fs::hard_link(archive, output)
    }
}

impl Drop for Stage {
    fn drop(&mut self) {
        if self
            .path
            .symlink_metadata()
            .is_ok_and(|now| same_file(&now, &self.identity))
        {
            let _ = fs::remove_dir_all(&self.path);
        }
    }
}
