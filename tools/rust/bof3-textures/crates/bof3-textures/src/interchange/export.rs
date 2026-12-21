use super::manifest::{Manifest, SCHEMA, Snapshot, exports, load, snapshots};
use super::publication::{Stage, bounded_json, read_member};
use super::reconstruct::reconstruct;
use super::views::{bank_bytes, bank_image_view, image};
use crate::digest::sha256_hex;
use crate::targets::files::Input;
use crate::{
    Error, Result, catalog,
    codecs::png,
    interchange::preview,
    readers::combat::{resident, sprite_bank, sprite_definition},
    readers::display::save_icon,
    readers::exploration::field,
    targets::sources,
};
use std::fs;
use std::path::Path;

pub struct Published {
    pub manifest: Manifest,
    pub full_support: bool,
}

pub fn unpack(input: &Input, destination: &Path) -> Result<Published> {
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
        let bytes = crate::targets::files::verify_source(&input.source_path(source), source)?;
        stage.snapshot(snapshot, &bytes)?;
        export_source(&stage, &manifest, source, &bytes)
    })?;
    publish_package(stage, manifest)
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
        let raw = resource.payload(bytes)?;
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
                        &serde_json::to_vec_pretty(
                            &crate::readers::combat::battle::DisplayPalette::project(&document)?,
                        )?,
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
                &serde_json::to_vec_pretty(&crate::readers::combat::graphics::decode(
                    resource, raw,
                )?)?,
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

fn publish_package(stage: Stage, manifest: Manifest) -> Result<Published> {
    stage.write("manifest.json", &bounded_json(&manifest)?)?;
    let coverage = crate::verification::coverage(&manifest.index);
    stage.write("coverage.json", &serde_json::to_vec(&coverage)?)?;
    stage.publish()?;
    Ok(Published {
        manifest,
        full_support: coverage.full_support,
    })
}

/// Re-export only bytes reproduced by a qualified edit package.
pub fn unpack_output(root: &Path, package_root: &Path, destination: &Path) -> Result<Published> {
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
    publish_package(stage, manifest)
}
