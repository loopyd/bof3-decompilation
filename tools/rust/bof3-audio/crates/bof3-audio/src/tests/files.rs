use crate::{
    Result,
    archive::{MediaImage, disc::DiscImage},
    catalog::{Catalog, SourceInput},
    document::manifest::{self, Element},
    interchange::{
        self, BankOptions, Delivery, Member, MusicOptions, PackReport, RepackOptions, XaOptions,
        reports,
    },
};
use std::{
    fs,
    path::{Path, PathBuf},
};

pub(crate) fn read(path: &Path) -> Result<Element> {
    manifest::parse(&fs::read_to_string(path)?, Default::default())
}

pub(crate) fn relative_file(root: &Path, directory: &Path, reference: &str) -> Result<PathBuf> {
    let document = directory.strip_prefix(root)?.join("fixture.xml");
    let member = interchange::members::resolve(&document.to_string_lossy(), reference)?;
    let path = root.join(member).canonicalize()?;
    if !path.starts_with(root.canonicalize()?) || !path.is_file() {
        return Err("fixture member is outside root or missing".into());
    }
    Ok(path)
}

fn collect(
    root: &Path,
    directory: &Path,
    media_only: bool,
    result: &mut Vec<Member>,
) -> Result<()> {
    for entry in fs::read_dir(directory)? {
        let entry = entry?;
        let path = entry.path();
        let kind = entry.file_type()?;
        if kind.is_dir() {
            collect(root, &path, media_only, result)?;
        } else if !kind.is_file() {
            return Err("unexpected link or special file in fixture".into());
        } else if !media_only
            || path.extension().is_some_and(|ext| {
                ["emi", "xa", "str"]
                    .iter()
                    .any(|v| ext.eq_ignore_ascii_case(v))
            })
        {
            result.push(Member {
                name: path
                    .strip_prefix(root)?
                    .to_str()
                    .ok_or("fixture name")?
                    .into(),
                bytes: fs::read(path)?,
            });
        }
    }
    Ok(())
}

fn media(root: Option<&Path>, paths: &[PathBuf]) -> Result<Vec<Member>> {
    if root.is_some() != paths.is_empty() {
        return Err("fixture needs one root or explicit paths".into());
    }
    let mut files = Vec::new();
    if let Some(root) = root {
        collect(root, root, true, &mut files)?;
    } else {
        for path in paths {
            files.push(Member {
                name: path.canonicalize()?.to_str().ok_or("fixture name")?.into(),
                bytes: fs::read(path)?,
            });
        }
    }
    Ok(files)
}

fn inputs(files: &[Member]) -> Vec<SourceInput<'_>> {
    files.iter().map(Member::input).collect()
}

impl Catalog {
    pub(crate) fn read(root: Option<&Path>, paths: &[PathBuf]) -> Result<Self> {
        Ok(Self::inventory(&inputs(&media(root, paths)?))?)
    }
}

impl MediaImage {
    pub(crate) fn read(path: &Path) -> Result<Self> {
        Self::from_bytes(path.to_str().ok_or("fixture name")?, fs::read(path)?)
    }
}

impl DiscImage {
    pub(crate) fn fixture(path: &Path) -> Result<Self> {
        Self::from_bytes(fs::read(path)?)
    }
}

fn materialize<T>(root: &Path, delivery: Delivery<T>) -> Result<T> {
    fs::create_dir(root)?;
    for file in delivery.files {
        let path = root.join(file.name);
        fs::create_dir_all(path.parent().unwrap())?;
        fs::write(path, file.bytes)?;
    }
    Ok(delivery.report)
}

pub(crate) struct Export<T> {
    pub(crate) disc_root: Option<PathBuf>,
    pub(crate) archives: Vec<PathBuf>,
    pub(crate) output: PathBuf,
    pub(crate) options: T,
}

impl<T> Export<T> {
    fn files(&self) -> Result<Vec<Member>> {
        if self.output.exists() {
            return Err("fixture output already exists".into());
        }
        media(self.disc_root.as_deref(), &self.archives)
    }
}

pub(crate) fn export_banks(ex: &Export<BankOptions>) -> Result<interchange::BankExport> {
    let files = ex.files()?;
    materialize(
        &ex.output,
        interchange::export_banks(&inputs(&files), &ex.options)?,
    )
}

pub(crate) fn export_music(ex: &Export<MusicOptions<'_>>) -> Result<interchange::MusicExport> {
    let files = ex.files()?;
    materialize(
        &ex.output,
        interchange::export_music(&inputs(&files), &ex.options)?,
    )
}

pub(crate) fn export_xa(ex: &Export<XaOptions>) -> Result<interchange::XaExport> {
    let files = ex.files()?;
    materialize(
        &ex.output,
        interchange::export_xa(&inputs(&files), &ex.options)?,
    )
}

pub(crate) struct Pack {
    pub(crate) input: PathBuf,
    pub(crate) output: PathBuf,
}

impl Pack {
    fn apply(&self, music: bool) -> Result<PackReport> {
        if self.output.exists() {
            return Err("fixture output already exists".into());
        }
        let mut files = Vec::new();
        collect(&self.input, &self.input, false, &mut files)?;
        materialize(
            &self.output,
            interchange::repack(
                &inputs(&files),
                &RepackOptions {
                    music,
                    ..Default::default()
                },
            )?,
        )
    }
}

pub(crate) fn pack_banks(pack: &Pack) -> Result<reports::BankPack> {
    match pack.apply(false)? {
        PackReport::Banks(report) => Ok(report),
        _ => Err("expected bank fixture".into()),
    }
}

pub(crate) fn pack_music(pack: &Pack) -> Result<reports::MusicPack> {
    match pack.apply(true)? {
        PackReport::Music(report) => Ok(report),
        _ => Err("expected music fixture".into()),
    }
}

pub(crate) fn pack_xa(pack: &Pack) -> Result<reports::XaPack> {
    match pack.apply(false)? {
        PackReport::Xa(report) => Ok(report),
        _ => Err("expected XA fixture".into()),
    }
}
