//! Self-contained archive snapshots and validated, staged raw-upload edits.

use std::collections::{BTreeMap, BTreeSet};
use std::fs;
use std::path::{Component, Path, PathBuf};
use std::process::Command;
use std::sync::Mutex;
use std::thread;
use std::time::{SystemTime, UNIX_EPOCH};

use emi_ex_v2::image::ArchiveImage;
use serde::{Deserialize, Serialize};

use crate::{
    Error, Result, area, bank, bank_image,
    catalog::{self, Dependency, Index, Resource},
    digest::sha256_hex,
    field, formats,
    png::{self, IndexedImage},
    preview, resident, save_icon,
    sources::{self, Input},
    sprite_bank, sprite_definition,
};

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

fn snapshots(index: &Index) -> Vec<Snapshot> {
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

fn exports(index: &Index) -> Result<Vec<Export>> {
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
                display_palette: crate::battle::whelp(resource)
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
                } else if crate::battle::whelp(resource) {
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

fn grayscale() -> Vec<u8> {
    (0..=255)
        .flat_map(|value| [value, value, value, 255])
        .collect()
}

fn image(resource: &Resource, payload: &[u8], bits: u8) -> Result<IndexedImage> {
    let upload = resource
        .upload
        .as_ref()
        .ok_or_else(|| Error::Invalid("resource has no qualified raw-word layout".into()))?;
    Ok(IndexedImage {
        width: upload.width_words() * usize::from(16 / bits),
        height: upload.height(),
        indices: formats::indices(&upload.linear_words(payload)?, bits)?,
        palette_bgra: grayscale(),
    })
}

fn bank_image_view(source: &[u8], descriptor: &bank_image::Info) -> Result<IndexedImage> {
    Ok(IndexedImage {
        width: usize::from(descriptor.width_words) * 2,
        height: usize::from(descriptor.height),
        indices: bank_image::decode(source, descriptor.offset, descriptor.end)?.bytes,
        palette_bgra: grayscale(),
    })
}

fn bank_bytes(resource: &Resource, source: &[u8]) -> Result<Vec<u8>> {
    match (
        resource.emi_type,
        resource.bank.is_some(),
        resource.sprite_bank.is_some(),
    ) {
        (Some(1), true, _) => Ok(bank::decode(source)?.bytes),
        (Some(0), false, true) => Ok(source.to_vec()),
        _ => Err(Error::Invalid(format!(
            "{} has no qualified raw or compressed bank transport",
            resource.id
        ))),
    }
}

fn retain_image_allocations(
    original: &sprite_bank::Document,
    current: &mut sprite_bank::Document,
) -> Result<()> {
    if current.roots.len() != original.roots.len() {
        return Err(Error::Invalid(
            "sprite image root allocation differs".into(),
        ));
    }
    for (root, before) in current.roots.iter_mut().zip(&original.roots) {
        if root.images.len() != before.images.len() {
            return Err(Error::Invalid(
                "sprite image table allocation differs".into(),
            ));
        }
        for (image, before) in root.images.iter_mut().zip(&before.images) {
            if image.consumed_bytes > before.consumed_bytes {
                return Err(Error::Invalid(
                    "sprite image stream exceeds its original consumed allocation".into(),
                ));
            }
            image.consumed_bytes = before.consumed_bytes;
            if *image != *before {
                return Err(Error::Invalid("sprite image descriptor differs".into()));
            }
        }
    }
    Ok(())
}

fn import_bank(
    root: &Path,
    resource: &Resource,
    export: &Export,
    original: &[u8],
    baseline: &[u8],
) -> Result<Vec<u8>> {
    let Some(member) = &export.sprite else {
        return Ok(original.to_vec());
    };
    let decoded = bank_bytes(resource, original)?;
    let mut document: sprite_bank::Document =
        serde_json::from_slice(&read_member(root, member, 64 * 1024 * 1024)?)?;
    let original_document = sprite_bank::decode(&decoded)?;
    let baseline_document = sprite_bank::decode(&bank_bytes(resource, baseline)?)?;
    if document.roots.len() != baseline_document.roots.len()
        || document
            .roots
            .iter()
            .zip(&baseline_document.roots)
            .any(|(root, baseline)| root.images != baseline.images)
    {
        return Err(Error::Invalid(format!(
            "{member}: preserve the baseline image descriptors"
        )));
    }
    retain_image_allocations(&original_document, &mut document)?;
    if let Some(view) = &export.display_palette {
        let display: crate::battle::DisplayPalette =
            serde_json::from_slice(&read_member(root, view, 4096)?)?;
        display
            .merge(&baseline_document, &mut document)
            .map_err(|error| match error {
                Error::Conflict(location) => Error::Conflict(format!(
                    "{}: {member} and {view} disagree on {location}",
                    resource.id
                )),
                other => other,
            })?;
    }
    let mut planes = Vec::with_capacity(export.bank_images.len());
    for view in &export.bank_images {
        let descriptor = &original_document.roots[view.root].images[view.image];
        let expected = bank_image_view(&decoded, descriptor)?;
        let imported = png::decode(&read_member(
            root,
            &view.member,
            (png::MAX_PIXELS * 2 + 65536) as u64,
        )?)?;
        if imported.width != expected.width
            || imported.height != expected.height
            || imported.palette_bgra != expected.palette_bgra
        {
            return Err(Error::Invalid(format!(
                "{}: preserve dimensions and diagnostic palette; edit exact palette words in sprite.json",
                view.member
            )));
        }
        planes.push(imported.indices);
    }
    let edits: Vec<_> = export
        .bank_images
        .iter()
        .zip(&planes)
        .map(|(view, bytes)| sprite_bank::ImageEdit {
            root: view.root,
            image: view.image,
            bytes,
        })
        .collect();
    let mut intended = sprite_bank::encode_images(&decoded, &document, &edits)?;
    if let Some(member) = &export.selections {
        let selections: sprite_bank::Selections =
            serde_json::from_slice(&read_member(root, member, 256 * 1024)?)?;
        let mut bound = field::selections(resource, &decoded)?;
        if selections.schema != sprite_bank::SELECTION_SCHEMA
            || selections.slots.len() != bound.len()
        {
            return Err(Error::Invalid(format!(
                "{member}: selection allocation differs"
            )));
        }
        for (slot, original) in bound.iter_mut().zip(&selections.slots) {
            slot.mirror_flag = original.mirror_flag;
            slot.image_index = original.image_index;
            slot.program_index = original.program_index;
            if slot != original {
                return Err(Error::Invalid(format!(
                    "{member}: preserve bound root, selector and image-skip state"
                )));
            }
        }
        intended = sprite_bank::encode_selections(&intended, &selections.slots)?;
    }
    let encoded = if resource.bank.is_some() {
        bank::encode(&intended, original)?
    } else {
        intended.clone()
    };
    if bank_bytes(resource, &encoded)? != intended {
        return Err(Error::Invalid(
            "packed sprite bank differs from intended logical records".into(),
        ));
    }
    Ok(encoded)
}

pub fn unpack(input: &Input, destination: &Path) -> Result<Manifest> {
    let index = catalog::build(input)?;
    let stage = Stage::new(destination, &input.path)?;
    let manifest = Manifest {
        schema: SCHEMA.into(),
        snapshots: snapshots(&index),
        baselines: snapshots(&index),
        exports: exports(&index)?,
        index,
    };
    manifest.map_files(|source, snapshot| {
        let bytes = sources::verify_source(&input.source_path(source), source)?;
        stage.snapshot(snapshot, &bytes)?;
        export_source(&stage, &manifest, source, &bytes)
    })?;
    publish_package(stage, &manifest)?;
    Ok(manifest)
}

fn export_source(
    stage: &Stage,
    manifest: &Manifest,
    source: &sources::SourceFile,
    bytes: &[u8],
) -> Result<()> {
    let resources = manifest
        .index
        .resources
        .iter()
        .zip(&manifest.exports)
        .filter(|(resource, _)| resource.source == source.path);
    for (resource, export) in resources {
        let start = resource.offset as usize;
        let raw = bytes
            .get(start..start + resource.size as usize)
            .ok_or_else(|| Error::Invalid(format!("{} exceeds snapshot", resource.id)))?;
        stage.write(&export.raw, raw)?;
        for view in &export.previews {
            stage.write(
                &view.member,
                &png::encode(&preview::image(&manifest.index, resource, view, bytes)?)?,
            )?;
        }
        if export.decoded.is_some() || export.sprite.is_some() {
            let decoded = bank_bytes(resource, raw)?;
            if let Some(member) = &export.decoded {
                stage.write(member, &decoded)?;
            }
            if let Some(member) = &export.selections {
                stage.write(
                    member,
                    &serde_json::to_vec_pretty(&sprite_bank::Selections {
                        schema: sprite_bank::SELECTION_SCHEMA.into(),
                        slots: field::selections(resource, &decoded)?,
                    })?,
                )?;
            }
            if let Some(member) = &export.sprite {
                let document = sprite_bank::decode(&decoded)?;
                stage.write(member, &serde_json::to_vec_pretty(&document)?)?;
                if let Some(view) = &export.display_palette {
                    stage.write(
                        view,
                        &serde_json::to_vec_pretty(&crate::battle::DisplayPalette::project(
                            &document,
                        )?)?,
                    )?;
                }
                for view in &export.bank_images {
                    let descriptor = &document.roots[view.root].images[view.image];
                    stage.write(
                        &view.member,
                        &png::encode(&bank_image_view(&decoded, descriptor)?)?,
                    )?;
                }
            }
        }
        if let Some(member) = &export.animation {
            stage.write(member, &serde_json::to_vec_pretty(&resident::decode(raw)?)?)?;
        }
        if let (Some(member), Some(info)) = (&export.surface, &resource.area_surface) {
            stage.write(member, &serde_json::to_vec_pretty(&info.decode(raw)?)?)?;
        }
        if let Some(member) = &export.graphics {
            stage.write(
                member,
                &serde_json::to_vec_pretty(&crate::graphics::decode(resource, raw)?)?,
            )?;
        }
        if let Some(member) = &export.definitions {
            stage.write(
                member,
                &serde_json::to_vec_pretty(&sprite_definition::decode(raw)?)?,
            )?;
        }
        if let (Some(palette), Some(member)) = (&resource.palette_upload, &export.words) {
            stage.write(
                member,
                &serde_json::to_vec_pretty(&palette.decode_words(raw)?)?,
            )?;
        }
        if let Some(info) = &resource.save_icon {
            let images = save_icon::decode(raw, info)?;
            if let Some(member) = &export.words {
                stage.write(member, &serde_json::to_vec_pretty(&images.palette.words)?)?;
            }
            for (member, frame) in export.save_frames.iter().zip(&images.frames) {
                stage.write(
                    member,
                    &png::encode(
                        &images
                            .palette
                            .image(info.width, info.height, frame.clone())?,
                    )?,
                )?;
            }
        }
        if let Some(upload) = &resource.upload {
            if let Some(member) = &export.colors_16 {
                stage.write(
                    member,
                    &png::encode_words(&png::WordImage {
                        width: upload.width_words(),
                        height: upload.height(),
                        words: upload.linear_words(raw)?,
                    })?,
                )?;
            }
            if let Some(member) = &export.words {
                stage.write(
                    member,
                    &serde_json::to_vec_pretty(&upload.linear_words(raw)?)?,
                )?;
            }
            for (bits, member) in [(4, &export.indices_4), (8, &export.indices_8)] {
                if let Some(member) = member {
                    stage.write(member, &png::encode(&image(resource, raw, bits)?)?)?;
                }
            }
        }
    }
    Ok(())
}

fn publish_package(stage: Stage, manifest: &Manifest) -> Result<()> {
    stage.write("manifest.json", &bounded_json(&manifest)?)?;
    stage.write(
        "coverage.json",
        &serde_json::to_vec(&catalog::coverage(&manifest.index))?,
    )?;
    stage.publish()
}

/// Re-export only bytes reproduced by a qualified edit package.
pub fn unpack_output(root: &Path, package_root: &Path, destination: &Path) -> Result<Manifest> {
    let root = fs::canonicalize(root)?;
    if !root.is_dir() {
        return Err(Error::Invalid("packed output must be a directory".into()));
    }
    let package_root = fs::canonicalize(package_root)?;
    let mut manifest = load(&package_root)?;
    let stage = Stage::new(destination, &root)?;
    if stage.destination.starts_with(&package_root) || package_root.starts_with(&stage.destination)
    {
        return Err(Error::Invalid("package/output overlap is refused".into()));
    }
    let baselines = manifest.map_files(|source, snapshot| {
        let reconstructed = reconstruct(&package_root, &manifest, source, snapshot)?;
        let actual = read_member(&root, &source.path, sources::MAX_FILE_BYTES)?;
        if actual != reconstructed.output {
            return Err(Error::Invalid(format!(
                "{} differs from the bound package reconstruction",
                source.path
            )));
        }
        let hash = sha256_hex(&actual);
        let baseline = Snapshot {
            source: source.path.clone(),
            member: format!("snapshots/{hash}.bin"),
            sha256: hash,
        };
        stage.snapshot(snapshot, &reconstructed.original)?;
        stage.snapshot(&baseline, &actual)?;
        export_source(&stage, &manifest, source, &actual)?;
        Ok(baseline)
    })?;
    manifest.baselines = baselines;
    publish_package(stage, &manifest)?;
    Ok(manifest)
}

fn captured_palettes(index: &Index) -> impl Iterator<Item = (&str, &crate::record::Binding)> {
    index
        .records
        .iter()
        .filter_map(|record| match record.binding.as_deref() {
            Some(binding @ crate::record::Binding::CapturedPalette { .. }) => {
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

fn validate_resource_edit(resource: &Resource, original: &[u8], edited: &[u8]) -> Result<()> {
    let encoded = if let Some(upload) = &resource.upload {
        upload.encode_words(&upload.linear_words(edited)?, original)?
    } else if let Some(palette) = &resource.palette_upload {
        palette.encode_words(&palette.decode_words(edited)?, original)?
    } else if let Some(info) = &resource.save_icon {
        save_icon::validate_edit(original, edited, info)?;
        save_icon::encode(original, info, &save_icon::decode(edited, info)?)?
    } else if let Some(info) = &resource.resident_animation {
        info.check_reads(original, edited)?;
        crate::effect_resident::validate(resource, edited)?;
        resident::encode(original, &resident::decode(edited)?)?
    } else if let Some(info) = &resource.area_surface {
        info.encode(original, &info.decode(edited)?)?
    } else if !resource.graphics.is_empty() {
        crate::graphics::encode(
            resource,
            original,
            &crate::graphics::decode(resource, edited)?,
        )?
    } else if resource.sprite_definitions.is_some() {
        sprite_definition::encode(original, &sprite_definition::decode(edited)?)?
    } else if resource.sprite_bank.is_some() {
        let before = bank_bytes(resource, original)?;
        let after = bank_bytes(resource, edited)?;
        let mut document = sprite_bank::decode(&after)?;
        retain_image_allocations(&sprite_bank::decode(&before)?, &mut document)?;
        let mut planes = Vec::new();
        for (root, record) in document.roots.iter().enumerate() {
            for (image, descriptor) in record.images.iter().enumerate() {
                let bytes = bank_image::decode(&after, descriptor.offset, descriptor.end)?.bytes;
                planes.push((root, image, bytes));
            }
        }
        let edits: Vec<_> = planes
            .iter()
            .map(|(root, image, bytes)| sprite_bank::ImageEdit {
                root: *root,
                image: *image,
                bytes,
            })
            .collect();
        let encoded = sprite_bank::encode_images(&before, &document, &edits)?;
        let encoded =
            sprite_bank::encode_selections(&encoded, &field::selections(resource, &after)?)?;
        if encoded != after {
            return Err(Error::Invalid(format!(
                "{} baseline changes opaque sprite bytes",
                resource.id
            )));
        }
        if resource.bank.is_some() {
            bank::encode(&encoded, original)?
        } else {
            encoded
        }
    } else {
        return Err(Error::Invalid(format!(
            "{} baseline changes a preservation-only resource",
            resource.id
        )));
    };
    if encoded != edited {
        return Err(Error::Invalid(format!(
            "{} baseline changes bytes outside its supported edit contract",
            resource.id
        )));
    }
    Ok(())
}

fn validate_baseline(
    index: &Index,
    source: &sources::SourceFile,
    original: &[u8],
    baseline: &[u8],
) -> Result<()> {
    if baseline == original {
        return Ok(());
    }
    if source.emi_entries.is_none() {
        let file = index
            .resources
            .iter()
            .find(|r| {
                r.source == source.path
                    && r.entry.is_none()
                    && r.offset == 0
                    && r.size == source.size
                    && !r.graphics.is_empty()
            })
            .ok_or_else(|| Error::Invalid("file has no qualified graphics fields".into()))?;
        return validate_resource_edit(file, original, baseline);
    }
    let archive = ArchiveImage::from_bytes(original.to_vec())?;
    let actual = ArchiveImage::from_bytes(baseline.to_vec())?;
    let mut replacements = Vec::new();
    for resource in index
        .resources
        .iter()
        .filter(|resource| resource.source == source.path)
    {
        let slot = resource
            .entry
            .ok_or_else(|| Error::Invalid("archive resource has no entry locator".into()))?;
        let before = archive.entry(slot)?;
        let after = actual.entry(slot)?;
        if before != after {
            validate_resource_edit(resource, before, after)?;
            replacements.push((slot, after));
        }
    }
    if archive.replace_entries(&replacements)?.bytes() != baseline {
        return Err(Error::Invalid(format!(
            "{} baseline changes unrelated archive bytes",
            source.path
        )));
    }
    Ok(())
}

#[derive(Serialize)]
pub struct PackedFile {
    pub source: String,
    pub original_sha256: String,
    pub output_sha256: String,
    pub edited_entries: Vec<usize>,
    pub edited_resources: Vec<String>,
}

#[derive(Serialize)]
pub struct ResourceImpact {
    pub resource: String,
    pub uses: Vec<String>,
    pub dependencies: Vec<Dependency>,
}

#[derive(Serialize)]
pub struct PackReport {
    pub schema: String,
    pub complete: bool,
    pub files: Vec<PackedFile>,
    pub potential_impact: Vec<ResourceImpact>,
    pub impact_complete: bool,
    pub unchanged_reconstruction: String,
    pub edited_reconstruction: String,
    pub unrelated_bytes: String,
    pub runtime: String,
}

pub fn pack(root: &Path, destination: &Path) -> Result<PackReport> {
    let root = fs::canonicalize(root)?;
    let manifest = load(&root)?;
    let stage = Stage::new(destination, &root)?;
    let reports = manifest.map_files(|source, snapshot| {
        let reconstructed = reconstruct(&root, &manifest, source, snapshot)?;
        stage.write(&source.path, &reconstructed.output)?;
        Ok(reconstructed.report)
    })?;
    let edited = reports.iter().any(|file| !file.edited_resources.is_empty());
    let (potential_impact, impact_complete) = edit_impact(&manifest.index, &reports)?;
    let report = PackReport {
        schema: "bof3.textures-pack-report/v3".into(),
        complete: true,
        files: reports,
        potential_impact,
        impact_complete,
        unchanged_reconstruction: if edited {
            "not-applicable-to-edited-files"
        } else {
            "byte-identical"
        }
        .into(),
        edited_reconstruction: if edited {
            "source-bytes-and-editable-views-verified"
        } else {
            "unobserved"
        }
        .into(),
        unrelated_bytes: "byte-identical".into(),
        runtime: "unobserved".into(),
    };
    stage.write(
        "textures-pack-report.json",
        &serde_json::to_vec_pretty(&report)?,
    )?;
    stage.publish()?;
    Ok(report)
}

#[derive(Serialize)]
pub struct FrameArchive {
    pub source: String,
    pub original_sha256: String,
    pub reconstructed_sha256: String,
}

#[derive(Serialize)]
pub struct FrameResource {
    pub role: String,
    pub resource: String,
    pub source: String,
    pub entry: Option<usize>,
    pub offset: u64,
    pub size: u64,
    pub original_sha256: String,
    pub reconstructed_sha256: String,
}

#[derive(Serialize)]
pub struct FrameReport {
    pub schema: String,
    pub resource: String,
    pub archives: Vec<FrameArchive>,
    pub resources: Vec<FrameResource>,
    pub decoded_bank_sha256: Option<String>,
    pub context: preview::FrameContext,
    pub origin: [i16; 2],
    pub width: usize,
    pub height: usize,
    pub color_words_sha256: String,
    pub png_sha256: String,
    pub scope: String,
}

fn frame_bytes<'a>(resource: &Resource, output: &'a [u8]) -> Result<&'a [u8]> {
    let end = resource
        .offset
        .checked_add(resource.size)
        .and_then(|end| usize::try_from(end).ok());
    usize::try_from(resource.offset)
        .ok()
        .zip(end)
        .and_then(|(start, end)| output.get(start..end))
        .ok_or_else(|| Error::Invalid("frame resource exceeds reconstructed archive".into()))
}

/// Reconstruct validated package intent and publish a separate source derivative.
pub fn frame(
    root: &Path,
    asset: &str,
    context: preview::FrameContext,
    destination: &Path,
) -> Result<FrameReport> {
    let root = fs::canonicalize(root)?;
    let manifest = load(&root)?;
    let find = |id: &str| {
        manifest
            .index
            .resources
            .iter()
            .find(|resource| resource.id == id)
            .ok_or_else(|| {
                Error::Invalid(format!("frame resource {id} is absent from the package"))
            })
    };
    let resource = find(asset)?;
    let mut resources = vec![("geometry", resource)];
    match &context {
        preview::FrameContext::SpriteBank(_) => {
            if resource.sprite_bank.is_none() {
                return Err(Error::Invalid(
                    "asset is not a qualified three-root sprite bank".into(),
                ));
            }
        }
        preview::FrameContext::Resident(binding) => {
            if resource.resident_animation.is_none() {
                return Err(Error::Invalid(
                    "asset is not a qualified resident animation bank".into(),
                ));
            }
            let texture = find(&binding.texture_resource)?;
            let palette = find(&binding.palette_resource)?;
            if texture.upload.is_none() || palette.palette_upload.is_none() {
                return Err(Error::Invalid(
                    "resident frame requires qualified raw texture and palette uploads".into(),
                ));
            }
            resources.extend([("texture", texture), ("palette", palette)]);
        }
    }
    let stage = Stage::new(destination, &root)?;
    let mut archives = BTreeMap::new();
    let mut archive_reports = Vec::new();
    for (_, resource) in &resources {
        if archives.contains_key(&resource.source) {
            continue;
        }
        let (source, snapshot) = manifest
            .index
            .files
            .iter()
            .zip(&manifest.snapshots)
            .find(|(source, _)| source.path == resource.source)
            .ok_or_else(|| Error::Invalid("frame resource has no source snapshot".into()))?;
        let reconstructed = reconstruct(&root, &manifest, source, snapshot)?;
        archive_reports.push(FrameArchive {
            source: source.path.clone(),
            original_sha256: source.sha256.clone(),
            reconstructed_sha256: sha256_hex(&reconstructed.output),
        });
        archives.insert(source.path.clone(), reconstructed);
    }
    let payloads = resources
        .iter()
        .map(|(_, resource)| frame_bytes(resource, &archives[&resource.source].output))
        .collect::<Result<Vec<_>>>()?;
    let (frame, decoded_bank_sha256) =
        match &context {
            preview::FrameContext::SpriteBank(binding) => {
                let decoded = bank_bytes(resource, payloads[0])?;
                (
                    preview::sprite_frame(resource, &decoded, binding)?,
                    Some(sha256_hex(&decoded)),
                )
            }
            preview::FrameContext::Resident(binding) => (
                preview::resident_frame(
                    payloads[0],
                    binding,
                    (
                        resources[1].1.load_argument.ok_or_else(|| {
                            Error::Invalid("texture lacks a load argument".into())
                        })?,
                        payloads[1],
                    ),
                    (
                        resources[2].1.load_argument.ok_or_else(|| {
                            Error::Invalid("palette lacks a load argument".into())
                        })?,
                        payloads[2],
                    ),
                )?,
                None,
            ),
        };
    let png = png::encode_words(&frame.image)?;
    let words: Vec<_> = frame
        .image
        .words
        .iter()
        .flat_map(|word| word.to_le_bytes())
        .collect();
    let resources = resources
        .iter()
        .zip(payloads)
        .map(|((role, resource), raw)| FrameResource {
            role: (*role).into(),
            resource: resource.id.clone(),
            source: resource.source.clone(),
            entry: resource.entry,
            offset: resource.offset,
            size: resource.size,
            original_sha256: resource.sha256.clone(),
            reconstructed_sha256: sha256_hex(raw),
        })
        .collect();
    let report = FrameReport {
        schema: "bof3.sprite-source-frame/v2".into(), resource: resource.id.clone(),
        archives: archive_reports, resources, decoded_bank_sha256, context,
        origin: [frame.origin_x, frame.origin_y],
        width: frame.image.width, height: frame.image.height,
        color_words_sha256: sha256_hex(&words), png_sha256: sha256_hex(&png),
        scope: "source derivative; record, entity, draw state, source selection and part order are caller bindings, not runtime verification; no scene rendering or edited-disc acceptance".into(),
    };
    stage.write("frame.png", &png)?;
    stage.write("frame.json", &serde_json::to_vec_pretty(&report)?)?;
    stage.publish()?;
    Ok(report)
}

fn edit_impact(index: &Index, files: &[PackedFile]) -> Result<(Vec<ResourceImpact>, bool)> {
    let nodes: BTreeMap<_, _> = index
        .resources
        .iter()
        .map(|resource| {
            (
                resource.id.as_str(),
                (
                    resource.dependencies.as_slice(),
                    resource.uses.as_slice(),
                    None,
                    resource.kind.as_str(),
                ),
            )
        })
        .chain(index.records.iter().map(|record| {
            (
                record.id.as_str(),
                (
                    record.dependencies.as_slice(),
                    record.uses.as_slice(),
                    Some(record.parent.as_str()),
                    record.kind.as_str(),
                ),
            )
        }))
        .collect();
    let mut children: BTreeMap<&str, Vec<&str>> = BTreeMap::new();
    for record in &index.records {
        children.entry(&record.parent).or_default().push(&record.id);
    }
    let mut affected: BTreeSet<_> = files
        .iter()
        .flat_map(|file| file.edited_resources.iter().map(String::as_str))
        .collect();
    let mut pending: Vec<_> = affected.iter().copied().collect();
    while let Some(resource) = pending.pop() {
        let Some((_, uses, _, _)) = nodes.get(resource) else {
            return Err(Error::Invalid(format!(
                "edited resource {resource} is missing from the catalog"
            )));
        };
        for user in uses
            .iter()
            .map(String::as_str)
            .chain(children.get(resource).into_iter().flatten().copied())
        {
            if nodes.contains_key(user) && affected.insert(user) {
                pending.push(user);
            }
        }
    }
    let mut complete = true;
    let mut impact = Vec::with_capacity(affected.len());
    for resource in affected {
        let (dependencies, uses, parent, kind) = nodes[resource];
        let mut dependencies = dependencies.to_vec();
        if let Some(parent) = parent {
            dependencies.push(Dependency {
                kind: "source".into(),
                target: Some((*parent).into()),
                status: "verified".into(),
                reason: "Physical parent".into(),
            });
        }
        complete &= dependencies.iter().all(|edge| {
            edge.status == "verified"
                && edge
                    .target
                    .as_deref()
                    .is_some_and(|target| nodes.contains_key(target) || edge.external_owner(kind))
        });
        impact.push(ResourceImpact {
            resource: resource.into(),
            uses: uses.to_vec(),
            dependencies,
        });
    }
    Ok((impact, complete))
}

pub(crate) struct Reconstruction {
    pub original: Vec<u8>,
    pub output: Vec<u8>,
    pub report: PackedFile,
}

pub(crate) fn reconstruct(
    root: &Path,
    manifest: &Manifest,
    source: &sources::SourceFile,
    snapshot: &Snapshot,
) -> Result<Reconstruction> {
    let original = read_member(root, &snapshot.member, sources::MAX_FILE_BYTES)?;
    if original.len() as u64 != source.size || sha256_hex(&original) != source.sha256 {
        return Err(Error::Invalid(format!(
            "altered original snapshot {}",
            source.path
        )));
    }
    let baseline = manifest
        .baselines
        .iter()
        .find(|baseline| baseline.source == source.path)
        .ok_or_else(|| Error::Invalid("missing package baseline".into()))?;
    let baseline_bytes = read_member(root, &baseline.member, sources::MAX_FILE_BYTES)?;
    if baseline_bytes.len() as u64 != source.size || sha256_hex(&baseline_bytes) != baseline.sha256
    {
        return Err(Error::Invalid(format!(
            "altered package baseline {}",
            source.path
        )));
    }
    let mut replacements: Vec<(usize, Vec<u8>)> = Vec::new();
    let mut file_edit = None;
    let mut edited_resources = Vec::new();
    let mut edited_entries = Vec::new();
    for (resource, export) in manifest
        .index
        .resources
        .iter()
        .zip(&manifest.exports)
        .filter(|(resource, _)| resource.source == source.path)
    {
        let range = resource.offset as usize..(resource.offset + resource.size) as usize;
        let original_raw = &original[range.clone()];
        let raw = &baseline_bytes[range];
        for view in &export.previews {
            let imported = png::decode(&read_member(
                root,
                &view.member,
                (png::MAX_PIXELS * 2 + 65536) as u64,
            )?)?;
            if imported != preview::image(&manifest.index, resource, view, &baseline_bytes)? {
                return Err(Error::Invalid(format!(
                    "{}: derivative preview is read-only; edit source indices and palette words",
                    view.member
                )));
            }
        }
        if let Some(member) = &export.decoded
            && read_member(root, member, 1024 * 1024)? != bank::decode(raw)?.bytes
        {
            return Err(Error::Invalid(format!(
                "{member}: decoded bank view is read-only; use qualified sprite.json and indexed PNG views"
            )));
        }
        let word_units = resource.upload.is_some()
            || resource.palette_upload.is_some()
            || resource.save_icon.is_some();
        let mut edit = ByteEdits::new(raw);
        let imported_raw = read_member(root, &export.raw, resource.size.max(1))?;
        if (resource.bank.is_some()
            || resource.sprite_bank.is_some()
            || resource.sprite_definitions.is_some()
            || !resource.graphics.is_empty()
            || resource.area_surface.is_some())
            && imported_raw != raw
        {
            return Err(Error::Invalid(format!(
                "{}: raw view is read-only; use its qualified editable views",
                export.raw
            )));
        }
        edit.add_units(&export.raw, imported_raw, if word_units { 2 } else { 1 })?;
        if let Some(member) = &export.sprite {
            edit.add(
                member,
                import_bank(root, resource, export, original_raw, raw)?,
            )?;
        }
        if let Some(member) = &export.animation {
            let document: resident::Document =
                serde_json::from_slice(&read_member(root, member, 16 * 1024 * 1024)?)?;
            edit.add(member, resident::encode(original_raw, &document)?)?;
        }
        if let Some(member) = &export.surface {
            let document: area::Document =
                serde_json::from_slice(&read_member(root, member, 16 * 1024 * 1024)?)?;
            let info = resource
                .area_surface
                .as_ref()
                .ok_or_else(|| Error::Invalid("missing area metadata".into()))?;
            edit.add(member, info.encode(original_raw, &document)?)?;
        }
        if let Some(member) = &export.graphics {
            let document: crate::graphics::Document =
                serde_json::from_slice(&read_member(root, member, 1024 * 1024)?)?;
            edit.add(
                member,
                crate::graphics::encode(resource, original_raw, &document)?,
            )?;
        }
        if let Some(member) = &export.definitions {
            let document: sprite_definition::Document =
                serde_json::from_slice(&read_member(root, member, 1024 * 1024)?)?;
            edit.add(member, sprite_definition::encode(original_raw, &document)?)?;
        }
        if let (Some(palette), Some(member)) = (&resource.palette_upload, &export.words) {
            let words: Vec<u16> =
                serde_json::from_slice(&read_member(root, member, 16 * 1024 * 1024)?)?;
            edit.add_units(member, palette.encode_words(&words, raw)?, 2)?;
        }
        if let Some(info) = &resource.save_icon {
            let original_images = save_icon::decode(raw, info)?;
            if let Some(member) = &export.words {
                let mut images = original_images.clone();
                images.palette.words = serde_json::from_slice(&read_member(root, member, 65536)?)?;
                edit.add_units(member, save_icon::encode(original_raw, info, &images)?, 2)?;
            }
            for (frame, member) in export.save_frames.iter().enumerate() {
                let imported = png::decode(&read_member(root, member, 65536)?)?;
                if imported.width != info.width || imported.height != info.height {
                    return Err(Error::Invalid(format!(
                        "{member}: save-icon frames must keep their 16 by 16 dimensions"
                    )));
                }
                let mut images = original_images.clone();
                images.frames[frame] = original_images.palette.import_indices(&imported)?;
                edit.add(member, save_icon::encode(original_raw, info, &images)?)?;
            }
        }
        if let Some(upload) = &resource.upload {
            if let Some(member) = &export.colors_16 {
                let imported =
                    png::decode_words(&read_member(root, member, png::MAX_WORD_PNG_BYTES as u64)?)
                        .map_err(|error| Error::Invalid(format!("{member}: {error}")))?;
                if imported.width != upload.width_words() || imported.height != upload.height() {
                    return Err(Error::Invalid(format!(
                        "{member}: preserve the raw upload's word-grid dimensions"
                    )));
                }
                edit.add_units(member, upload.encode_words(&imported.words, raw)?, 2)?;
            }
            if let Some(member) = &export.words {
                let words: Vec<u16> =
                    serde_json::from_slice(&read_member(root, member, 16 * 1024 * 1024)?)?;
                edit.add_units(member, upload.encode_words(&words, raw)?, 2)?;
            }
            for (bits, member) in [(4, &export.indices_4), (8, &export.indices_8)] {
                if let Some(member) = member {
                    let original_image = image(resource, raw, bits)?;
                    let imported = png::decode(&read_member(
                        root,
                        member,
                        (png::MAX_PIXELS * 2 + 65536) as u64,
                    )?)?;
                    if imported.width != original_image.width
                        || imported.height != original_image.height
                        || imported.palette_bgra != original_image.palette_bgra
                    {
                        return Err(Error::Invalid(format!(
                            "{member}: preserve dimensions and diagnostic palette; a game CLUT edit requires a verified source binding"
                        )));
                    }
                    let words = formats::words_from_indices(&imported.indices, bits)?;
                    edit.add(member, upload.encode_words(&words, raw)?)?;
                }
            }
        }
        let bytes = edit.finish()?;
        if let Some(info) = &resource.save_icon {
            save_icon::validate_edit(original_raw, &bytes, info)?;
        }
        if let Some(info) = &resource.resident_animation {
            info.check_reads(original_raw, &bytes)?;
            crate::effect_resident::validate(resource, &bytes)?;
        }
        if resource.resident_animation.is_some()
            && resident::encode(raw, &resident::decode(&bytes)?)? != bytes
        {
            return Err(Error::Invalid(format!(
                "{}: resident edits must preserve bytes outside qualified selectors, step pairs and cell records",
                resource.id
            )));
        }
        if let Some(info) = &resource.area_surface {
            let document = info.decode(&bytes)?;
            if info.encode(original_raw, &document)? != bytes {
                return Err(Error::Invalid(format!(
                    "{}: area edits exceed qualified packed words",
                    resource.id
                )));
            }
            let entries = manifest
                .index
                .resources
                .chunk_by(|a, b| a.source == b.source)
                .find(|entries| entries[0].source == source.path)
                .ok_or_else(|| Error::Invalid("missing area entries".into()))?;
            crate::scene::check_surface(&bytes, &document, entries)?;
        }
        if !resource.graphics.is_empty()
            && crate::graphics::encode(
                resource,
                original_raw,
                &crate::graphics::decode(resource, &bytes)?,
            )? != bytes
        {
            return Err(Error::Invalid(format!(
                "{}: edit exceeds the qualified graphics fields",
                resource.id
            )));
        }
        if resource.sprite_definitions.is_some()
            && sprite_definition::encode(original_raw, &sprite_definition::decode(&bytes)?)?
                != bytes
        {
            return Err(Error::Invalid(format!(
                "{}: sprite-definition edits exceed qualified draw-state bytes",
                resource.id
            )));
        }
        if bytes != original_raw {
            if let Some(slot) = resource.entry {
                edited_entries.push(slot);
            }
            edited_resources.push(resource.id.clone());
        }
        if bytes != raw {
            if resource.upload.is_none()
                && resource.palette_upload.is_none()
                && resource.resident_animation.is_none()
                && resource.area_surface.is_none()
                && resource.sprite_definitions.is_none()
                && resource.graphics.is_empty()
                && resource.sprite_bank.is_none()
                && resource.save_icon.is_none()
            {
                return Err(Error::Invalid(format!(
                    "{} has no direct raw edit ({})",
                    resource.id, resource.pack
                )));
            }
            if let Some(slot) = resource.entry {
                replacements.push((slot, bytes));
            } else if source.emi_entries.is_some()
                || resource.offset != 0
                || source.size != resource.size
                || file_edit.replace(bytes).is_some()
            {
                return Err(Error::Invalid("unexpected or overlapping file edit".into()));
            }
        }
    }
    let output = if source.emi_entries.is_some() {
        let archive = ArchiveImage::from_bytes(baseline_bytes.clone())?;
        let borrowed: Vec<_> = replacements
            .iter()
            .map(|(slot, bytes)| (*slot, bytes.as_slice()))
            .collect();
        let output = archive.replace_entries(&borrowed)?;
        for (slot, intended) in &replacements {
            if output.entry(*slot)? != intended {
                return Err(Error::Invalid(format!(
                    "{} entry {slot}: encoded output mismatch",
                    source.path
                )));
            }
        }
        verify_unrelated(&archive, &output, &replacements)?;
        output.bytes().to_vec()
    } else {
        file_edit.unwrap_or(baseline_bytes)
    };
    validate_baseline(&manifest.index, source, &original, &output)?;
    let report = PackedFile {
        source: source.path.clone(),
        original_sha256: source.sha256.clone(),
        output_sha256: sha256_hex(&output),
        edited_entries,
        edited_resources,
    };
    Ok(Reconstruction {
        original,
        output,
        report,
    })
}

fn verify_unrelated(
    original: &ArchiveImage,
    output: &ArchiveImage,
    replacements: &[(usize, Vec<u8>)],
) -> Result<()> {
    if original.bytes().len() != output.bytes().len() {
        return Err(Error::Invalid("archive allocation changed".into()));
    }
    let mut permitted = BTreeSet::new();
    for (slot, payload) in replacements {
        let entry = &original.entries()[*slot];
        permitted.extend(
            (entry.offset as usize..entry.offset as usize + payload.len())
                .filter(|offset| original.bytes()[*offset] != output.bytes()[*offset]),
        );
        // The EMI owner may update the cached leading word for an edited payload.
        permitted.extend(0x10 + slot * 0x10 + 8..0x10 + slot * 0x10 + 12);
    }
    if let Some(offset) = original
        .bytes()
        .iter()
        .zip(output.bytes())
        .enumerate()
        .find_map(|(offset, (a, b))| (a != b && !permitted.contains(&offset)).then_some(offset))
    {
        return Err(Error::Invalid(format!(
            "packing altered unrelated archive byte at 0x{offset:x}"
        )));
    }
    Ok(())
}

struct ByteEdits<'a> {
    original: &'a [u8],
    changes: BTreeMap<usize, (u8, BTreeSet<String>)>,
    conflicts: BTreeSet<usize>,
}

impl<'a> ByteEdits<'a> {
    fn new(original: &'a [u8]) -> Self {
        Self {
            original,
            changes: BTreeMap::new(),
            conflicts: BTreeSet::new(),
        }
    }

    fn add(&mut self, member: &str, replacement: Vec<u8>) -> Result<()> {
        self.add_units(member, replacement, 1)
    }

    fn add_units(&mut self, member: &str, replacement: Vec<u8>, unit: usize) -> Result<()> {
        if replacement.len() != self.original.len() {
            return Err(Error::Invalid(format!(
                "{member}: edit changes original allocation"
            )));
        }
        for (index, (old, new)) in self
            .original
            .chunks(unit)
            .zip(replacement.chunks(unit))
            .enumerate()
        {
            if old == new {
                continue;
            }
            for (byte, &value) in new.iter().enumerate() {
                let offset = index * unit + byte;
                let (other, owners) = self
                    .changes
                    .entry(offset)
                    .or_insert_with(|| (value, BTreeSet::new()));
                owners.insert(member.into());
                if *other != value {
                    self.conflicts.insert(offset);
                }
            }
        }
        Ok(())
    }

    fn finish(self) -> Result<Vec<u8>> {
        if !self.conflicts.is_empty() {
            let mut groups: BTreeMap<Vec<&str>, usize> = BTreeMap::new();
            for offset in &self.conflicts {
                let owners = self.changes[offset].1.iter().map(String::as_str).collect();
                groups.entry(owners).or_insert(*offset);
            }
            return Err(Error::Conflict(
                groups
                    .into_iter()
                    .map(|(owners, offset)| {
                        format!(
                            "[{}] disagree at source byte 0x{offset:x}",
                            owners.join(", ")
                        )
                    })
                    .collect::<Vec<_>>()
                    .join("; "),
            ));
        }
        let mut output = self.original.to_vec();
        for (offset, (byte, _)) in self.changes {
            output[offset] = byte;
        }
        Ok(output)
    }
}

pub fn read_member(root: &Path, member: &str, limit: u64) -> Result<Vec<u8>> {
    let relative = safe_relative(member)?;
    let mut path = root.to_path_buf();
    for component in relative.components() {
        path.push(component);
        if fs::symlink_metadata(&path)?.file_type().is_symlink() {
            return Err(Error::Invalid(format!(
                "package member {member} traverses a symlink"
            )));
        }
    }
    sources::read_bounded(&path, limit)
}

fn safe_relative(member: &str) -> Result<&Path> {
    let path = Path::new(member);
    if member.is_empty()
        || member.contains('\\')
        || !path
            .components()
            .all(|part| matches!(part, Component::Normal(_)))
    {
        return Err(Error::Invalid(format!("unsafe package member {member:?}")));
    }
    Ok(path)
}

struct Stage {
    temporary: PathBuf,
    destination: PathBuf,
    snapshots: Mutex<BTreeSet<String>>,
}

impl Stage {
    fn new(destination: &Path, input: &Path) -> Result<Self> {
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
        let parent = fs::canonicalize(parent)?;
        let name = destination
            .file_name()
            .ok_or_else(|| Error::Invalid("destination requires a directory name".into()))?;
        if name == "." || name == ".." {
            return Err(Error::Invalid("invalid destination name".into()));
        }
        let destination = parent.join(name);
        let input = fs::canonicalize(input)?;
        if destination.starts_with(&input) || input.starts_with(&destination) {
            return Err(Error::Invalid("input/output overlap is refused".into()));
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

    fn snapshot(&self, snapshot: &Snapshot, bytes: &[u8]) -> Result<()> {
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

    fn write(&self, member: &str, bytes: &[u8]) -> Result<()> {
        let path = self.temporary.join(safe_relative(member)?);
        if let Some(parent) = path.parent() {
            fs::create_dir_all(parent)?;
        }
        fs::write(path, bytes)?;
        Ok(())
    }

    fn publish(self) -> Result<()> {
        // GNU mv uses no-replace rename for -n. Both paths share a parent/filesystem;
        // --no-copy refuses any fallback that could publish a partial tree.
        let status = Command::new("mv")
            .args(["--no-clobber", "--no-copy", "--no-target-directory", "--"])
            .arg(&self.temporary)
            .arg(&self.destination)
            .status()?;
        if !status.success() || self.temporary.try_exists()? {
            return Err(Error::Invalid(
                "destination publication refused; no source data was changed".into(),
            ));
        }
        Ok(())
    }

    fn publish_file(self, member: &str) -> Result<()> {
        fs::hard_link(
            self.temporary.join(safe_relative(member)?),
            &self.destination,
        )?;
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

fn bounded_json(value: &impl Serialize) -> Result<Vec<u8>> {
    let bytes = serde_json::to_vec(value)?;
    if bytes.len() as u64 > catalog::MAX_INDEX_BYTES {
        return Err(Error::Invalid(
            "serialized document exceeds catalog size limit".into(),
        ));
    }
    Ok(bytes)
}

/// Package authored build inputs. Archive publication never replaces a file.
pub fn source_package(root: &Path, destination: &Path) -> Result<usize> {
    let root = fs::canonicalize(root)?;
    let crate_root = root.join("tools/rust/bof3-textures");
    let stage = Stage::new(destination, &crate_root)?;
    if stage
        .destination
        .starts_with(root.join("tools/rust/emi-ex"))
    {
        return Err(Error::Invalid(
            "source-package destination overlaps the EMI crate".into(),
        ));
    }
    let mut members = vec![
        PathBuf::from("config/original-us-disc.json"),
        PathBuf::from("tools/rust/bof3-disk/README.md"),
    ];
    for name in ["bof3-textures", "emi-ex"] {
        let relative = PathBuf::from(format!("tools/rust/{name}"));
        let source = root.join(&relative);
        for required in ["Cargo.toml", "Cargo.lock", "README.md"] {
            members.push(relative.join(required));
        }
        collect_rust(&root, &relative.join("src"), &mut members)?;
        if name == "bof3-textures" {
            for file in [
                "LICENSE",
                "mise.toml",
                "rust-toolchain.toml",
                "docs/bank-image-edit.md",
                "docs/byte-ranges.md",
                "docs/catalog.md",
                "docs/composition.md",
                "docs/glyph-edit.md",
                "docs/graphics.md",
                "docs/palette-edit.md",
                "docs/reopen-edits.md",
                "docs/selection.md",
                "docs/source-paths.md",
                "docs/terrain-edit.md",
            ] {
                members.push(relative.join(file));
            }
        }
        if source.is_symlink() {
            return Err(Error::Invalid(format!(
                "source crate {} is a symlink",
                source.display()
            )));
        }
    }
    members.sort();
    let content = stage.temporary.join("content");
    fs::create_dir(&content)?;
    for member in &members {
        let bytes = read_member(&root, &member.to_string_lossy(), 16 * 1024 * 1024)?;
        let path = content.join("bof3-textures").join(member);
        if let Some(parent) = path.parent() {
            fs::create_dir_all(parent)?;
        }
        fs::write(path, bytes)?;
    }
    let archive = stage.temporary.join("source.zip");
    let files: Vec<_> = members
        .iter()
        .map(|member| Path::new("bof3-textures").join(member))
        .collect();
    let status = Command::new("zip")
        .args(["-X", "-q"])
        .arg(&archive)
        .args(&files)
        .current_dir(&content)
        .status()?;
    if !status.success() {
        return Err(Error::Invalid(
            "source ZIP creation failed; installed zip is required".into(),
        ));
    }
    let status = Command::new("unzip")
        .args(["-t", "-qq"])
        .arg(&archive)
        .status()?;
    if !status.success() {
        return Err(Error::Invalid("source ZIP integrity check failed".into()));
    }
    stage.publish_file("source.zip")?;
    Ok(members.len())
}

fn collect_rust(root: &Path, relative: &Path, members: &mut Vec<PathBuf>) -> Result<()> {
    let path = root.join(relative);
    if fs::symlink_metadata(&path)?.file_type().is_symlink() {
        return Err(Error::Invalid(format!(
            "source input {} is a symlink",
            path.display()
        )));
    }
    for entry in fs::read_dir(path)? {
        let entry = entry?;
        let relative = relative.join(entry.file_name());
        let kind = entry.file_type()?;
        if kind.is_symlink() {
            return Err(Error::Invalid(format!(
                "source input {} is a symlink",
                relative.display()
            )));
        }
        if kind.is_dir() {
            collect_rust(root, &relative, members)?;
        }
        if kind.is_file()
            && relative
                .extension()
                .is_some_and(|extension| extension == "rs")
        {
            members.push(relative);
        }
    }
    Ok(())
}
