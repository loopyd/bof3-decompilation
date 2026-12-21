use super::edits::ByteEdits;
use super::manifest::{Manifest, Snapshot};
use super::pack::PackedFile;
use super::publication::read_member;
use super::validation::validate_baseline;
use super::views::{image, import_bank};
use crate::digest::sha256_hex;
use crate::{
    Error, Result,
    codecs::{bank, formats, png},
    interchange::preview,
    readers::combat::{resident, sprite_definition},
    readers::display::save_icon,
    readers::exploration::area,
    targets::sources,
};
use emi_ex_v2::image::ArchiveImage;
use std::collections::BTreeSet;
use std::path::Path;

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
        let range = resource.extent().checked(original.len())?;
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
            let document: crate::readers::combat::graphics::Document =
                serde_json::from_slice(&read_member(root, member, 1024 * 1024)?)?;
            edit.add(
                member,
                crate::readers::combat::graphics::encode(resource, original_raw, &document)?,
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
            crate::readers::combat::effect_resident::validate(resource, &bytes)?;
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
            crate::readers::combat::scene::check_surface(&bytes, &document, entries)?;
        }
        if !resource.graphics.is_empty()
            && crate::readers::combat::graphics::encode(
                resource,
                original_raw,
                &crate::readers::combat::graphics::decode(resource, &bytes)?,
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
    let borrowed: Vec<_> = replacements
        .iter()
        .map(|(slot, bytes)| (*slot, bytes.as_slice()))
        .collect();
    let output = rebuild(source, baseline_bytes, &borrowed, file_edit)?;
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

pub(crate) fn rebuild(
    source: &sources::SourceFile,
    baseline: Vec<u8>,
    replacements: &[(usize, &[u8])],
    file_edit: Option<Vec<u8>>,
) -> Result<Vec<u8>> {
    if source.emi_entries.is_some() && file_edit.is_some()
        || source.emi_entries.is_none() && !replacements.is_empty()
    {
        return Err(Error::Invalid(
            "file and entry edits cannot be mixed".into(),
        ));
    }
    if replacements.is_empty() {
        return Ok(file_edit.unwrap_or(baseline));
    }
    let archive = ArchiveImage::from_bytes(baseline)?;
    let output = archive.replace_entries(replacements)?;
    for (slot, intended) in replacements {
        if output.entry(*slot)? != *intended {
            return Err(Error::Invalid(format!(
                "{} entry {slot}: encoded output mismatch",
                source.path
            )));
        }
    }
    verify_unrelated(&archive, &output, replacements)?;
    Ok(output.bytes().to_vec())
}

fn verify_unrelated(
    original: &ArchiveImage,
    output: &ArchiveImage,
    replacements: &[(usize, &[u8])],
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
