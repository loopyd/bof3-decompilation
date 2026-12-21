use std::collections::{BTreeMap, BTreeSet};

use serde::Serialize;
use serde_json::{Value, json};

use crate::{
    catalog::{self, Index, Resource},
    digest::sha256_hex,
    targets::sources,
};

#[derive(Serialize)]
pub struct Coverage {
    pub blockers: Vec<Blocker>,
    pub categories: Vec<CategoryCoverage>,
    pub full_support: bool,
    pub interpretation_sha256: String,
    pub logical: LogicalCoverage,
    pub physical: PhysicalCoverage,
    pub release: String,
    pub runtime: RuntimeCoverage,
    pub schema: &'static str,
    pub unresolved_dependencies: Vec<DependencyGroup>,
    pub unresolved_dependency_count: usize,
}

#[derive(Serialize)]
pub struct Blocker {
    pub count: usize,
    pub reason: &'static str,
}

#[derive(Serialize)]
pub struct CategoryCoverage {
    pub disposition: &'static str,
    pub evidence: &'static str,
    pub id: String,
    pub logical_record_count: usize,
    pub logical_records: Vec<String>,
    pub physical_resource_count: usize,
    pub physical_resources: Vec<String>,
}

#[derive(Serialize)]
pub struct PhysicalCoverage {
    pub bytes: u64,
    pub emi_entries: usize,
    pub files: usize,
    pub framing_bytes: u64,
    pub inventoried_bytes: u64,
    pub inventory_matches_qualification: bool,
    pub inventory_sha256: String,
    pub payload_bytes: u64,
    pub qualified_corpus_bytes: Option<u64>,
    pub qualified_original_corpus: bool,
    pub ranges: Vec<FileCoverage>,
    #[serde(skip_serializing_if = "Option::is_none")]
    pub regional_screen_check: Option<Value>,
    pub resources: usize,
    pub scope: &'static str,
    #[serde(skip_serializing_if = "Option::is_none")]
    pub streams: Option<Vec<Value>>,
}

#[derive(Serialize)]
pub struct FileCoverage {
    pub framing_bytes: u64,
    pub inventoried_bytes: u64,
    pub payload_bytes: u64,
    pub payloads: Vec<PayloadCoverage>,
    pub preserved_framing: Vec<Framing>,
    #[serde(serialize_with = "source_fields")]
    pub source: sources::SourceFile,
}

fn source_fields<S: serde::Serializer>(
    file: &sources::SourceFile,
    serializer: S,
) -> Result<S::Ok, S::Error> {
    use serde::ser::SerializeStruct;
    let mut fields = serializer.serialize_struct("SourceFile", 4)?;
    fields.serialize_field("emi_entries", &file.emi_entries)?;
    fields.serialize_field("path", &file.path)?;
    fields.serialize_field("sha256", &file.sha256)?;
    fields.serialize_field("size", &file.size)?;
    fields.end()
}

#[derive(Serialize)]
pub struct PayloadCoverage {
    pub decode: String,
    pub entry: Option<usize>,
    pub evidence: Vec<String>,
    pub evidence_status: String,
    pub findings: Vec<String>,
    pub id: String,
    pub kind: String,
    pub offset: u64,
    pub pack: String,
    pub sha256: String,
    pub size: u64,
    pub storage: String,
}

#[derive(Serialize)]
pub struct Framing {
    pub kind: &'static str,
    pub offset: u64,
    pub size: u64,
}

#[derive(Serialize)]
pub struct LogicalCoverage {
    pub area_surface_sources: usize,
    pub audio_owned_container_bytes: u64,
    pub audio_owned_containers: usize,
    pub broken_references: Vec<String>,
    pub capture_only: Vec<String>,
    pub complete: bool,
    pub decoded_compressed_banks: usize,
    pub decoded_resident_programs: usize,
    pub dependency_count: usize,
    pub graph_matches_catalog: bool,
    pub palette_banks: usize,
    pub ranges: Vec<LogicalRange>,
    pub raw_uploads: usize,
    pub record_byte_accounting: &'static str,
    pub record_kinds: Vec<RecordCount>,
    pub records: usize,
    pub resident_animation_banks: usize,
    pub resident_menu_symbols: usize,
    pub save_icon_sources: usize,
    pub sprite_banks: usize,
    pub unclassified: Vec<String>,
    pub unknown_sources: Vec<String>,
    pub unresolved_resident_programs: usize,
    pub unsupported_decoding: Vec<String>,
    pub unsupported_packing: Vec<String>,
}

#[derive(Serialize)]
pub struct RecordCount {
    pub kind: String,
    pub records: usize,
}

#[derive(Serialize)]
pub struct LogicalRange {
    pub coordinate_source_sha256: String,
    pub coordinate_space: catalog::CoordinateSpace,
    pub decode: String,
    pub evidence: Vec<String>,
    pub evidence_status: String,
    pub id: String,
    pub kind: String,
    pub offset: usize,
    pub pack: String,
    pub parent: String,
    pub sha256: String,
    pub size: usize,
}

impl From<&catalog::Record> for LogicalRange {
    fn from(r: &catalog::Record) -> Self {
        Self {
            coordinate_source_sha256: r.coordinate_source_sha256.clone(),
            coordinate_space: r.coordinate_space,
            decode: r.decode.clone(),
            evidence: r.evidence.clone(),
            evidence_status: r.evidence_status.clone(),
            id: r.id.clone(),
            kind: r.kind.clone(),
            offset: r.offset,
            pack: r.pack.clone(),
            parent: r.parent.clone(),
            sha256: r.sha256.clone(),
            size: r.size,
        }
    }
}

#[derive(Serialize)]
pub struct DependencyGroup {
    pub kind: String,
    pub reason: String,
    pub resources: Vec<String>,
    pub status: String,
    pub target: Option<String>,
}

#[derive(Serialize)]
pub struct RuntimeCoverage {
    pub consumer_families: Vec<ConsumerFamily>,
    pub evidence_source: &'static str,
    pub observations: Vec<super::runtime::ObservedResource>,
    pub required: bool,
    pub status: &'static str,
}

#[derive(Serialize)]
pub struct ConsumerFamily {
    pub family: String,
    pub kind: String,
    pub status: &'static str,
    pub storage: String,
}

fn physical(index: &Index) -> PhysicalCoverage {
    let mut sources = BTreeMap::<_, Vec<_>>::new();
    for r in &index.resources {
        sources.entry(r.source.as_str()).or_default().push(r);
    }
    let mut valid = true;
    let mut entries = 0;
    let mut files = Vec::new();
    let mut payload_total = 0_u64;
    let mut framing_total = 0_u64;
    for file in &index.files {
        let mut parts = sources.remove(file.path.as_str()).unwrap_or_default();
        let mut cursor = 0;
        let mut gaps = Vec::new();
        let mut ranges = Vec::new();
        parts.sort_by_key(|r| r.offset);
        let mut layout_ok = parts.len() == file.emi_entries.unwrap_or(1);
        let mut payload_bytes = 0;
        let mut framing_bytes = 0;
        for (slot, r) in parts.iter().enumerate() {
            let end = r.offset.checked_add(r.size);
            layout_ok &= r.entry == file.emi_entries.map(|_| slot)
                && r.size > 0
                && cursor <= r.offset
                && end.is_some_and(|value| value <= file.size);
            let end = end.unwrap_or(u64::MAX);
            payload_bytes += end.min(file.size).saturating_sub(cursor.max(r.offset));
            if cursor < r.offset {
                framing_bytes += r.offset - cursor;
                gaps.push(Framing {
                    offset: cursor,
                    size: r.offset - cursor,
                    kind: if cursor == 0 && r.offset == 2048 {
                        "emi-header"
                    } else {
                        "alignment-gap"
                    },
                });
            }
            cursor = cursor.max(end);
            entries += usize::from(r.entry.is_some());
            ranges.push(PayloadCoverage {
                id: r.id.clone(),
                entry: r.entry,
                offset: r.offset,
                size: r.size,
                sha256: r.sha256.clone(),
                kind: r.kind.clone(),
                storage: r.storage.clone(),
                decode: r.decode.clone(),
                pack: r.pack.clone(),
                evidence_status: r.evidence_status.clone(),
                evidence: r.evidence.clone(),
                findings: r.findings.clone(),
            });
        }
        if cursor < file.size {
            framing_bytes += file.size - cursor;
            gaps.push(Framing {
                offset: cursor,
                size: file.size - cursor,
                kind: "trailing-allocation",
            });
        }
        if !layout_ok {
            gaps.clear();
            framing_bytes = 0;
        }
        let inventoried = payload_bytes + framing_bytes;
        valid &= layout_ok && inventoried == file.size;
        payload_total = payload_total.saturating_add(payload_bytes);
        framing_total = framing_total.saturating_add(framing_bytes);
        files.push(FileCoverage {
            source: file.clone(),
            payloads: ranges,
            preserved_framing: gaps,
            payload_bytes,
            framing_bytes,
            inventoried_bytes: inventoried,
        });
    }
    let qualification = sources::qualification().ok();
    let corpus_bytes = qualification
        .as_ref()
        .map(|q| q.files.iter().map(|f| f.size).sum::<u64>());
    let qualified = qualification.is_some_and(|original| {
        original.release == index.release
            && !index.files.is_empty()
            && if index.is_tree {
                original.files == index.files
            } else {
                index.files.len() == 1 && original.files.contains(&index.files[0])
            }
    });
    let identity = serde_json::to_vec(&index.files)
        .is_ok_and(|bytes| sha256_hex(&bytes) == index.inventory_sha256);
    let bytes = index
        .files
        .iter()
        .map(|f| f.size)
        .try_fold(0, u64::checked_add);
    let complete = valid && bytes.is_some() && sources.is_empty() && identity && qualified;
    let mut report = PhysicalCoverage {
        bytes: bytes.unwrap_or(u64::MAX),
        emi_entries: entries,
        files: index.files.len(),
        framing_bytes: framing_total,
        inventoried_bytes: payload_total.saturating_add(framing_total),
        inventory_matches_qualification: complete,
        inventory_sha256: index.inventory_sha256.clone(),
        payload_bytes: payload_total,
        qualified_corpus_bytes: corpus_bytes,
        qualified_original_corpus: complete && index.is_tree,
        ranges: files,
        regional_screen_check: None,
        resources: index.resources.len(),
        scope: if index.is_tree {
            "corpus"
        } else {
            "single-file"
        },
        streams: None,
    };
    if complete && index.is_tree {
        let named = index
            .files
            .iter()
            .filter(|file| file.path.rsplit('/').next() == Some("WARNING.EMI"))
            .count();
        let frames = index
            .resources
            .iter()
            .filter(|r| r.entry.is_some() && r.size == 320 * 240 * 2)
            .count();
        report.regional_screen_check = Some(json!({
            "category":"system-screen",
            "comparison":"EU WARNING.EMI entry 0, raw 320x240 PSX color words",
            "source":"docs/specs/bof3-eu/02-disc-emi-containers.md",
            "matching_names":named,"matching_entry_lengths":frames,
            "disposition":if named==0 && frames==0 {"absent-as-described"} else {"unresolved"},
            "scope":"SYSTEM.CNF starts SLUS. The initial path calls LOGO.EXE, clears VRAM, then requests FIRST, GAME and DEMO. Reset resumes at FIRST. The US loader and draw paths contain no WARNING.EMI request.",
            "boot_evidence":["SLUS 0x8014AAC8, 0x8014AEE0, 0x8014EAB4 and 0x8014EC64","LOGO 0x801CEDFC","GAME#1 0x801D0C04 and 0x801D0CA0"]
        }));
        report.streams = Some(
            index
                .resources
                .iter()
                .filter_map(|r| {
                    r.stream
                        .as_ref()
                        .map(|s| json!({"source":r.source,"sector_size":2336,"inventory":s}))
                })
                .collect(),
        );
    }
    report
}

#[derive(Default)]
struct CoverageGaps<'a> {
    unknown: Vec<&'a str>,
    incomplete: Vec<&'a str>,
    unsupported: Vec<&'a str>,
    capture: Vec<&'a str>,
    unclassified: Vec<&'a str>,
    broken: Vec<&'a str>,
}

impl<'a> CoverageGaps<'a> {
    fn physical(&mut self, r: &'a Resource) {
        let unknown_treatment = r.treatment().is_none();
        let owner_qualified = r.evidence_status == "owner-qualified";
        if (!owner_qualified && r.categories.is_empty())
            || r.categories.iter().any(|c| c == "unclassified-graphics")
        {
            self.unclassified.push(&r.id);
        }
        if owner_qualified {
            if unknown_treatment {
                self.unknown.push(&r.id);
            }
            return;
        }
        if r.kind.starts_with("unresolved-") || r.storage == "opaque" {
            self.unknown.push(&r.id);
        }
        if !r.decode.ends_with("-verified") {
            self.incomplete.push(&r.id);
        }
        if unknown_treatment || !r.pack.ends_with("-verified") {
            self.unsupported.push(&r.id);
        }
    }

    fn blocks(&self) -> Vec<(&'static str, usize)> {
        [
            ("unknown-source", self.unknown.len()),
            ("unsupported-decoding", self.incomplete.len()),
            ("unsupported-packing", self.unsupported.len()),
            ("capture-only", self.capture.len()),
            ("unclassified-graphics", self.unclassified.len()),
            ("missing-reference", self.broken.len()),
        ]
        .into_iter()
        .filter(|(_, n)| *n > 0)
        .collect()
    }
}

/// Summarize an index. Use a freshly built or loaded index for authoritative totals.
/// Counters saturate on malformed input and overflow prevents full support.
pub fn coverage(index: &Index) -> Coverage {
    let inventory = physical(index);
    let mut issues = CoverageGaps::default();
    let mut physical_roles = BTreeMap::<&str, BTreeSet<&str>>::new();
    let mut logical_roles = BTreeMap::<&str, BTreeSet<&str>>::new();
    let mut counts = BTreeMap::<&str, usize>::new();
    let mut records = Vec::with_capacity(index.records.len());
    let mut identities = BTreeSet::new();
    let mut parents = BTreeMap::new();
    for r in &index.resources {
        parents.insert(r.id.as_str(), r);
        if !identities.insert(r.id.as_str()) {
            issues.broken.push(&r.id);
        }
        issues.physical(r);
        for name in &r.categories {
            physical_roles.entry(name).or_default().insert(&r.id);
        }
    }
    for r in &index.records {
        let parent = parents.get(r.parent.as_str());
        if !identities.insert(r.id.as_str())
            || !parent.is_some_and(|p| p.source == r.source && p.entry == r.entry)
        {
            issues.broken.push(&r.id);
        }
        if r.categories.is_empty() || r.categories.iter().any(|c| c == "unclassified-graphics") {
            issues.unclassified.push(&r.id);
        }
        if !r.decode.ends_with("-verified") {
            issues.incomplete.push(&r.id);
        }
        let supported = if r.pack == "parent-package-controls-edits" {
            parent.is_some_and(|p| p.treatment() == Some(catalog::Treatment::Editable))
        } else {
            r.pack.ends_with("-verified")
        };
        if !supported {
            issues.unsupported.push(&r.id);
        }
        for name in &r.categories {
            logical_roles.entry(name).or_default().insert(&r.id);
        }
        *counts.entry(&r.kind).or_default() += 1;
        records.push(LogicalRange::from(r));
    }
    let mut missing = BTreeMap::new();
    let mut unresolved = 0;
    let mut dependency_count = 0;
    for (id, kind, storage, status, dependencies, uses) in index
        .resources
        .iter()
        .map(|r| {
            (
                &r.id,
                &r.kind,
                &r.storage,
                &r.evidence_status,
                &r.dependencies,
                &r.uses,
            )
        })
        .chain(index.records.iter().map(|r| {
            (
                &r.id,
                &r.kind,
                &r.storage,
                &r.evidence_status,
                &r.dependencies,
                &r.uses,
            )
        }))
    {
        if dependencies
            .iter()
            .any(|edge| edge.status == "capture-only")
            || [storage, status]
                .iter()
                .any(|s| s.contains("capture") || s.contains("runtime-only"))
        {
            issues.capture.push(id);
        }
        if uses
            .iter()
            .any(|u| u.starts_with(sources::RELEASE) && !identities.contains(u.as_str()))
        {
            issues.broken.push(id);
        }
        dependency_count += dependencies.len();
        for edge in dependencies {
            let target = edge.target.as_deref();
            let absent =
                !(target.is_some_and(|t| identities.contains(t)) || edge.external_owner(kind));
            if absent {
                issues.broken.push(id);
            }
            if absent || edge.status != "verified" || edge.reason.is_empty() {
                unresolved += 1;
                let key = (
                    edge.kind.as_str(),
                    edge.status.as_str(),
                    target,
                    edge.reason.as_str(),
                );
                missing
                    .entry(key)
                    .or_insert_with(Vec::new)
                    .push(id.as_str());
            }
        }
    }
    issues.broken.sort_unstable();
    issues.broken.dedup();
    let graph_matches = index.graph_matches();
    let classified = inventory.qualified_original_corpus
        && graph_matches
        && !records.is_empty()
        && issues.unknown.is_empty()
        && issues.unclassified.is_empty();
    let mut categories = Vec::new();
    let mut unknown_roles = 0;
    let mut consumers = Vec::new();
    let observations = super::runtime::observations(index);
    for category in catalog::categories() {
        let role = category.id.as_str();
        let physical = physical_roles.remove(role).unwrap_or_default();
        let logical = logical_roles.remove(role).unwrap_or_default();
        let present = !physical.is_empty() || !logical.is_empty();
        let unclassified = role == "unclassified-graphics";
        let (disposition, evidence) = match (unclassified, present) {
            (true, true) => ("unresolved", "These members have no qualified game role."),
            (true, false) if classified => (
                "empty",
                "The qualified US catalog accounts for all graphics. No physical or logical graphics ID lacks a category.",
            ),
            (false, true) => (
                "present",
                "See the qualified member IDs and their individual evidence.",
            ),
            _ => {
                unknown_roles += usize::from(!unclassified);
                (
                    "unknown",
                    "No identified member in this input. Absence has not been established.",
                )
            }
        };
        if present && !unclassified {
            let mut formats = BTreeMap::new();
            for r in index
                .resources
                .iter()
                .filter(|r| physical.contains(r.id.as_str()))
            {
                let observed = observations
                    .iter()
                    .any(|o| o.family == role && o.resource == r.id);
                *formats
                    .entry((r.storage.as_str(), r.kind.as_str()))
                    .or_default() |= observed;
            }
            if formats.is_empty() {
                formats.insert(("unknown", "logical-only"), false);
            }
            for ((storage, kind), observed) in formats {
                consumers.push(ConsumerFamily {
                    family: role.to_owned(),
                    storage: storage.to_owned(),
                    kind: kind.to_owned(),
                    status: if observed { "partial" } else { "unobserved" },
                });
            }
        }
        categories.push(CategoryCoverage {
            id: category.id,
            disposition,
            evidence,
            physical_resource_count: physical.len(),
            logical_record_count: logical.len(),
            physical_resources: physical.into_iter().map(str::to_owned).collect(),
            logical_records: logical.into_iter().map(str::to_owned).collect(),
        });
    }
    unknown_roles += physical_roles.len() + logical_roles.len();
    let mut blockers = issues.blocks();
    for (reason, n) in [
        ("catalog-graph-changed", usize::from(!graph_matches)),
        (
            "incomplete-original-corpus",
            usize::from(!inventory.qualified_original_corpus),
        ),
        ("unresolved-category", unknown_roles),
        ("unresolved-dependency", unresolved),
        ("logical-inventory-missing", usize::from(records.is_empty())),
    ] {
        if n != 0 {
            blockers.push((reason, n));
        }
    }
    let own = |ids: Vec<&str>| ids.into_iter().map(str::to_owned).collect::<Vec<_>>();
    let resources = &index.resources;
    let residents = resources
        .iter()
        .filter_map(|r| r.resident_animation.as_ref());
    let audio = resources
        .iter()
        .filter(|r| r.kind == "audio-owned-container");
    let audio_bytes = audio.clone().map(|r| r.size).try_fold(0, u64::checked_add);
    let decoded = residents
        .clone()
        .map(|i| i.decoded_programs)
        .try_fold(0, usize::checked_add);
    let symbols = residents
        .clone()
        .map(|i| i.menu_symbols)
        .try_fold(0, usize::checked_add);
    let unresolved_programs = residents
        .clone()
        .map(|i| i.unresolved_programs)
        .try_fold(0, usize::checked_add);
    let overflows = [
        audio_bytes.is_none(),
        decoded.is_none(),
        symbols.is_none(),
        unresolved_programs.is_none(),
    ]
    .into_iter()
    .filter(|overflow| *overflow)
    .count();
    if overflows != 0 {
        blockers.push(("logical-counter-overflow", overflows));
    }
    let full_support = blockers.is_empty();
    Coverage {
        schema: "bof3.textures-coverage/v6",
        release: index.release.clone(),
        interpretation_sha256: index.interpretation_sha256.clone(),
        full_support,
        blockers: blockers
            .into_iter()
            .map(|(reason, count)| Blocker { count, reason })
            .collect(),
        logical: LogicalCoverage {
            complete: full_support,
            records: records.len(),
            ranges: records,
            graph_matches_catalog: graph_matches,
            dependency_count,
            record_kinds: counts
                .into_iter()
                .map(|(kind, records)| RecordCount {
                    kind: kind.to_owned(),
                    records,
                })
                .collect(),
            record_byte_accounting: "Logical ranges may overlap. Only the physical file inventory counts source bytes.",
            audio_owned_containers: audio.count(),
            audio_owned_container_bytes: audio_bytes.unwrap_or(u64::MAX),
            raw_uploads: resources.iter().filter(|r| r.upload.is_some()).count(),
            palette_banks: resources
                .iter()
                .filter(|r| r.palette_upload.is_some())
                .count(),
            decoded_compressed_banks: resources.iter().filter(|r| r.bank.is_some()).count(),
            sprite_banks: resources.iter().filter(|r| r.sprite_bank.is_some()).count(),
            resident_animation_banks: residents.count(),
            area_surface_sources: resources
                .iter()
                .filter(|r| r.area_surface.is_some())
                .count(),
            decoded_resident_programs: decoded.unwrap_or(usize::MAX),
            resident_menu_symbols: symbols.unwrap_or(usize::MAX),
            unresolved_resident_programs: unresolved_programs.unwrap_or(usize::MAX),
            save_icon_sources: resources.iter().filter(|r| r.save_icon.is_some()).count(),
            unknown_sources: own(issues.unknown),
            capture_only: own(issues.capture),
            unclassified: own(issues.unclassified),
            unsupported_packing: own(issues.unsupported),
            unsupported_decoding: own(issues.incomplete),
            broken_references: own(issues.broken),
        },
        physical: inventory,
        categories,
        unresolved_dependency_count: unresolved,
        unresolved_dependencies: missing
            .into_iter()
            .map(
                |((kind, status, target, reason), resources)| DependencyGroup {
                    kind: kind.to_owned(),
                    status: status.to_owned(),
                    target: target.map(str::to_owned),
                    reason: reason.to_owned(),
                    resources: own(resources),
                },
            )
            .collect(),
        runtime: RuntimeCoverage {
            status: if observations.is_empty() {
                "unobserved"
            } else {
                "partial"
            },
            evidence_source: "Bounded US runs on PCSX-Redux e9bc163f2eb51791e1f9617ba8392fa0edce91e2aeccb39e1635c4161d8e7e86 with SCPH-5501. These prior observations apply only to the listed original and edited archives.",
            required: false,
            consumer_families: consumers,
            observations,
        },
    }
}
