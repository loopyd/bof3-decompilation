use super::manifest::Export;
use super::publication::read_member;
use crate::catalog::Resource;
use crate::codecs::png::IndexedImage;
use crate::{
    Error, Result,
    codecs::{bank, bank_image, formats, png},
    readers::combat::sprite_bank,
    readers::exploration::field,
};
use std::path::Path;

pub(super) fn image(resource: &Resource, payload: &[u8], bits: u8) -> Result<IndexedImage> {
    let upload = resource
        .upload
        .as_ref()
        .ok_or_else(|| Error::Invalid("resource has no qualified raw-word layout".into()))?;
    Ok(IndexedImage::diagnostic(
        upload.width_words() * usize::from(16 / bits),
        upload.height(),
        formats::indices(&upload.linear_words(payload)?, bits)?,
    ))
}

pub(super) fn bank_image_view(
    source: &[u8],
    descriptor: &bank_image::Info,
) -> Result<IndexedImage> {
    Ok(IndexedImage::diagnostic(
        usize::from(descriptor.width_words) * 2,
        usize::from(descriptor.height),
        bank_image::decode(source, descriptor.offset, descriptor.end)?.bytes,
    ))
}

pub(crate) fn bank_bytes(resource: &Resource, source: &[u8]) -> Result<Vec<u8>> {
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

pub(super) fn retain_image_allocations(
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

pub(super) fn import_bank(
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
        let display: crate::readers::combat::battle::DisplayPalette =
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
