use super::views::{bank_bytes, retain_image_allocations};
use crate::catalog::{Index, Resource};
use crate::{
    Error, Result,
    codecs::{bank, bank_image},
    readers::combat::{resident, sprite_bank, sprite_definition},
    readers::display::save_icon,
    readers::exploration::field,
    targets::sources,
};
use emi_ex_v2::image::ArchiveImage;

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
        crate::readers::combat::effect_resident::validate(resource, edited)?;
        resident::encode(original, &resident::decode(edited)?)?
    } else if let Some(info) = &resource.area_surface {
        info.encode(original, &info.decode(edited)?)?
    } else if !resource.graphics.is_empty() {
        crate::readers::combat::graphics::encode(
            resource,
            original,
            &crate::readers::combat::graphics::decode(resource, edited)?,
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

pub(crate) fn validate_baseline(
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
