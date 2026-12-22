//! Deterministic accounting of an extracted disc tree, including unresolved data.

use crate::catalog::Source;
use std::collections::BTreeMap;
use std::path::Path;

use serde::Serialize;

use crate::digest::sha256_hex;
use crate::filters::KnownPayload;
use crate::models::{Error, Result};

mod archive;
mod checks;
pub use checks::{Documents, Verification};

/// Qualification policy required for a complete US report.
pub const POLICY: &[u8] = include_bytes!("../../../data/payload-inventory.json");
use crate::original::US_EXECUTABLE_SHA256;

use crate::qualification::derivatives::Exports;

#[derive(Serialize)]
pub struct Report {
    pub schema: &'static str,
    pub build: &'static str,
    pub regional_support: BTreeMap<&'static str, &'static str>,
    pub policy_sha256: String,
    pub disc_membership: DiscMembership,
    pub complete: bool,
    pub verification: Verification,
    pub unresolved_ranges: usize,
    pub verified_text_entries: usize,
    pub blockers: Vec<&'static str>,
    pub files: Vec<FileRecord>,
}

#[derive(Serialize)]
pub struct FileRecord {
    pub path: String,
    pub size: usize,
    pub sha256: String,
    pub status: String,
    pub ranges: Vec<RangeRecord>,
    #[serde(skip_serializing_if = "Option::is_none")]
    pub derived_from: Option<String>,
}

#[derive(Serialize)]
pub struct DiscMembership {
    pub qualification_sha256: String,
    pub release: String,
    pub project_sha256: String,
    pub original_files_match: bool,
    pub expected_files: usize,
    pub matched_files: usize,
    pub expected_emi_entries: usize,
    pub missing_files: Vec<String>,
    pub changed_files: Vec<String>,
    pub additional_files: usize,
    pub unqualified_additional_files: Vec<String>,
}

fn disc_membership(
    records: &BTreeMap<String, FileRecord>,
    unqualified_additional_files: Vec<String>,
) -> Result<DiscMembership> {
    let original = crate::original::disc()?;
    let mut missing_files = Vec::new();
    let mut changed_files = Vec::new();
    let mut matched_files = 0;
    for file in &original.files {
        match records.get(&file.path) {
            None => missing_files.push(file.path.clone()),
            Some(record) if record.size == file.size && record.sha256 == file.sha256 => {
                matched_files += 1;
            }
            Some(_) => changed_files.push(file.path.clone()),
        }
    }
    let present_files = original.files.len() - missing_files.len();
    Ok(DiscMembership {
        qualification_sha256: sha256_hex(crate::original::DISC.as_bytes()),
        release: original.release.clone(),
        project_sha256: original.project_sha256.clone(),
        original_files_match: missing_files.is_empty() && changed_files.is_empty(),
        expected_files: original.files.len(),
        matched_files,
        expected_emi_entries: original
            .files
            .iter()
            .filter_map(|file| file.emi_entries)
            .sum(),
        missing_files,
        changed_files,
        additional_files: records.len() - present_files,
        unqualified_additional_files,
    })
}

#[derive(Serialize)]
pub struct RangeRecord {
    pub offset: usize,
    pub length: usize,
    #[serde(skip_serializing_if = "Option::is_none")]
    pub entry: Option<usize>,
    pub status: &'static str,
    pub evidence: String,
}

fn range(offset: usize, length: usize, status: &'static str, evidence: String) -> RangeRecord {
    RangeRecord {
        offset,
        length,
        entry: None,
        status,
        evidence,
    }
}

fn addresses(values: &[u32]) -> String {
    values
        .iter()
        .map(|address| format!("{address:#x}"))
        .collect::<Vec<_>>()
        .join(", ")
}

/// Account for named original and derivative files under the supplied payload policy.
///
/// # Errors
/// Returns an error for duplicate logical paths, invalid policy, or overlapping classifications.
pub fn report(sources: &[Source<'_>], policy: &[u8]) -> Result<Report> {
    let inventory = KnownPayload::parse(policy)?;
    let policy_sha256 = sha256_hex(policy);
    let inputs = crate::catalog::by_name(sources)?;
    let executable = inputs
        .get("SLUS_004.22")
        .copied()
        .filter(|bytes| sha256_hex(bytes) == US_EXECUTABLE_SHA256);
    let mut records = BTreeMap::new();
    let disc = crate::original::disc()?;
    let originals: BTreeMap<_, _> = disc
        .files
        .iter()
        .map(|file| (file.path.as_str(), file))
        .collect();
    let mut verification = Verification {
        policy_current: policy == POLICY,
        original_bytes: disc.files.iter().map(|file| file.size).sum(),
        ..Default::default()
    };
    let mut exports = Exports::for_disc(disc);
    let mut additional = Vec::new();
    let mut build = "unrecognized";
    let mut text_count = 0;
    for (&logical, &bytes) in &inputs {
        let name = logical.to_owned();
        let path = Path::new(logical);
        let digest = sha256_hex(bytes);
        if name == "SLUS_004.22" && digest == US_EXECUTABLE_SHA256 {
            build = "US SLUS-00422";
        }
        let mut record = FileRecord {
            path: name.clone(),
            size: bytes.len(),
            sha256: digest,
            status: "unresolved".into(),
            ranges: Vec::new(),
            derived_from: None,
        };
        let Some(file) = originals.get(logical) else {
            records.insert(name, record);
            continue;
        };
        if file.size != bytes.len() || file.sha256 != record.sha256 {
            record.ranges.push(range(
                0,
                bytes.len(),
                "unresolved",
                "source differs from original US bytes".into(),
            ));
        } else if let Some(executable) = executable
            && name.ends_with(".STR")
        {
            record.status = "verified-stream".into();
            record.ranges.extend(
                crate::qualification::streams::nontext_ranges(&name, bytes, executable)?
                    .into_iter()
                    .map(|span| {
                        range(
                            span.offset,
                            span.length,
                            "known-nontext",
                            span.evidence.into(),
                        )
                    }),
            );
        } else if let Some(expected) = file.emi_entries {
            match crate::lexagraph::entries(bytes) {
                Err(error) => {
                    record
                        .ranges
                        .push(range(0, bytes.len(), "unresolved", error.to_string()))
                }
                Ok(entries) => {
                    let version = archive::validate(&name, bytes, expected, &entries)?;
                    verification.matched_emi_entries += entries.len();
                    exports.register_archive(file, version, &entries)?;
                    let documents = archive::account(&mut record, bytes, &entries, &inventory)?;
                    verification.check(Source::new(&name, bytes)?, documents);
                    text_count += documents;
                }
            }
        } else if name=="SYSTEM.CNF" && bytes == b"BOOT = cdrom:\\SLUS_004.22;1\r\nTCB = 4\r\nEVENT = 16\r\nSTACK = 0X801FFF00\r\n" {
            record.status="boot-configuration".into();
            record.ranges.push(range(
                0,
                bytes.len(),
                "known-nontext",
                "US boot configuration, CD-ROM executable path, BIOS thread, event and stack fields with CRLF".into(),
            ));
        } else if crate::executable::is_executable(bytes) && crate::executable::supports(bytes) {
            match crate::executable::extract(path, bytes) {
                Ok(document) => {
                    let textures = inventory.archive_context(bytes)?;
                    verification.check(Source::new(&name, bytes)?, 1);
                    let mut spans = Vec::new();
                    for text in &document.strings {
                        let verified = !text.references.is_empty() && !text.consumers.is_empty();
                        spans.push(range(
                            text.file_offset,
                            text.capacity,
                            if verified { "known-text" } else { "unresolved" },
                            format!(
                                "US executable reference sites {:?}, codec {}, consumers {}, output {:?}",
                                text.references, text.codec.as_str(), addresses(&text.consumers), text.output
                            ),
                        ));
                    }
                    spans.extend(
                        crate::original::executable_nontext_ranges(
                            bytes,
                            textures.executable_ranges(),
                            &document.strings,
                        )
                        .into_iter()
                        .map(|field| {
                            range(
                                field.offset,
                                field.length,
                                "known-nontext",
                                field.evidence.into(),
                            )
                        }),
                    );
                    spans.sort_by_key(|span| span.offset);
                    let mut cursor = 0;
                    for span in spans {
                        let Some(end) = span.offset.checked_add(span.length) else {
                            return Err(Error::invalid("executable extent overflow".into()));
                        };
                        if span.offset < cursor || end > bytes.len() {
                            return Err(Error::invalid(
                                "executable coverage ranges overlap or exceed the source".into(),
                            ));
                        }
                        if span.offset > cursor {
                            record.ranges.push(range(
                                cursor,
                                span.offset - cursor,
                                "unresolved",
                                "executable ranges outside the supported ASCII consumers".into(),
                            ));
                        }
                        cursor = end;
                        record.ranges.push(span);
                    }
                    if cursor < bytes.len() {
                        record.ranges.push(range(
                            cursor,
                            bytes.len() - cursor,
                            "unresolved",
                            "remaining executable consumers unverified".into(),
                        ));
                    }
                    record.status = if record.ranges.iter().any(|span| span.status == "unresolved") {
                        "partially-verified-executable"
                    } else {
                        "verified-executable"
                    }.into();
                }
                Err(error) => {
                    record
                        .ranges
                        .push(range(0, bytes.len(), "unresolved", error.to_string()))
                }
            }
        } else {
            record.ranges.push(range(
                0,
                bytes.len(),
                "unresolved",
                "file consumer and text-bearing ranges unverified".into(),
            ));
        }
        if file.size == bytes.len() && file.sha256 == record.sha256 {
            verification.account(&record)?;
        }
        records.insert(name, record);
    }
    for record in records.values_mut() {
        if !originals.contains_key(record.path.as_str()) && !exports.account(record) {
            additional.push(record.path.clone());
        }
    }
    let disc_membership = disc_membership(&records, additional)?;
    let files: Vec<_> = records.into_values().collect();
    let unresolved_ranges = files
        .iter()
        .flat_map(|file| &file.ranges)
        .filter(|range| range.status == "unresolved")
        .count();
    let blockers = verification.blockers(&disc_membership, unresolved_ranges);
    let complete = blockers.is_empty();
    Ok(Report {
        schema: "bof3.text-coverage/v1",
        build,
        regional_support: BTreeMap::from([
            (
                "US",
                if complete {
                    "complete"
                } else {
                    "partial; see blockers"
                },
            ),
            ("EU", "unverified"),
            ("JP", "unverified"),
        ]),
        policy_sha256,
        disc_membership,
        complete,
        verification,
        unresolved_ranges,
        verified_text_entries: text_count,
        blockers,
        files,
    })
}
