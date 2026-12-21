use std::collections::{BTreeMap, BTreeSet};

use serde::Serialize;
use serde_json::{Value, json};

use crate::{
    catalog::{self, Index, Resource},
    digest::sha256_hex,
    sources,
};

fn physical(index: &Index) -> Value {
    let mut sources = BTreeMap::<_, Vec<_>>::new();
    for r in &index.resources {
        sources.entry(r.source.as_str()).or_default().push(r);
    }
    let mut valid = true;
    let mut entries = 0;
    let mut files = Vec::new();
    let mut payload_total = 0;
    let mut framing_total = 0;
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
            let end = r.offset.saturating_add(r.size);
            layout_ok &= r.entry == file.emi_entries.map(|_| slot)
                && r.size > 0
                && cursor <= r.offset
                && end <= file.size;
            payload_bytes += end.min(file.size).saturating_sub(cursor.max(r.offset));
            if cursor < r.offset {
                framing_bytes += r.offset - cursor;
                gaps.push(json!({"offset":cursor,"size":r.offset-cursor,"kind":if cursor==0 && r.offset==2048 {"emi-header"} else {"alignment-gap"} }));
            }
            cursor = cursor.max(end);
            entries += usize::from(r.entry.is_some());
            ranges.push(json!({
                "id":r.id,"entry":r.entry,"offset":r.offset,"size":r.size,"sha256":r.sha256,
                "kind":r.kind,"storage":r.storage,"decode":r.decode,"pack":r.pack,
                "evidence_status":r.evidence_status,"evidence":r.evidence,"findings":r.findings,
            }));
        }
        if cursor < file.size {
            framing_bytes += file.size - cursor;
            gaps.push(
                json!({"offset":cursor,"size":file.size-cursor,"kind":"trailing-allocation"}),
            );
        }
        if !layout_ok {
            gaps.clear();
            framing_bytes = 0;
        }
        let inventoried = payload_bytes + framing_bytes;
        valid &= layout_ok && inventoried == file.size;
        payload_total += payload_bytes;
        framing_total += framing_bytes;
        files.push(json!({
            "source":file,"payloads":ranges,"preserved_framing":gaps,
            "payload_bytes":payload_bytes,"framing_bytes":framing_bytes,
            "inventoried_bytes":inventoried
        }));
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
    let complete = valid && sources.is_empty() && identity && qualified;
    let mut report = json!({
        "resources":index.resources.len(),"files":index.files.len(),"emi_entries":entries,
        "scope":if index.is_tree {"corpus"} else {"single-file"},
        "qualified_corpus_bytes":corpus_bytes,"bytes":index.files.iter().map(|f|f.size).sum::<u64>(),
        "payload_bytes":payload_total,"framing_bytes":framing_total,
        "inventoried_bytes":payload_total + framing_total,
        "qualified_original_corpus":complete && index.is_tree,
        "inventory_matches_qualification":complete,"inventory_sha256":index.inventory_sha256,
    });
    report["ranges"] = Value::Array(files);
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
        report["regional_screen_check"] = json!({
            "category":"system-screen",
            "comparison":"EU WARNING.EMI entry 0, raw 320x240 PSX color words",
            "source":"docs/specs/bof3-eu/02-disc-emi-containers.md",
            "matching_names":named,"matching_entry_lengths":frames,
            "disposition":if named==0 && frames==0 {"absent-as-described"} else {"unresolved"},
            "scope":"SYSTEM.CNF starts SLUS. The initial path calls LOGO.EXE, clears VRAM, then requests FIRST, GAME and DEMO. Reset resumes at FIRST. The US loader and draw paths contain no WARNING.EMI request.",
            "boot_evidence":["SLUS 0x8014AAC8, 0x8014AEE0, 0x8014EAB4 and 0x8014EC64","LOGO 0x801CEDFC","GAME#1 0x801D0C04 and 0x801D0CA0"]
        });
        report["streams"] = Value::Array(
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

#[derive(Serialize)]
struct DependencyGroup<'a> {
    kind: &'a str,
    status: &'a str,
    target: Option<&'a str>,
    reason: &'a str,
    resources: Vec<&'a str>,
}

pub fn coverage(index: &Index) -> Value {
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
        records.push(json!({
            "id":r.id, "parent":r.parent,"kind":r.kind, "coordinate_space":r.coordinate_space,
            "coordinate_source_sha256":r.coordinate_source_sha256,"offset":r.offset,
            "size":r.size,"sha256":r.sha256,"decode":r.decode,"pack":r.pack,
            "evidence_status":r.evidence_status,"evidence":r.evidence
        }));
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
    let classified = inventory["qualified_original_corpus"] == true
        && graph_matches
        && !records.is_empty()
        && issues.unknown.is_empty()
        && issues.unclassified.is_empty();
    let mut categories = Vec::new();
    let mut unknown_roles = 0;
    let mut consumers = Vec::new();
    let observations = crate::runtime::observations(index);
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
                    .any(|o| o["family"] == role && o["resource"] == r.id);
                *formats
                    .entry((r.storage.as_str(), r.kind.as_str()))
                    .or_default() |= observed;
            }
            if formats.is_empty() {
                formats.insert(("unknown", "logical-only"), false);
            }
            for ((storage, kind), observed) in formats {
                consumers.push(json!({"family":role,"storage":storage,"kind":kind,
                    "status":if observed {"partial"} else {"unobserved"}}));
            }
        }
        categories.push(json!({"id":role,
            "disposition":disposition,"evidence":evidence,
            "physical_resource_count":physical.len(),"logical_record_count":logical.len(),
            "physical_resources":physical,"logical_records":logical
        }));
    }
    unknown_roles += physical_roles.len() + logical_roles.len();
    let mut blockers = issues.blocks();
    for (reason, n) in [
        ("catalog-graph-changed", usize::from(!graph_matches)),
        (
            "incomplete-original-corpus",
            usize::from(inventory["qualified_original_corpus"] != true),
        ),
        ("unresolved-category", unknown_roles),
        ("unresolved-dependency", unresolved),
        ("logical-inventory-missing", usize::from(records.is_empty())),
    ] {
        if n != 0 {
            blockers.push((reason, n));
        }
    }
    let logical_complete = blockers.is_empty();
    let mut result = json!({
        "schema":"bof3.textures-coverage/v6","release":index.release,"interpretation_sha256":index.interpretation_sha256,
        "full_support":blockers.is_empty(),
        "blockers":blockers.into_iter().map(|(reason,count)|json!({"reason":reason,"count":count})).collect::<Vec<_>>(),
        "logical":{"complete":logical_complete,"records":records.len(),
            "graph_matches_catalog":graph_matches,"dependency_count":dependency_count,
            "record_kinds":counts.into_iter().map(|(kind,records)|json!({"kind":kind,"records":records})).collect::<Vec<_>>(),
            "record_byte_accounting":"Logical ranges may overlap. Only the physical file inventory counts source bytes.",
            "audio_owned_containers":index.resources.iter().filter(|r|r.kind=="audio-owned-container").count(),
            "audio_owned_container_bytes":index.resources.iter().filter(|r|r.kind=="audio-owned-container").map(|r|r.size).sum::<u64>(),
            "raw_uploads":index.resources.iter().filter(|r|r.upload.is_some()).count(),
            "palette_banks":index.resources.iter().filter(|r|r.palette_upload.is_some()).count(),
            "decoded_compressed_banks":index.resources.iter().filter(|r|r.bank.is_some()).count(),
            "sprite_banks":index.resources.iter().filter(|r|r.sprite_bank.is_some()).count(),
            "resident_animation_banks":index.resources.iter().filter(|r|r.resident_animation.is_some()).count(),
            "area_surface_sources":index.resources.iter().filter(|r|r.area_surface.is_some()).count(),
            "decoded_resident_programs":index.resources.iter().filter_map(|r|r.resident_animation.as_ref()).map(|i|i.decoded_programs).sum::<usize>(),
            "resident_menu_symbols":index.resources.iter().filter_map(|r|r.resident_animation.as_ref()).map(|i|i.menu_symbols).sum::<usize>(),
            "unresolved_resident_programs":index.resources.iter().filter_map(|r|r.resident_animation.as_ref()).map(|i|i.unresolved_programs).sum::<usize>(),
            "save_icon_sources":index.resources.iter().filter(|r|r.save_icon.is_some()).count(),
            "unknown_sources":issues.unknown,"capture_only":issues.capture,"unclassified":issues.unclassified,
            "unsupported_packing":issues.unsupported,"unsupported_decoding":issues.incomplete,
            "broken_references":issues.broken},
        "unresolved_dependency_count":unresolved,
        "runtime":{"status":if observations.is_empty(){"unobserved"}else{"partial"},
            "evidence_source":"Bounded US runs on PCSX-Redux e9bc163f2eb51791e1f9617ba8392fa0edce91e2aeccb39e1635c4161d8e7e86 with SCPH-5501. These prior observations apply only to the listed original and edited archives.",
            "required":false,"consumer_families":consumers,"observations":observations}
    });
    result["physical"] = inventory;
    result["logical"]["ranges"] = Value::Array(records);
    result["categories"] = Value::Array(categories);
    result["unresolved_dependencies"] = Value::Array(
        missing
            .into_iter()
            .map(|((kind, status, target, reason), resources)| {
                json!(DependencyGroup {
                    kind,
                    status,
                    target,
                    reason,
                    resources
                })
            })
            .collect(),
    );
    result
}
