use super::{ByteComparison, ByteCounts, Coverage};
use crate::catalog::Index;
use serde::Serialize;

#[derive(Clone, Copy, Debug, PartialEq, Eq, Serialize)]
#[serde(rename_all = "kebab-case")]
pub enum Status {
    ByteIdentical,
    Delegated,
    Failed,
    FixedByteIdentical,
    Match,
    NotRun,
    Partial,
    PartialUnresolvedPrograms,
    PreservedByteIdentical,
    Unavailable,
    Unobserved,
    Unresolved,
    Unsupported,
    Verified,
}

#[derive(Serialize)]
pub struct Report {
    pub byte_checks_passed: bool,
    pub byte_comparison: ByteCounts,
    pub complete: bool,
    pub coverage: Coverage,
    pub decode: DecodeReport,
    pub dependencies: Dependencies,
    pub edited_reconstruction: Check,
    pub files: Vec<FileResult>,
    pub interpretation_sha256: String,
    pub inventory_sha256: String,
    pub release: String,
    pub runtime: Check,
    pub schema: &'static str,
    pub scope: &'static str,
    pub structure: Check,
    pub unchanged_reconstruction: Check,
    pub unrelated_bytes: Check,
    pub visual_review: Check,
}

#[derive(Serialize)]
pub struct Check {
    #[serde(skip_serializing_if = "Option::is_none")]
    pub required: Option<bool>,
    #[serde(skip_serializing_if = "Option::is_none")]
    pub scope: Option<&'static str>,
    pub status: Status,
}

impl Check {
    fn scoped(status: Status, scope: &'static str) -> Self {
        Self {
            status,
            scope: Some(scope),
            required: None,
        }
    }
}

#[derive(Serialize)]
pub struct Dependencies {
    pub details: &'static str,
    pub missing_count: usize,
    pub status: Status,
}

#[derive(Serialize)]
pub struct DecodeReport {
    pub delegated_resources: usize,
    pub partial_resources: usize,
    pub preserved_resources: usize,
    pub scope: &'static str,
    pub status: Status,
    pub unsupported_resources: usize,
    pub verified_resources: usize,
}

#[derive(Serialize)]
pub struct FileResult {
    pub byte_comparison: ByteComparison,
    pub edited_reconstruction: Status,
    pub failures: Vec<String>,
    pub intended_sha256: String,
    pub original_sha256: String,
    pub output_matches_intent: bool,
    pub output_sha256: Option<String>,
    pub resources: Vec<ResourceResult>,
    pub source: String,
    pub structure: Status,
    pub unchanged_reconstruction: Status,
    pub unrelated_bytes: Status,
}

#[derive(Serialize)]
pub struct ResourceResult {
    pub decode: Status,
    pub editable_views: Status,
    pub failures: Vec<String>,
    pub intended_sha256: String,
    pub original_sha256: String,
    pub output_sha256: Option<String>,
    pub resource: String,
    pub unchanged_inverse: Status,
}

impl ResourceResult {
    pub fn complete(&self) -> bool {
        self.failures.is_empty()
            && matches!(
                (self.decode, self.unchanged_inverse, self.editable_views),
                (Status::Verified, Status::ByteIdentical, Status::Match)
                    | (
                        Status::Verified | Status::Delegated,
                        Status::PreservedByteIdentical,
                        Status::FixedByteIdentical
                    )
            )
    }
}

impl DecodeReport {
    fn summarize(files: &[FileResult]) -> Self {
        let resources = || files.iter().flat_map(|f| &f.resources);
        let status =
            if resources().any(|r| matches!(r.decode, Status::Failed | Status::Unavailable)) {
                Status::Failed
            } else if resources().any(|r| !r.complete()) {
                Status::Partial
            } else {
                Status::Verified
            };
        let count = |target| resources().filter(|r| r.decode == target).count();
        Self {
            delegated_resources: count(Status::Delegated),
            partial_resources: count(Status::PartialUnresolvedPrograms),
            preserved_resources: resources()
                .filter(|r| r.editable_views == Status::FixedByteIdentical)
                .count(),
            scope: "source words, palettes, bank bytes, image index planes and parsed records; no rendered appearance",
            status,
            unsupported_resources: count(Status::Unsupported),
            verified_resources: count(Status::Verified),
        }
    }
}

impl Report {
    pub(super) fn summarize(index: &Index, files: Vec<FileResult>, scope: &'static str) -> Self {
        let coverage = super::coverage(index);
        let mut byte_comparison = ByteCounts::default();
        for file in &files {
            byte_comparison.add(&file.byte_comparison);
        }
        let structure = files.iter().all(|f| f.structure == Status::Verified);
        let unchanged = files
            .iter()
            .all(|f| f.unchanged_reconstruction == Status::ByteIdentical);
        let unrelated = files
            .iter()
            .all(|f| f.unrelated_bytes == Status::ByteIdentical);
        let edited = if files
            .iter()
            .any(|f| f.edited_reconstruction == Status::Failed)
        {
            Status::Failed
        } else if files
            .iter()
            .any(|f| f.edited_reconstruction == Status::Verified)
        {
            Status::Verified
        } else {
            Status::Unobserved
        };
        let byte_checks_passed = coverage.physical.inventory_matches_qualification
            && coverage.physical.inventoried_bytes == byte_comparison.total_bytes as u64
            && byte_comparison.matches()
            && structure
            && unchanged
            && unrelated
            && edited != Status::Failed
            && files.iter().all(|file| {
                file.output_matches_intent && file.resources.iter().all(|r| r.failures.is_empty())
            });
        let decode = DecodeReport::summarize(&files);
        let resolved = coverage.unresolved_dependency_count == 0;
        let complete = byte_checks_passed
            && resolved
            && decode.status == Status::Verified
            && coverage.full_support;
        Self {
            schema: "bof3.textures-verification/v5",
            release: index.release.clone(),
            inventory_sha256: index.inventory_sha256.clone(),
            interpretation_sha256: index.interpretation_sha256.clone(),
            scope,
            complete,
            byte_checks_passed,
            byte_comparison,
            structure: Check {
                status: if structure {
                    Status::Verified
                } else {
                    Status::Failed
                },
                scope: None,
                required: None,
            },
            dependencies: Dependencies {
                status: if resolved {
                    Status::Verified
                } else {
                    Status::Unresolved
                },
                missing_count: coverage.unresolved_dependency_count,
                details: "coverage.unresolved_dependencies",
            },
            decode,
            unchanged_reconstruction: Check::scoped(
                if unchanged {
                    Status::ByteIdentical
                } else {
                    Status::Failed
                },
                "Rebuilt editable views and checked fixed bytes against their original source identities.",
            ),
            edited_reconstruction: Check::scoped(
                edited,
                "intended edited source views decoded independently from actual output",
            ),
            unrelated_bytes: Check::scoped(
                if unrelated {
                    Status::ByteIdentical
                } else {
                    Status::Failed
                },
                "every file byte outside the original-to-intended change positions, including headers and gaps",
            ),
            visual_review: Check::scoped(
                Status::NotRun,
                "Record offline comparisons separately from automated results.",
            ),
            runtime: Check {
                required: Some(false),
                ..Check::scoped(
                    Status::Unobserved,
                    "This command checks file bytes. Prior scoped observations are listed in coverage.runtime.",
                )
            },
            files,
            coverage,
        }
    }
}
