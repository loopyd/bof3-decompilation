//! Source associations for qualified field consumer observations.

use crate::{
    Error, Result,
    catalog::{Dependency, Resource},
    record::{CoordinateSpace, Record},
    sprite_bank::{self, SelectionEdit},
    stream_family,
};

const MASTERS: [(&str, u16, usize, Option<u16>); 17] = [
    ("Bunyan", 3, 3293, Some(51)),
    ("Mygas", 61, 1970, Some(583)),
    ("Yggdrasil", 55, 2505, None),
    ("D'lonzo", 68, 7357, Some(708)),
    ("Fahl", 50, 9640, Some(347)),
    ("Durandal", 59, 1598, Some(2)),
    ("Giotto", 113, 1882, Some(502)),
    ("Hondara", 74, 9066, Some(380)),
    ("Emitai", 116, 1748, Some(291)),
    ("Deis", 98, 4225, Some(489)),
    ("Hachio", 41, 5939, Some(325)),
    ("Bais", 37, 7130, Some(673)),
    ("Lang", 37, 7130, Some(675)),
    ("Lee", 37, 7130, Some(674)),
    ("Wynn", 37, 7130, Some(676)),
    ("Ladon", 143, 7470, None),
    ("Meryleep", 91, 1711, Some(391)),
];

pub(crate) fn master_area(area: u16, parent: &mut Resource) {
    for &(name, location, offset, key) in &MASTERS {
        if location == area && key.is_none() {
            crate::scene::tag(&mut parent.categories, "npc");
            parent.dependencies.push(Dependency {
                kind: "master-appearance".into(),
                target: None,
                status: "unresolved".into(),
                reason: format!("{name}: the US apprenticeship prompt at entry 11 + 0x{offset:X} identifies the area. A unique actor or surface is unproved."),
            });
        }
    }
}

pub(crate) fn role_candidate(
    area: u16,
    sprite: u16,
    data: &[u8],
    record: &mut Record,
) -> Option<String> {
    if (175..=185).contains(&area) && matches!(sprite,390..=392 | 732..=735) {
        crate::scene::tag(&mut record.categories, "minigame");
        record
            .evidence
            .push("US fairy-village initializer and local winged figure definitions".into());
        return Some("fairy".into());
    }
    let (index, &(name, _, offset, _)) = MASTERS
        .iter()
        .enumerate()
        .find(|(_, entry)| entry.1 == area && entry.3 == Some(sprite))?;
    if area != 91 && data.get(14) != Some(&0xc0) {
        return None;
    }
    record.evidence.extend([
        format!(
            "BIN/ETC/FIRST.EMI#11:master-name-{},location-{}",
            274 + index,
            291 + index
        ),
        format!("{}#11+0x{offset:X}:apprenticeship-prompt", record.source),
    ]);
    record.dependencies.push(Dependency {
        kind: "master-appearance".into(),
        target: None,
        status: "inferred".into(),
        reason: if area == 91 {
            "Only local speaking-actor candidate and matching winged artwork. Dialogue execution is unobserved."
        } else {
            "Area dialogue, interaction field and local artwork identify a candidate. A speaking actor was not observed."
        }.into(),
    });
    Some(format!("master-{name}"))
}

pub(crate) fn naming(resource: &Resource) -> bool {
    resource.source == "BIN/ETC/START.EMI"
        && resource.entry == Some(7)
        && resource.sha256 == "48f91b9d1f086bb2adbb109eab1fd4cf6a6fefd38d7acf7a6b8cdec36fcd3910"
}

pub(crate) fn has_selections(resource: &Resource) -> bool {
    naming(resource)
        || resource.battle_request.is_some()
        || resource.load_argument == Some(0x8003b800)
            && matches!(resource.emi_type, Some(0 | 1))
            && resource
                .sprite_bank
                .as_ref()
                .is_some_and(|bank| bank.roots == 3)
            && stream_family::request(&resource.source).is_some_and(|request| request.family == 0)
}

pub(crate) fn observed_selection(resource: &Resource, slot: &SelectionEdit) -> bool {
    resource.source == "BIN/PLCHAR/PL27A.EMI"
        && resource.entry == Some(3)
        && resource.offset == 73728
        && resource.size == 239772
        && resource.load_argument == Some(0x8003b800)
        && resource.sha256 == "396ae98f20eefc3212ad657b9be8787db3445cf97fe80160baab1c5a21e8e5c1"
        && slot.root == 2
        && slot.selector == 5
        && !slot.skip_image
}

pub(crate) fn selections(resource: &Resource, decoded: &[u8]) -> Result<Vec<SelectionEdit>> {
    let mut result = catalog_slots(resource, decoded)?;
    if resource.battle_request.is_none() {
        result.retain(|slot| selector_domain(resource, slot).0 != "stored");
    }
    Ok(result)
}

pub(crate) fn catalog_slots(resource: &Resource, decoded: &[u8]) -> Result<Vec<SelectionEdit>> {
    if let Some(request) = &resource.battle_request {
        return crate::battle::selections(decoded, request);
    }
    if !has_selections(resource) {
        return Ok(Vec::new());
    }
    let document = sprite_bank::decode(decoded)?;
    if document.roots.len() != 3 {
        return Err(Error::Invalid(
            "field selection bank must have three roots".into(),
        ));
    }
    let mut slots = Vec::new();
    for (root, row) in document.roots.iter().enumerate() {
        let bytes = row.end - row.selection_offset;
        if !bytes.is_multiple_of(3) || bytes / 3 > 128 {
            return Err(Error::Invalid("field selector table extent".into()));
        }
        for i in 0..bytes / 3 {
            let selector = i as u8;
            let selected = sprite_bank::select_from(decoded, row, selector, false)?;
            slots.push(SelectionEdit {
                root,
                selector,
                skip_image: false,
                image_index: selected.image_index,
                program_index: selected.program_index,
                mirror_flag: selected.mirror_flag,
            });
        }
    }
    Ok(slots)
}

pub(crate) fn selector_domain(
    parent: &Resource,
    slot: &SelectionEdit,
) -> (String, String, String, Vec<u8>) {
    let stored = || {
        ("stored".into(),"SLUS_004.22@0x8014DC08:bounded-triple".into(),
        "Stored triple, including zero rows. Only a matching byte selector on this root reads it.".into(),vec![])
    };
    if naming(parent) {
        if slot.root == 0 && (8..16).contains(&slot.selector) {
            return (
                "name-entry".into(),
                "START#8@0x801E3F0C,0x801E3FB8,0x801E7134:root-zero-preview".into(),
                "Direction plus eight. Starts at four, advances modulo eight every ten updates."
                    .into(),
                vec![slot.selector - 8],
            );
        }
        return stored();
    }
    let request = stream_family::request(&parent.source).unwrap();
    let id = request.selector_ids[slot.root];
    use crate::party::Motion;
    let plp = || {
        format!(
            "{}#0:role-{id}",
            parent.source.replace("/PLCHAR/PL", "/PLCHAR/PLP")
        )
    };
    let (name, site, rule, motion) = match slot.selector {
        0..=7 => (
            "route",
            "GAME#0@0x801BEFA0:mask-7".into(),
            "Masked direction. Direct route copies 0xA00 bytes to 0x800F0800 + 0xA00 * entity[5].",
            Motion::Direction,
        ),
        8..=15 => (
            "direction-plus-eight",
            "GAME#0@0x801C4DD0,0x801C542C:direction-plus-eight".into(),
            "Direction plus eight. An unchanged selector keeps the previous state.",
            Motion::Walking,
        ),
        64 | 65 if matches!(id, 0..=8) => {
            let original = if matches!(id, 2 | 3 | 8) { 65 } else { 64 };
            let (name, rule) = if id == 0 {
                (
                    "saved-action",
                    "Controller reads the selected action byte with cursor zero.",
                )
            } else if slot.selector == original {
                ("fixed-action", "Immediate at the role's selector call.")
            } else {
                (
                    "alternate-action",
                    "Available to the same role by editing its fixed call.",
                )
            };
            return (name.into(), plp(), rule.into(), vec![]);
        }
        66..=69 if matches!(id, 0 | 3 | 6 | 7) => (
            "paired-direction",
            plp(),
            "66 + trunc((direction - 1) / 2).",
            Motion::Paired,
        ),
        66..=69 if matches!(id, 1 | 5 | 8) => (
            "half-direction",
            plp(),
            "66 + (direction >> 1).",
            Motion::Half,
        ),
        70..=73 if matches!(id, 0 | 7) => (
            "alternate-direction",
            plp(),
            "70 + trunc((direction - 1) / 2).",
            Motion::Alternate,
        ),
        80 | 82 if id == 0 => {
            return (
                "saved-action".into(),
                plp(),
                "Read entity[4]. 0x50 starts at byte cursor 2. Other selections start at zero."
                    .into(),
                vec![],
            );
        }
        _ => return stored(),
    };
    (
        name.into(),
        site,
        rule.into(),
        (0..8)
            .filter(|&v| motion.selector(v).ok() == Some(slot.selector))
            .collect(),
    )
}

const AREA024: &str = "BIN/WORLD00/AREA024.EMI";
const METADATA_SHA256: &str = "1b36c8e96987f4c2256daa9e24e477d90c73616242be2588906525a4c8dc2c99";
const TEXTURE_SHA256: &str = "1593f9f633500b23d18d924ec68b1bce902222657721ae9f3d549c471c2ab1c5";
const PALETTE_SHA256: &str = "a2b7fbb4ec966bac3a0031ff61390960822075c425457d88a3a497bfcefec4ab";
const CELL_SHA256: &str = "60acf2e269b8b4145a599fc00e382e4d091310114d0c4d05d3c7e6461e1f7978";

fn resource(resources: &[Resource], entry: usize, hash: &str) -> Option<usize> {
    resources.iter().position(|resource| {
        resource.source == AREA024 && resource.entry == Some(entry) && resource.sha256 == hash
    })
}

/// Retain qualified observations without resolving every use of their records.
pub(crate) fn annotate(resources: &mut [Resource], records: &mut [Record]) -> Result<()> {
    if let Some(bank) = resources.iter_mut().find(|r| naming(r)) {
        crate::scene::tag(&mut bank.categories, "interface");
        bank.dependencies.push(Dependency {
            kind: "resident-base".into(),
            target: None,
            status: "unresolved".into(),
            reason: "Requires the completed name-entry bank transfer.".into(),
        });
        bank.findings.push("The naming preview uses root zero. START waits for the replacement party bank before entering GAME. Roots one and two are stored outside the preview selection.".into());
        bank.evidence
            .push("START#8@0x801E3F0C:0x80145E90-entity-at-0x8003B80C".into());
        bank.uses.push("interface/name-entry".into());
        for record in records.iter_mut().filter(|r| r.parent == bank.id) {
            crate::scene::tag(&mut record.categories, "interface");
        }
    }
    for index in 0..resources.len() {
        let r = &resources[index];
        if r.load_argument != Some(0x801ce400) || !r.source.starts_with("BIN/PLCHAR/PLP") {
            continue;
        }
        let path = r.source.replace("/PLP", "/PL");
        let request = stream_family::request(&path)
            .ok_or_else(|| Error::Invalid("missing PLP party selector".into()))?;
        let bank = resources
            .iter()
            .find(|bank| bank.source == path && bank.sprite_bank.is_some())
            .map(|bank| bank.id.clone());
        let r = &mut resources[index];
        r.kind = "field-party-controller".into();
        r.storage = "field-code-and-tables".into();
        r.decode = "party-dispatch-verified".into();
        let controller = r
            .graphics
            .party_controller
            .as_ref()
            .ok_or_else(|| Error::Invalid("missing field controller dispatch".into()))?;
        r.pack = if controller.fixed_calls.is_empty() {
            "dispatcher-preservation-verified"
        } else {
            "fixed-action-edits-verified"
        }
        .into();
        r.categories = vec!["field-character".into()];
        r.evidence.extend([
            "SLUS_004.22@0x80182444:PLP-disc-table".into(),
            "GAME#0@0x801B2C78,0x801BD508,0x801B36B0,0x801CD1D8,0x801CD164:controller-calls".into(),
            "SLUS_004.22@0x8014D8D4:selector-change".into(),
        ]);
        r.findings = vec!["Each GAME entry point dispatches by entity halfword +0x2C. Enabled roles index callbacks by entity byte 2. Disabled roles clear +0x12B.".into()];
        r.dependencies.push(Dependency{
            kind: "party-bank".into(),
            status: if bank.is_some() { "conditional" } else { "unresolved" }.into(),
            target: bank,
            reason: format!("PLP disc slot {} matches {} on selector hint {}. The installed roots depend on actor state.",637+u16::from(request.index),path,request.index),
        });
    }
    annotate_resident(resources, records)?;
    annotate_surface(resources, records)
}

fn annotate_resident(resources: &mut [Resource], records: &mut [Record]) -> Result<()> {
    let Some(metadata) = resource(resources, 4, METADATA_SHA256) else {
        return Ok(());
    };
    let texture = resource(resources, 5, TEXTURE_SHA256).ok_or_else(|| {
        Error::Invalid("AREA024 cell association lacks its qualified texture".into())
    })?;
    let palette = resource(resources, 6, PALETTE_SHA256).ok_or_else(|| {
        Error::Invalid("AREA024 cell association lacks its qualified palette".into())
    })?;
    let cell = records
        .iter_mut()
        .find(|record| {
            record.parent == resources[metadata].id
                && record.coordinate_space == CoordinateSpace::EntryPayload
                && record.offset == 0x0c51
                && record.size == 11
                && record.kind == "sprite-cell"
                && record.coordinate_source_sha256 == METADATA_SHA256
                && record.sha256 == CELL_SHA256
        })
        .ok_or_else(|| {
            Error::Invalid("AREA024 observed cell differs from its qualified record".into())
        })?;

    cell.dependencies.extend([
        Dependency {
            kind: "texture-source".into(),
            target: Some(resources[texture].id.clone()),
            status: "conditional".into(),
            reason: "Observed cell 0x0c51 uses 8-bit page 0x0089 after a zero texture-window command. Its inclusive UV envelope U=128..176, V=16..32 is backed by original entry 5 chunks 6 and 22 at both capture boundaries. Actual sampled texels, transient residency and other draw contexts remain unresolved.".into(),
        },
        Dependency {
            kind: "palette".into(),
            target: Some(resources[palette].id.clone()),
            status: "conditional".into(),
            reason: "Observed cell 0x0c51 selects CLUT 0x7c02, VRAM (32, 496). The qualified UV envelope contains only indices 0..31, selecting entry 6 words 32..63. Index 17 selects source word 49. This does not resolve other CLUTs or all uses of this cell.".into(),
        },
    ]);
    cell.dependencies
        .sort_by(|a, b| (&a.kind, &a.target, &a.status).cmp(&(&b.kind, &b.target, &b.status)));
    cell.evidence.extend([
        "SLUS_004.22@0x8014C6F8:AREA024-cell-0x0c51-source-binding".into(),
        "SLUS_004.22@0x8014C704:observed-clut-0x7c02".into(),
        "SLUS_004.22@0x8014CD90:two-source-bound-quad-payloads-observed-at-GPU-ingress".into(),
    ]);
    cell.evidence.sort();
    cell.evidence.dedup();
    for index in [texture, palette] {
        resources[index].uses.push(cell.id.clone());
        resources[index].uses.sort();
        resources[index].uses.dedup();
    }
    Ok(())
}

struct SurfaceObservation {
    offset: usize,
    sha256: &'static str,
    texture_reason: &'static str,
    palette_reason: &'static str,
    evidence: &'static [&'static str],
}

fn annotate_surface(resources: &mut [Resource], records: &mut [Record]) -> Result<()> {
    let metadata_hash = "a50ad6234f7e548bb5ab3779d8c9252965e34f7e2a7fa267ec3561cc9f7f11dc";
    let Some(metadata) = resource(resources, 13, metadata_hash) else {
        return Ok(());
    };
    let texture = resource(
        resources,
        7,
        "a5f1cc1215c479fb702a2a65bf5430ce26c39cf0efaabd8312f5fc68fbef7092",
    )
    .ok_or_else(|| {
        Error::Invalid("AREA024 surface association lacks its qualified texture".into())
    })?;
    let palette = resource(
        resources,
        8,
        "e9fcb1395884aff7dc732517fd685e9fb26fe87ccf78f757055e410cda8e9e18",
    )
    .ok_or_else(|| {
        Error::Invalid("AREA024 surface association lacks its qualified palette".into())
    })?;
    let observations = [
        SurfaceObservation {
            offset: 58_300,
            sha256: "029d35fb54e74199d5abd87e1aa7e3d4a62cc37ad1f672e6198c216d0df7a0ff",
            texture_reason: "Original grid record 563 reaches the coordinate consumer with word 0x5380007a. Its immediate post-call fields contain page 0x0097 and UVs (160,112), (175,112), (160,127), (175,127). Recorded CPU writes connect the constructed fields to the main-loop DrawOTag entry. The subsequent native GPU payload matches the submitted bytes in the same execution, after a zero texture-window command. Its vertices lie above the captured draw area. All declared entry 7 upload bytes match serialized VRAM; the nominal UV region lies in chunk 54. RAM writes after the DrawOTag entry, actual sampling and upload history remain unresolved.",
            palette_reason: "Original grid record 563 produces CLUT 0x7980. Its recorded CPU store persists through the main-loop DrawOTag entry, and the subsequent native GPU payload carries that CLUT in the same execution. Serialized VRAM row 486 at word X=0 matches entry 8 words 768..1023, and the entire entry matches resident RAM. RAM writes after the DrawOTag entry, actual palette reads and source uniqueness remain unresolved. Other palette rows retain observed differences; their mutation causes and inverse edits remain unresolved.",
            evidence: &[
                "SLUS_004.22@0x80154358:AREA024-grid-563-original-metadata-call",
                "SLUS_004.22@0x80154360:AREA024-grid-563-primitive-and-resident-bytes",
                "SLUS_004.22@0x8015584C:AREA024-grid-563-committed-writes-before-GPU-submission",
                "SLUS_004.22@0x8017B9CC:AREA024-same-buffer-quad-at-GPU-ingress-after-zero-texture-window",
            ],
        },
        SurfaceObservation {
            offset: 58_940,
            sha256: "908632fe4ac7aaa714985ee62156200a340d2292b5859fc48367636c1bb03044",
            texture_reason: "Original grid record 723 reaches the coordinate consumer with word 0x13800095. Recorded CPU writes connect its constructed fields to the main-loop DrawOTag entry. The subsequent native GPU payload matches the submitted bytes in the same execution, with page 0x0097 and UVs (80,144), (95,144), (80,159), (95,159). Its encoded vertices lie inside the known zero-offset draw area with a zero texture window. All declared entry 7 upload bytes match final serialized VRAM; the nominal UV region lies in chunk 69. RAM writes after the DrawOTag entry remain unobserved. Final residency alone does not prove earlier sampling or upload history. Independent original and edited media boots with the same opening input schedule show a magenta surface patch after replacing the 16x16 indices with 179 and entry 8 word 947 with 0x7c1f. The metadata entry and known packet match in both final RAM captures; later GPU consumption and all shared uses remain unresolved.",
            palette_reason: "Original grid record 723 produces CLUT 0x7980. Its recorded CPU store persists through the main-loop DrawOTag entry, and the subsequent native GPU payload carries that CLUT in the same execution. Final serialized VRAM row 486 at word X=0 matches entry 8 words 768..1023. The entire entry matches constructor, submission and final RAM. RAM writes after the DrawOTag entry, actual palette reads and source uniqueness remain unresolved. Other palette rows retain observed differences; their mutation causes and inverse edits remain unresolved. The combined texel and palette edit is visible on one surface in the opening mine. This does not isolate the palette change's contribution or prove every use of that source word.",
            evidence: &[
                "SLUS_004.22@0x80154358:AREA024-grid-723-original-metadata-call",
                "SLUS_004.22@0x8015584C:AREA024-grid-723-committed-writes-before-GPU-submission",
                "SLUS_004.22@0x8017B9CC:AREA024-grid-723-native-quad-with-interior-coordinates",
                "BIN/WORLD00/AREA024.EMI#7:combined-index-179-and-entry-8-word-947-visible-mine-edit",
            ],
        },
    ];
    for observation in observations {
        let word = records
            .iter_mut()
            .find(|record| {
                record.parent == resources[metadata].id
                    && record.coordinate_space == CoordinateSpace::EntryPayload
                    && record.offset == observation.offset
                    && record.size == 4
                    && record.kind == "surface-word"
                    && record.coordinate_source_sha256 == metadata_hash
                    && record.sha256 == observation.sha256
            })
            .ok_or_else(|| {
                Error::Invalid("AREA024 observed surface differs from its qualified record".into())
            })?;
        word.dependencies.extend([
            Dependency {
                kind: "texture-source".into(),
                target: Some(resources[texture].id.clone()),
                status: "conditional".into(),
                reason: observation.texture_reason.into(),
            },
            Dependency {
                kind: "palette".into(),
                target: Some(resources[palette].id.clone()),
                status: "conditional".into(),
                reason: observation.palette_reason.into(),
            },
        ]);
        word.dependencies
            .sort_by(|a, b| (&a.kind, &a.target, &a.status).cmp(&(&b.kind, &b.target, &b.status)));
        word.evidence
            .extend(observation.evidence.iter().map(|value| (*value).into()));
        word.evidence.sort();
        word.evidence.dedup();
        for index in [texture, palette] {
            resources[index].uses.push(word.id.clone());
            resources[index].uses.sort();
            resources[index].uses.dedup();
        }
    }
    Ok(())
}
