//! Independent byte reconstruction and comparison of qualified graphics views.

use std::{fs, path::Path};

use emi_ex_v2::image::ArchiveImage;

mod bytes;
mod coverage;
mod report;
mod runtime;
pub(crate) mod targets;

use bytes::compare_bytes;
pub use bytes::{ByteComparison, ByteCounts, ByteRange};
pub use coverage::{
    Blocker, CategoryCoverage, ConsumerFamily, Coverage, DependencyGroup, FileCoverage, Framing,
    LogicalCoverage, LogicalRange, PayloadCoverage, PhysicalCoverage, RecordCount, RuntimeCoverage,
    coverage,
};
pub use report::{Check, DecodeReport, Dependencies, FileResult, Report, ResourceResult, Status};
pub use runtime::ObservedResource;

use crate::{
    Error, Result,
    catalog::{self, Index, Resource, Treatment},
    codecs::{bank, bank_image, formats},
    digest::sha256_hex,
    interchange,
    readers::combat::{resident, sprite_bank, sprite_definition},
    readers::display::save_icon,
    readers::exploration::{area, field},
    targets::{
        files::Input,
        sources::{self, SourceFile},
    },
};

/// Check a US STR against its original sectors, interleave, frame headers,
/// padding, executable disc boundaries and (for XA) cue table.
///
/// # Errors
/// Returns an error if either input is unqualified or any boundary disagrees.
pub fn verify_stream(stream: crate::targets::Source<'_>, executable: &[u8]) -> Result<()> {
    stream.qualify()?;
    sources::Source {
        name: sources::RELEASE,
        bytes: executable,
    }
    .qualify()?;
    crate::readers::display::streams::Inventory::read(stream.name, stream.bytes)?
        .bind(stream.name, executable)
}

#[derive(PartialEq, Eq)]
enum Content {
    Upload(Vec<u16>),
    Palette(Vec<u16>),
    SaveIcon(save_icon::Images),
    Resident(resident::Document),
    Area(area::Document),
    Graphics(crate::readers::combat::graphics::Document),
    Definitions(sprite_definition::Document),
    Sprite(
        sprite_bank::Document,
        Vec<bank_image::Decoded>,
        Vec<sprite_bank::SelectionEdit>,
    ),
    DecodedBank(Vec<u8>),
}

fn content(resource: &Resource, bytes: &[u8]) -> Result<Option<Content>> {
    if let Some(upload) = &resource.upload {
        return Ok(Some(Content::Upload(upload.linear_words(bytes)?)));
    }
    if let Some(palette) = &resource.palette_upload {
        return Ok(Some(Content::Palette(palette.decode_words(bytes)?)));
    }
    if let Some(info) = &resource.save_icon {
        return Ok(Some(Content::SaveIcon(save_icon::handoff(bytes, info)?)));
    }
    if resource.resident_animation.is_some() {
        return Ok(Some(Content::Resident(resident::decode(bytes)?)));
    }
    if let Some(info) = &resource.area_surface {
        return Ok(Some(Content::Area(info.decode(bytes)?)));
    }
    if !resource.graphics.is_empty() {
        return Ok(Some(Content::Graphics(
            crate::readers::combat::graphics::decode(resource, bytes)?,
        )));
    }
    if let Some(info) = &resource.sprite_definitions {
        let document = sprite_definition::decode(bytes)?;
        if document.qualified_info(bytes)? != *info {
            return Err(Error::Codec(format!(
                "{} sprite table allocation differs",
                resource.id
            )));
        }
        return Ok(Some(Content::Definitions(document)));
    }
    if resource.sprite_bank.is_some() {
        let decoded = sprite_bytes(resource, bytes)?;
        let document = sprite_bank::decode(&decoded)?;
        let images = document
            .roots
            .iter()
            .flat_map(|root| &root.images)
            .map(|image| bank_image::decode(&decoded, image.offset, image.end))
            .collect::<Result<_>>()?;
        return Ok(Some(Content::Sprite(
            document,
            images,
            field::selections(resource, &decoded)?,
        )));
    }
    if resource.bank.is_some() {
        return Ok(Some(Content::DecodedBank(bank::decode(bytes)?.bytes)));
    }
    Ok(None)
}

fn sprite_bytes(resource: &Resource, source: &[u8]) -> Result<Vec<u8>> {
    if resource.bank.is_some() && resource.emi_type == Some(1) {
        return Ok(bank::decode(source)?.bytes);
    }
    if resource.bank.is_none() && resource.emi_type == Some(0) {
        return Ok(source.to_vec());
    }
    Err(Error::Codec(format!(
        "{} has an unsupported sprite transport",
        resource.id
    )))
}

fn inverse(resource: &Resource, original: &[u8]) -> Result<Option<Vec<u8>>> {
    match content(resource, original)? {
        Some(Content::Upload(words)) => {
            for bits in [4, 8] {
                if formats::words_from_indices(&formats::indices(&words, bits)?, bits)? != words {
                    return Err(Error::Codec("indexed upload inverse differs".into()));
                }
            }
            Ok(Some(
                resource
                    .upload
                    .as_ref()
                    .unwrap()
                    .encode_words(&words, original)?,
            ))
        }
        Some(Content::Palette(words)) => Ok(Some(
            resource
                .palette_upload
                .as_ref()
                .unwrap()
                .encode_words(&words, original)?,
        )),
        Some(Content::SaveIcon(images)) => Ok(Some(save_icon::encode(
            original,
            resource.save_icon.as_ref().unwrap(),
            &images,
        )?)),
        Some(Content::Resident(document)) => Ok(Some(resident::encode(original, &document)?)),
        Some(Content::Area(document)) => Ok(Some(
            resource
                .area_surface
                .as_ref()
                .unwrap()
                .encode(original, &document)?,
        )),
        Some(Content::Graphics(document)) => Ok(Some(crate::readers::combat::graphics::encode(
            resource, original, &document,
        )?)),
        Some(Content::Definitions(document)) => {
            Ok(Some(sprite_definition::encode(original, &document)?))
        }
        Some(Content::Sprite(document, _, selections)) => {
            let decoded = sprite_bytes(resource, original)?;
            let mut planes = Vec::new();
            for (root, record) in document.roots.iter().enumerate() {
                for (image, descriptor) in record.images.iter().enumerate() {
                    let bytes =
                        bank_image::decode(&decoded, descriptor.offset, descriptor.end)?.bytes;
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
            let encoded = sprite_bank::encode_images(&decoded, &document, &edits)?;
            let encoded = sprite_bank::encode_selections(&encoded, &selections)?;
            Ok(Some(if resource.bank.is_some() {
                bank::encode(&encoded, original)?
            } else {
                encoded
            }))
        }
        Some(Content::DecodedBank(bytes)) => Ok(Some(bank::encode(&bytes, original)?)),
        None => Ok(None),
    }
}

fn payload<'a>(
    resource: &Resource,
    file: &'a [u8],
    archive: Option<&'a ArchiveImage>,
) -> Result<&'a [u8]> {
    if let Some(slot) = resource.entry {
        return Ok(archive
            .ok_or_else(|| Error::Invalid("output EMI structure is unavailable".into()))?
            .entry(slot)?);
    }
    let start = usize::try_from(resource.offset)
        .map_err(|_| Error::Invalid("resource offset exceeds host bounds".into()))?;
    let size = usize::try_from(resource.size)
        .map_err(|_| Error::Invalid("resource size exceeds host bounds".into()))?;
    file.get(
        start
            ..start
                .checked_add(size)
                .ok_or_else(|| Error::Invalid("resource end overflow".into()))?,
    )
    .ok_or_else(|| Error::Invalid("output resource exceeds its file".into()))
}

fn check_retained(
    resource: &Resource,
    treatment: Treatment,
    expected: &[u8],
    actual: &[u8],
    result: &ResourceResult,
) -> Result<()> {
    if result.original_sha256 != resource.sha256
        || result.intended_sha256 != resource.sha256
        || expected != actual
        || actual.len() as u64 != resource.size
    {
        return Err(Error::Invalid(format!(
            "{} fixed source bytes differ",
            resource.id
        )));
    }
    if treatment == Treatment::Stream {
        let mut sectors = resource
            .stream
            .clone()
            .ok_or_else(|| Error::Invalid("missing stream inventory".into()))?;
        sectors.cues.clear();
        if crate::readers::display::streams::Inventory::read(&resource.source, actual)? != sectors {
            return Err(Error::Invalid(format!(
                "{} sector inventory differs",
                resource.id
            )));
        }
    }
    Ok(())
}

fn compare_views(
    resource: &Resource,
    result: &mut ResourceResult,
    expected: &[u8],
    observed: Option<Result<&[u8]>>,
) {
    match observed {
        Some(Ok(bytes)) => {
            result.output_sha256 = Some(sha256_hex(bytes));
            if let Some(treatment @ (Treatment::Fixed | Treatment::Delegated | Treatment::Stream)) =
                resource.treatment()
            {
                match check_retained(resource, treatment, expected, bytes, result) {
                    Ok(()) => {
                        result.decode = if treatment == Treatment::Delegated {
                            Status::Delegated
                        } else {
                            Status::Verified
                        };
                        result.editable_views = Status::FixedByteIdentical;
                    }
                    Err(err) => {
                        result.decode = Status::Failed;
                        result.editable_views = Status::Failed;
                        result.failures.push(err.to_string());
                    }
                }
                return;
            }
            match (content(resource, expected), content(resource, bytes)) {
                (Ok(Some(expected)), Ok(Some(observed))) => {
                    result.decode = if resource
                        .resident_animation
                        .as_ref()
                        .is_some_and(|info| info.unresolved_programs != 0)
                    {
                        Status::PartialUnresolvedPrograms
                    } else {
                        Status::Verified
                    };
                    result.editable_views = if expected == observed {
                        Status::Match
                    } else {
                        Status::Failed
                    };
                    if expected != observed {
                        result
                            .failures
                            .push("decoded editable views differ from intent".into());
                    }
                }
                (Ok(None), Ok(None)) => {}
                (Err(error), _) | (_, Err(error)) => {
                    result.decode = Status::Failed;
                    result.editable_views = Status::Failed;
                    result.failures.push(error.to_string());
                }
                _ => {
                    result.decode = Status::Failed;
                    result.editable_views = Status::Failed;
                    result
                        .failures
                        .push("output graphics interpretation differs".into());
                }
            }
        }
        Some(Err(error)) => {
            result.decode = Status::Failed;
            result.editable_views = Status::Unavailable;
            result.failures.push(error.to_string());
        }
        None => {
            result.decode = Status::Unavailable;
            result.editable_views = Status::Unavailable;
        }
    }
}

fn parse_output(bytes: &[u8], original: &ArchiveImage) -> Result<ArchiveImage> {
    let archive = ArchiveImage::from_bytes(bytes.to_vec())?;
    if archive.version() != original.version()
        || archive.entries().len() != original.entries().len()
        || archive
            .entries()
            .iter()
            .zip(original.entries())
            .any(|(a, b)| (a.offset, a.size) != (b.offset, b.size))
    {
        return Err(Error::Invalid(
            "output EMI layout differs from the original".into(),
        ));
    }
    Ok(archive)
}

fn check_file(
    index: &Index,
    source: &SourceFile,
    original: &[u8],
    intended: &[u8],
    output: Option<Result<Vec<u8>>>,
) -> Result<FileResult> {
    let original_archive = source
        .emi_entries
        .map(|_| ArchiveImage::from_bytes(original.to_vec()))
        .transpose()?;
    let intended_archive = source
        .emi_entries
        .map(|_| ArchiveImage::from_bytes(intended.to_vec()))
        .transpose()?;
    let mut resources = Vec::new();
    let mut inverse_payloads = Vec::new();
    let members: Vec<_> = index
        .resources
        .iter()
        .filter(|resource| resource.source == source.path)
        .collect();
    for resource in &members {
        let before = payload(resource, original, original_archive.as_ref())?;
        let expected = payload(resource, intended, intended_archive.as_ref())?;
        let mut result = ResourceResult {
            resource: resource.id.clone(),
            original_sha256: sha256_hex(before),
            intended_sha256: sha256_hex(expected),
            output_sha256: None,
            decode: Status::Unsupported,
            unchanged_inverse: Status::Unsupported,
            editable_views: Status::Unsupported,
            failures: Vec::new(),
        };
        if result.original_sha256 != resource.sha256 || before.len() as u64 != resource.size {
            result
                .failures
                .push("original payload differs from the qualified index".into());
            result.unchanged_inverse = Status::Failed;
        } else {
            match inverse(resource, before) {
                Ok(Some(bytes)) => {
                    result.unchanged_inverse = if bytes == before {
                        Status::ByteIdentical
                    } else {
                        Status::Failed
                    };
                    if bytes != before {
                        result
                            .failures
                            .push("unchanged resource inverse differs".into());
                    }
                    if let Some(slot) = resource.entry {
                        inverse_payloads.push((slot, bytes));
                    }
                }
                Ok(None)
                    if matches!(
                        resource.treatment(),
                        Some(Treatment::Fixed | Treatment::Delegated | Treatment::Stream)
                    ) =>
                {
                    result.unchanged_inverse = Status::PreservedByteIdentical;
                }
                Ok(None) => {}
                Err(error) => {
                    result.unchanged_inverse = Status::Failed;
                    result.failures.push(error.to_string());
                }
            }
        }
        resources.push(result);
    }
    let borrowed: Vec<_> = inverse_payloads
        .iter()
        .map(|(slot, bytes)| (*slot, bytes.as_slice()))
        .collect();
    let rebuilt = original_archive
        .as_ref()
        .map(|archive| archive.replace_entries(&borrowed))
        .transpose()?;
    let unchanged_reconstruction = if rebuilt
        .as_ref()
        .is_none_or(|archive| archive.bytes() == original)
        && resources
            .iter()
            .all(|resource| resource.unchanged_inverse != Status::Failed)
    {
        Status::ByteIdentical
    } else {
        Status::Failed
    };
    let actual = output.unwrap_or_else(|| {
        Ok(rebuilt
            .as_ref()
            .map_or(original, ArchiveImage::bytes)
            .to_vec())
    });
    let mut failures = Vec::new();
    let actual = match actual {
        Ok(bytes) => Some(bytes),
        Err(error) => {
            failures.push(error.to_string());
            None
        }
    };
    let actual_archive = actual.as_ref().and_then(|bytes| {
        let archive = original_archive.as_ref()?;
        match parse_output(bytes, archive) {
            Ok(archive) => Some(archive),
            Err(error) => {
                failures.push(error.to_string());
                None
            }
        }
    });
    let structure = if actual
        .as_ref()
        .is_some_and(|bytes| bytes.len() == original.len())
        && failures.is_empty()
    {
        Status::Verified
    } else {
        Status::Failed
    };
    for (resource, result) in members.into_iter().zip(&mut resources) {
        let expected = payload(resource, intended, intended_archive.as_ref())?;
        let observed = actual
            .as_ref()
            .map(|bytes| payload(resource, bytes, actual_archive.as_ref()));
        if let (Some(slot), Some(archive)) = (resource.entry, &actual_archive)
            && result.original_sha256 != result.intended_sha256
        {
            let mut prefix = [0; 4];
            let n = expected.len().min(prefix.len());
            prefix[..n].copy_from_slice(&expected[..n]);
            if archive.entries()[slot].first4.to_le_bytes() != prefix {
                result.failures.push(format!(
                    "cached payload word differs from intent at 0x{:x}",
                    0x18 + slot * 0x10
                ));
            }
        }
        compare_views(resource, result, expected, observed);
    }
    let edited: Vec<_> = resources
        .iter()
        .filter(|resource| resource.original_sha256 != resource.intended_sha256)
        .collect();
    let edited_reconstruction = if edited.is_empty() {
        Status::Unobserved
    } else if edited
        .iter()
        .all(|resource| resource.editable_views == Status::Match)
    {
        Status::Verified
    } else {
        Status::Failed
    };
    let unrelated_bytes = if let Some(actual) = &actual {
        if actual.len() != original.len() || intended.len() != original.len() {
            failures.push("output allocation differs from its original file".into());
            Status::Failed
        } else if let Some(offset) = original
            .iter()
            .zip(intended)
            .zip(actual)
            .position(|((old, new), actual)| old == new && new != actual)
        {
            failures.push(format!("unrelated output byte changed at 0x{offset:x}"));
            Status::Failed
        } else {
            Status::ByteIdentical
        }
    } else {
        Status::Unavailable
    };
    let byte_comparison = compare_bytes(intended, actual.as_deref().unwrap_or_default());
    let output_matches_intent = actual.is_some() && byte_comparison.matches();
    if actual.is_some() && !output_matches_intent {
        failures.push("complete output bytes differ from intended reconstruction".into());
    }
    Ok(FileResult {
        source: source.path.clone(),
        original_sha256: source.sha256.clone(),
        intended_sha256: sha256_hex(intended),
        output_sha256: actual.as_ref().map(|bytes| sha256_hex(bytes)),
        structure,
        unchanged_reconstruction,
        edited_reconstruction,
        unrelated_bytes,
        output_matches_intent,
        byte_comparison,
        resources,
        failures,
    })
}

pub fn original(input: &Input) -> Result<Report> {
    let index = catalog::build(input)?;
    let mut files = Vec::new();
    for source in &index.files {
        let original = crate::targets::files::verify_source(&input.source_path(source), source)?;
        files.push(check_file(&index, source, &original, &original, None)?);
    }
    Ok(Report::summarize(
        &index,
        files,
        "qualified-original-inputs",
    ))
}

pub fn output(root: &Path, package_root: &Path) -> Result<Report> {
    let root = fs::canonicalize(root)?;
    if !root.is_dir() {
        return Err(Error::Invalid("verified output must be a directory".into()));
    }
    let package_root = fs::canonicalize(package_root)?;
    let manifest = interchange::load(&package_root)?;
    let files = manifest.map_files(|source, snapshot| {
        let reconstructed = interchange::reconstruct(&package_root, &manifest, source, snapshot)?;
        let actual = interchange::read_member(&root, &source.path, sources::MAX_FILE_BYTES);
        check_file(
            &manifest.index,
            source,
            &reconstructed.original,
            &reconstructed.output,
            Some(actual),
        )
    })?;
    Ok(Report::summarize(
        &manifest.index,
        files,
        "bound-package-output",
    ))
}
