use super::publication::read_member;
use super::validation::validate_baseline;
use crate::catalog::Index;
use crate::digest::sha256_hex;
use crate::targets::files::Input;
use crate::{
    Error, Result, catalog, interchange::preview, readers::exploration::field, targets::sources,
};
use serde::{Deserialize, Serialize};
use std::path::Path;
use std::thread;

pub const SCHEMA: &str = "bof3.textures-package/v19";

#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct Snapshot {
    pub source: String,
    pub member: String,
    pub sha256: String,
}

#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct BankImage {
    pub root: usize,
    pub image: usize,
    pub member: String,
}

#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct Export {
    pub resource: String,
    pub raw: String,
    pub words: Option<String>,
    pub indices_4: Option<String>,
    pub indices_8: Option<String>,
    pub colors_16: Option<String>,
    pub previews: Vec<preview::Info>,
    pub decoded: Option<String>,
    pub animation: Option<String>,
    pub surface: Option<String>,
    pub definitions: Option<String>,
    pub graphics: Option<String>,
    pub sprite: Option<String>,
    pub display_palette: Option<String>,
    pub selections: Option<String>,
    pub bank_images: Vec<BankImage>,
    pub save_frames: Vec<String>,
    pub palette_binding: String,
}

#[derive(Deserialize, Serialize)]
#[serde(deny_unknown_fields)]
pub struct Manifest {
    pub schema: String,
    pub index: Index,
    pub snapshots: Vec<Snapshot>,
    pub baselines: Vec<Snapshot>,
    pub exports: Vec<Export>,
}

impl Manifest {
    pub(crate) fn map_files<T: Send>(
        &self,
        work: impl Fn(&sources::SourceFile, &Snapshot) -> Result<T> + Sync,
    ) -> Result<Vec<T>> {
        let files = &self.index.files;
        let width = thread::available_parallelism()
            .map_or(1, usize::from)
            .min(8);
        if width == 1 || files.len() <= 1 {
            return files
                .iter()
                .zip(&self.snapshots)
                .map(|(f, s)| work(f, s))
                .collect();
        }
        let mut results = Vec::with_capacity(files.len());
        for (batch, snapshots) in files.chunks(width).zip(self.snapshots.chunks(width)) {
            thread::scope(|scope| -> Result<()> {
                let mut workers = Vec::with_capacity(batch.len());
                for (file, snapshot) in batch.iter().zip(snapshots) {
                    workers
                        .push(thread::Builder::new().spawn_scoped(scope, || work(file, snapshot))?);
                }
                for worker in workers {
                    results.push(
                        worker
                            .join()
                            .map_err(|_| Error::Invalid("archive worker failed".into()))??,
                    );
                }
                Ok(())
            })?;
        }
        Ok(results)
    }
}

pub(super) fn snapshots(index: &Index) -> Vec<Snapshot> {
    index
        .files
        .iter()
        .map(|file| Snapshot {
            source: file.path.clone(),
            member: format!("snapshots/{}.bin", file.sha256),
            sha256: file.sha256.clone(),
        })
        .collect()
}

pub(super) fn exports(index: &Index) -> Result<Vec<Export>> {
    index
        .resources
        .iter()
        .enumerate()
        .map(|(number, resource)| {
            let directory = format!("resources/{number:05}");
            Ok(Export {
                resource: resource.id.clone(),
                raw: format!("{directory}/raw.bin"),
                words: (resource.upload.is_some() || resource.palette_upload.is_some()
                    || resource.save_icon.is_some())
                    .then(|| format!("{directory}/words.json")),
                indices_4: resource
                    .upload
                    .as_ref()
                    .map(|_| format!("{directory}/indices-4.png")),
                indices_8: resource
                    .upload
                    .as_ref()
                    .map(|_| format!("{directory}/indices-8.png")),
                colors_16: resource
                    .upload
                    .as_ref()
                    .map(|_| format!("{directory}/colors-16.png")),
                previews: preview::exports(index, resource, &directory)?,
                decoded: resource
                    .bank
                    .as_ref()
                    .map(|_| format!("{directory}/decoded.bin")),
                animation: resource
                    .resident_animation
                    .as_ref()
                    .map(|_| format!("{directory}/animation.json")),
                surface: resource.area_surface.as_ref().map(|_| format!("{directory}/surface.json")),
                definitions: resource.sprite_definitions.as_ref().map(|_| format!("{directory}/definitions.json")),
                graphics: (!resource.graphics.is_empty()).then(|| format!("{directory}/graphics.json")),
                sprite: resource
                    .sprite_bank
                    .as_ref()
                    .map(|_| format!("{directory}/sprite.json")),
                display_palette: crate::readers::combat::battle::whelp(resource)
                    .then(||format!("{directory}/display-palette.json")),
                selections: field::has_selections(resource)
                    .then(|| format!("{directory}/selections.json")),
                bank_images: resource
                    .sprite_bank
                    .as_ref()
                    .map(|bank| {
                        bank.image_modes
                            .iter()
                            .enumerate()
                            .flat_map(|(root, modes)| {
                                let directory = &directory;
                                (0..modes.len()).map(move |image| BankImage {
                                    root,
                                    image,
                                    member: format!(
                                        "{directory}/root-{root}/image-{image}.png"
                                    ),
                                })
                            })
                            .collect()
                    })
                    .unwrap_or_default(),
                save_frames: resource.save_icon.as_ref().map(|info| {
                    (0..info.frame_offsets.len())
                        .map(|frame| format!("{directory}/save-frame-{frame}.png"))
                        .collect()
                }).unwrap_or_default(),
                palette_binding: if resource.save_icon.is_some() {
                    "embedded 16-word palette copied to save header +0x60; PNG colors retain original words, edited words are imported separately"
                } else if resource.palette_upload.is_some() {
                    "Stored CLUT words. Consult dependencies and uses for staging, selection and later writers."
                } else if crate::readers::combat::battle::whelp(resource) {
                    "Whelp root 2 palette 0 uses display-palette.json for CLUT 0x7BC0. The captured palette remains read-only."
                } else if resource.sprite_bank.is_some() {
                    "edit stored palette words in sprite.json. Captured display palettes in the catalog are read-only"
                } else {
                    "Indexed PNGs use diagnostic grayscale. Consult the selected draw state for the game CLUT."
                }
                .into(),
            })
        })
        .collect()
}

fn captured_palettes(
    index: &Index,
) -> impl Iterator<Item = (&str, &crate::catalog::record::Binding)> {
    index
        .records
        .iter()
        .filter_map(|record| match record.binding.as_deref() {
            Some(binding @ crate::catalog::record::Binding::CapturedPalette { .. }) => {
                Some((record.id.as_str(), binding))
            }
            _ => None,
        })
}

pub fn load(root: &Path) -> Result<Manifest> {
    let manifest: Manifest = serde_json::from_slice(&read_member(
        root,
        "manifest.json",
        catalog::MAX_INDEX_BYTES,
    )?).map_err(|error| {
        if error.is_data() {
            Error::Invalid(format!(
                "package fields differ from the supported schema: {error}; unpack again with this tool"
            ))
        } else {
            Error::from(error)
        }
    })?;
    if manifest.schema != SCHEMA
        || manifest.index.interpretation_sha256 != catalog::interpretation_hash()
    {
        return Err(Error::Invalid(
            "package schema or interpretation is stale; unpack again with this tool".into(),
        ));
    }
    if manifest.snapshots != snapshots(&manifest.index)
        || manifest.exports != exports(&manifest.index)?
    {
        return Err(Error::Invalid(
            "package paths or resource descriptors differ from their bound catalog".into(),
        ));
    }
    let known = sources::qualification()?;
    for file in &manifest.index.files {
        if !known.files.contains(file) {
            return Err(Error::UnsupportedRelease(format!(
                "unqualified package source {}",
                file.path
            )));
        }
    }
    if manifest.index.files.is_empty()
        || (manifest.index.is_tree && manifest.index.files != known.files)
        || (!manifest.index.is_tree && manifest.index.files.len() != 1)
    {
        return Err(Error::Invalid(
            "package has an invalid qualified source inventory".into(),
        ));
    }
    let input = Input {
        path: manifest.index.input.clone(),
        is_tree: manifest.index.is_tree,
        files: manifest.index.files.clone(),
    };
    let index = catalog::build_from(&input, |file| {
        let member = format!("snapshots/{}.bin", file.sha256);
        let bytes = read_member(root, &member, sources::MAX_FILE_BYTES)?;
        if bytes.len() as u64 != file.size || sha256_hex(&bytes) != file.sha256 {
            return Err(Error::Invalid(format!(
                "altered original snapshot {}",
                file.path
            )));
        }
        Ok(bytes)
    })?;
    if index != manifest.index {
        if !captured_palettes(&index).eq(captured_palettes(&manifest.index)) {
            return Err(Error::Invalid(
                "the original display capture is read-only. Edit sprite.json or display-palette.json".into(),
            ));
        }
        return Err(Error::Invalid(
            "package catalog differs from original snapshot interpretation".into(),
        ));
    }
    if manifest.baselines.len() != manifest.index.files.len() {
        return Err(Error::Invalid("package baseline inventory differs".into()));
    }
    for ((source, snapshot), baseline) in manifest
        .index
        .files
        .iter()
        .zip(&manifest.snapshots)
        .zip(&manifest.baselines)
    {
        if baseline.source != source.path
            || baseline.member != format!("snapshots/{}.bin", baseline.sha256)
        {
            return Err(Error::Invalid("package baseline descriptor differs".into()));
        }
        let original = read_member(root, &snapshot.member, sources::MAX_FILE_BYTES)?;
        let bytes = read_member(root, &baseline.member, sources::MAX_FILE_BYTES)?;
        if bytes.len() as u64 != source.size || sha256_hex(&bytes) != baseline.sha256 {
            return Err(Error::Invalid(format!(
                "altered package baseline {}",
                source.path
            )));
        }
        validate_baseline(&manifest.index, source, &original, &bytes)?;
    }
    Ok(manifest)
}
