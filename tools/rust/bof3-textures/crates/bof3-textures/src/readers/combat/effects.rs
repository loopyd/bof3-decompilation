use std::collections::BTreeMap;

use crate::{
    Error, Result,
    catalog::record::{Binding, Builder, CoordinateSpace, PrimitiveSource, Record},
    catalog::{Dependency, Resource},
    readers::combat::scene::{link, tag},
};

const SPELL_SLOTS: [u8; 141] = [
    1, 2, 3, 4, 5, 6, 8, 9, 10, 12, 13, 15, 16, 17, 18, 19, 20, 21, 29, 38, 39, 40, 41, 42, 43, 44,
    45, 46, 47, 48, 49, 50, 52, 53, 54, 55, 56, 57, 58, 59, 60, 62, 63, 64, 65, 66, 67, 68, 69, 70,
    71, 72, 73, 74, 75, 76, 77, 78, 79, 80, 81, 82, 83, 86, 87, 88, 91, 92, 93, 94, 95, 96, 97, 98,
    99, 100, 101, 102, 103, 104, 105, 106, 107, 108, 109, 110, 111, 112, 113, 114, 115, 116, 117,
    118, 120, 121, 122, 123, 124, 125, 126, 129, 130, 131, 132, 133, 134, 135, 136, 137, 138, 143,
    144, 145, 146, 150, 151, 154, 156, 157, 158, 159, 161, 162, 166, 167, 168, 169, 172, 173, 213,
    216, 218, 219, 220, 221, 222, 223, 225, 226, 227,
];

pub(crate) fn spell(path: &str) -> Option<u8> {
    path.strip_prefix("BIN/BMAGIC/MAGIC")?
        .strip_suffix(".EMI")?
        .parse()
        .ok()
}

pub(crate) fn request(path: &str) -> Option<u16> {
    match path {
        "BIN/BMAGIC/KAIZAR_D.EMI" => Some(290),
        "BIN/BMAGIC/KAIZAR_F.EMI" => Some(291),
        "BIN/BMAGIC/KAIZAR_N.EMI" => Some(292),
        _ => {
            let number = spell(path)?;
            SPELL_SLOTS
                .binary_search(&number)
                .ok()
                .map(|i| 293 + i as u16)
        }
    }
}

pub(crate) fn is_bank(resource: &Resource) -> bool {
    match request(&resource.source) {
        Some(290..=292) => resource.load_argument == Some(0x8003_b800),
        Some(_) => resource.load_argument == Some(0x800c_3800),
        None => false,
    }
}

pub(crate) fn bank(r: &mut Resource) {
    let (number, address) = match spell(&r.source) {
        None => {
            r.evidence
                .push("BIN/BMAGIC/MAGIC131.EMI#3@0x801EF6C8:KAIZAR-resident-base".into());
            return;
        }
        Some(4 | 5 | 29 | 49 | 133..=136 | 156 | 157) => (spell(&r.source).unwrap(), 0x801efb60u32),
        Some(6) => (4, 0x801efb60),
        Some(38) => (38, 0x801ef130),
        Some(45) => (45, 0x801eef04),
        Some(53) => (53, 0x801ef0c4),
        Some(57) => (57, 0x801ef0c8),
        Some(75) => (75, 0x801ef054),
        Some(105) => (105, 0x801ef8e0),
        Some(110) => (110, 0x801ef458),
        Some(113) => (113, 0x801f07d0),
        Some(114) => (114, 0x801f0d24),
        Some(115) => (115, 0x801ef0b4),
        Some(120..=123) => (120, 0x801efd8c),
        Some(130) => (130, 0x801eef34),
        Some(138) => (138, 0x801eefe0),
        Some(154) => (154, 0x801ef170),
        Some(173) => (173, 0x801f04a4),
        Some(213) => (213, 0x801ef540),
        Some(219) => (219, 0x801ef084),
        Some(220 | 221) => (spell(&r.source).unwrap(), 0x801eefd8),
        Some(222) => (222, 0x801eef40),
        Some(225) => (225, 0x801ef338),
        Some(226 | 227) => (spell(&r.source).unwrap(), 0x801ef064),
        _ => return,
    };
    r.evidence.push(format!(
        "BIN/BMAGIC/MAGIC{number:03}.EMI@0x{address:08X}:0x800C3800-resident-base"
    ));
    if spell(&r.source) != Some(number) {
        r.findings.push("The cited overlay has identical animation data. This archive installs the bank without selecting it in its local code.".into());
    }
}

pub(crate) fn dispatch(parent: &mut Resource, bytes: &[u8]) -> Result<Vec<Record>> {
    if parent.sha256 != crate::readers::combat::battle_resident::MENU
        || parent.load_argument != Some(0x8009_6800)
    {
        return Ok(Vec::new());
    }
    use crate::readers::combat::effect_dispatch::{ROWS, Table};
    let table = Table::decode(bytes)?;
    parent.kind = "battle-logic".into();
    parent.storage = "battle-code-and-tables".into();
    parent.decode = "effect-dispatch-verified".into();
    parent
        .evidence
        .push("0x800ADFF4:effect-handler-pointer".into());
    tag(&mut parent.categories, "textured-effect");
    crate::readers::combat::effect_packet::badges(parent, bytes)?;
    let mut builder = Builder::new(parent, bytes, CoordinateSpace::EntryPayload);
    crate::readers::combat::effect_packet::badge_records(&mut builder, bytes)?;
    for index in 0..151u8 {
        let request = table.request(index)?;
        let slot = request.slot.unwrap_or(0xffff);
        let handler = request.handler;
        let (commands, grouped) = table.inputs(index);
        let id = builder.add(
            "effect-dispatch",
            ROWS + usize::from(index) * 8,
            8,
            format!("selector-{index}"),
        )?;
        let r = builder.record_mut(&id);
        r.pack = "preservation-only".into();
        r.evidence
            .push("0x800ADFF4,0x800B6510,0x800B65F8:command-index-and-handler".into());
        let disposition = match slot {
            293..=433 => format!(
                "BIN/BMAGIC/MAGIC{:03}.EMI",
                SPELL_SLOTS[usize::from(slot - 293)]
            ),
            0xffff if handler == 0x800ae014 => {
                r.evidence.push(
                    "0x800AE06C,0x800AE09C:60-tick-control-without-own-texture-request".into(),
                );
                "timer-only".into()
            }
            0xffff => {
                link(
                    r,
                    "resident-effect",
                    None,
                    "No archive request. Requires the installed handler and its live inputs."
                        .into(),
                );
                "resident-handler".into()
            }
            _ => return Err(Error::Invalid("unexpected US effect slot".into())),
        };
        r.binding = Some(Box::new(Binding::Effect {
            selector: index,
            handler,
            commands,
            grouped,
            slot: (slot != 0xffff).then_some(slot),
            disposition,
        }));
    }
    Ok(builder.finish())
}
pub(crate) fn scene_overlay(source: &str) -> Option<(u16, &'static str, u32)> {
    Some(match source {
        "BIN/SCENARIO/SCE10EFF.EMI" => (656, "BIN/SCENARIO/SCENA10.EMI", 0x801f8c40),
        "BIN/SCENARIO/SCE15EF0.EMI" => (657, "BIN/SCENARIO/SCENA15.EMI", 0x801fafe0),
        "BIN/SCENARIO/SCE15EF1.EMI" => (658, "BIN/SCENARIO/SCENA15.EMI", 0x801fb7c0),
        "BIN/SCENARIO/SCE15EF2.EMI" => (659, "BIN/SCENARIO/SCENA15.EMI", 0x801fcc28),
        "BIN/SCENARIO/SCE15EF3.EMI" => (660, "BIN/SCENARIO/SCENA15.EMI", 0x801fd090),
        _ => return None,
    })
}

fn scenario(parent: &mut Resource, bytes: &[u8]) -> Result<u8> {
    const TABLE: [usize; 20] = [
        0x801fc9fc, 0x801fe288, 0x801fe274, 0x801fcfc0, 0x801fa1f0, 0x801fd5c8, 0x801fe3c4,
        0x801fddfc, 0x801fe950, 0x801fe3cc, 0x801fe880, 0x801faedc, 0x801fd1a4, 0x801fbf34,
        0x801fc404, 0x801fe5f4, 0x801f8538, 0x801f9728, 0x801f6d58, 0x801f6dbc,
    ];
    let number = parent
        .source
        .strip_prefix("BIN/SCENARIO/SCENA")
        .and_then(|s| s.strip_suffix(".EMI"))
        .and_then(|s| s.parse::<u8>().ok())
        .filter(|&n| n < 20)
        .ok_or_else(|| Error::Invalid("unknown scenario slot".into()))?;
    let table = TABLE[usize::from(number)];
    let entry = table - 0x801f6c00;
    let main = bytes
        .get(entry..entry + 4)
        .map(|v| u32::from_le_bytes(v.try_into().unwrap()))
        .ok_or_else(|| Error::Invalid("truncated scenario table".into()))?;
    if main < 0x801f6c00 || (main - 0x801f6c00) as usize >= bytes.len() || main % 4 != 0 {
        return Err(Error::Invalid("invalid scenario entry point".into()));
    }
    parent.kind = "scenario-logic".into();
    parent.storage = "scenario-code-and-tables".into();
    parent.decode = "partial-script-dispatch".into();
    parent.evidence.extend([
        "GAME#0@0x801A7804,0x801A782C,0x801C8454:scenario-loader-and-dispatch".into(),
        format!(
            "slot-{}:0x{table:08X}->0x{main:08X}",
            661 + u16::from(number)
        ),
    ]);
    parent.findings = vec!["Entry point and direct graphics calls do not establish script reachability, indirect calls or current area residency.".into()];
    crate::readers::combat::scene_effect::inspect(parent, bytes, number)?;
    Ok(number)
}

fn spell_page(number: u8, site: u32) -> PrimitiveSource {
    let (x, bits, blend, palette_row, palette_x) = match (number, site) {
        (9, _) | (120, 0x801f0530) => (832, 4, Some(1), 506, Some(32)),
        (12, _) | (131, 0x801f0fcc) => (832, 8, None, 506, Some(0)),
        (44 | 145 | 146, _) => (832, 4, Some(2), 506, Some(32)),
        (46 | 47 | 56 | 59 | 91 | 92 | 118 | 126 | 144 | 159, _) | (103, 0x801ef584) => {
            (832, 4, Some(1), 506, Some(0))
        }
        (53 | 110 | 220..=222 | 226 | 227, _) | (66, 0x801efd44) => (832, 4, Some(1), 482, Some(0)),
        (55 | 81, _) => (832, 4, Some(2), 506, Some(0)),
        (76 | 77 | 93 | 132 | 137 | 169 | 218, _) | (66, 0x801ef25c) | (131, 0x801f0978) => {
            (832, 8, Some(1), 506, Some(0))
        }
        (67, _) | (114, 0x801f01a0) => (832, 8, Some(1), 482, Some(0)),
        (69, _) => (896, 4, Some(0), 506, Some(32)),
        (96, _) => (832, 8, Some(0), 506, Some(0)),
        (103, 0x801efe9c) => (832, 4, Some(1), 506, Some(16)),
        (105, 0x801efe78) => (832, 4, None, 506, Some(0)),
        (114, 0x801f068c) => (832, 8, None, 482, Some(0)),
        (120, 0x801ef5d8 | 0x801ef92c) | (122, _) => (896, 4, Some(1), 506, Some(0)),
        (223, _) => (832, 4, Some(1), 506, None),
        _ => return PrimitiveSource::Unresolved,
    };
    PrimitiveSource::SpellPage {
        position: [x, 256],
        bits,
        blend,
        palette_row,
        palette_x,
    }
}

fn scene_page(scenario: Option<u8>, site: u32) -> PrimitiveSource {
    let (position, bits, blend, clut) = match (scenario, site) {
        (Some(0), 0x801f6efc | 0x801f8e54) => (Some([704, 256]), 4, 0, Some(0x78cb)),
        (Some(0), 0x801f71a8) => (Some([832, 256]), 8, 2, Some(0x7a80)),
        (Some(0), 0x801f8bf4) | (Some(4), 0x801f7d54) | (Some(8), 0x801f77d4) => {
            (Some([704, 256]), 4, 1, Some(0x78ca))
        }
        (Some(8), 0x801f8328 | 0x801f8428 | 0x801f8644 | 0x801f87c4) => {
            (Some([832, 256]), 16, 0, None)
        }
        (Some(10), 0x801f786c) => (Some([704, 256]), 4, 0, Some(0x78c4)),
        (Some(10), 0x801f7a0c) => (Some([704, 256]), 4, 0, Some(0x78c3)),
        (Some(10), 0x801f7c84) => (Some([704, 256]), 4, 0, Some(0x78c2)),
        (Some(12), 0x801f7718 | 0x801f7850 | 0x801f7904 | 0x801f79cc) => {
            (Some([960, 0]), 4, 0, Some(0x7843))
        }
        (Some(15), 0x801f8040 | 0x801f8214) => (Some([832, 256]), 16, 1, None),
        (Some(15), 0x801f9548) => (None, 8, 1, Some(0x7c0a)),
        _ => return PrimitiveSource::Unresolved,
    };
    PrimitiveSource::ScenePage {
        position,
        bits,
        blend,
        clut,
    }
}

fn primitive_source(
    number: Option<u8>,
    scenario: Option<u8>,
    site: u32,
    opcode: u8,
) -> PrimitiveSource {
    if !matches!(opcode, 0x24 | 0x2c | 0x34 | 0x3c | 0x64 | 0x74 | 0x7c) {
        return PrimitiveSource::Untextured;
    }
    match number {
        None if matches!(site, 0x801170f8 | 0x80117fac) => PrimitiveSource::FieldPage {
            page: 0x3b,
            clut: 0x78c5,
            uv_bounds: [[224, 48], [255, 79]],
        },
        Some(3 | 60 | 68 | 80 | 87 | 112) => {
            let lower = matches!(number, Some(87)) || matches!(site, 0x801efd54 | 0x801eedbc);
            PrimitiveSource::Resident {
                position: [960, if lower { 256 } else { 0 }],
                bits: 4,
                palette_row: if number == Some(87) { 506 } else { 480 },
            }
        }
        Some(64) => PrimitiveSource::GeneratedPage {
            position: [832, 256],
            bits: 16,
        },
        Some(102) => PrimitiveSource::AreaSurface,
        Some(109) => PrimitiveSource::FramebufferCopy {
            destination: [832, 256],
            bits: 16,
        },
        Some(n) => spell_page(n, site),
        None => scene_page(scenario, site),
    }
}

pub(crate) fn opcode(constructor: u32) -> Option<u8> {
    Some(match constructor {
        0x8017a954 => 0x20,
        0x8017a968 => 0x24,
        0x8017a97c => 0x30,
        0x8017a990 => 0x34,
        0x8017a9a4 => 0x28,
        0x8017a9b8 => 0x2c,
        0x8017a9cc => 0x38,
        0x8017a9e0 => 0x3c,
        0x8017a9f4 => 0x74,
        0x8017aa08 => 0x7c,
        0x8017aa1c => 0x64,
        0x8017aa30 => 0x68,
        0x8017aa44 => 0x70,
        0x8017aa58 => 0x78,
        0x8017aa6c => 0x60,
        0x8017aa80 => 0x40,
        0x8017aa94 => 0x50,
        0x8017aac8 => 0x58,
        0x8017aae8 => 0x4c,
        0x8017ab08 => 0x5c,
        _ => return None,
    })
}

pub(crate) fn primitives(parent: &mut Resource, bytes: &[u8]) -> Result<Vec<Record>> {
    let number = spell(&parent.source);
    let mut scenario_number = None;
    let base = match (parent.load_argument, scene_overlay(&parent.source)) {
        (Some(0x801f6c00), _) => {
            scenario_number = Some(scenario(parent, bytes)?);
            if scenario_number == Some(17) {
                return Ok(Vec::new());
            }
            0x801f6c00
        }
        (Some(0x80117000), _)
            if parent.source == "BIN/WORLD01/AREA049.EMI" && parent.entry == Some(13) =>
        {
            parent.kind = "field-effect-overlay".into();
            parent.storage = "mips-effect-handler".into();
            parent.decode = "partial-primitive-calls".into();
            parent
                .evidence
                .push("GAME#0@0x8019F98C,0x801C81DC:secondary-20-and-30".into());
            parent.findings = vec!["The page and CLUT describe the retail drawing path. Particle placement and palette animation depend on live controller state.".into()];
            0x80117000
        }
        (Some(0x801eec00), _) if number.is_some() => 0x801eec00,
        (Some(0x801d0c00), Some((slot, loader, site))) => {
            crate::readers::display::particle::inspect(parent, bytes)?;
            parent.kind = "field-effect-overlay".into();
            parent.storage = "mips-effect-handler".into();
            parent.decode = "partial-primitive-calls".into();
            parent
                .evidence
                .push(format!("{loader}#0@0x{site:08X}:request-{slot}"));
            parent.findings = vec!["No local image entries. Only the identified primitive calls have a drawing disposition. Shared calls and materialized pixels need live state.".into()];
            0x801d0c00
        }
        _ => return Ok(Vec::new()),
    };
    if matches!(base, 0x801f6c00 | 0x80117000) {
        crate::readers::combat::scene_packet::inspect(parent, bytes)?;
    }
    let mut builder = Builder::new(parent, bytes, CoordinateSpace::EntryPayload);
    for (i, word) in bytes.as_chunks::<4>().0.iter().enumerate() {
        let instruction = u32::from_le_bytes(*word);
        if instruction >> 26 != 3 {
            continue;
        }
        let constructor = 0x80000000 | (instruction & 0x03ffffff) << 2;
        let Some(opcode) = opcode(constructor) else {
            continue;
        };
        let offset = i * 4;
        let site = base + offset as u32;
        let source = primitive_source(number, scenario_number, site, opcode);
        let id = builder.add(
            "effect-primitive",
            offset,
            4,
            format!("0x{site:08X}/GPU-0x{opcode:02X}"),
        )?;
        let r = builder.record_mut(&id);
        r.pack = "preservation-only".into();
        r.evidence_status = "conditional".into();
        r.evidence
            .push(format!("0x{site:08X}:jal-0x{constructor:08X}"));
        if source == PrimitiveSource::Untextured {
            r.categories = vec!["procedural-effect".into()];
            r.uses.push("Generated primitive. The constructor does not sample texture memory. This disposition covers this call only.".into());
        } else {
            tag(&mut r.categories, "textured-effect");
        }
        r.binding = Some(Box::new(Binding::EffectPrimitive {
            site,
            constructor,
            opcode,
            source,
        }));
    }
    if let Some(n) = number {
        crate::readers::combat::effect_packet::glyphs(&mut builder, bytes, n)?;
    }
    Ok(builder.finish())
}

fn page_links(
    resources: &mut [Resource],
    record: &mut Record,
    position: [u16; 2],
    bits: u8,
    palette_row: u16,
    palette_x: Option<u16>,
) {
    let [x, y] = position.map(usize::from);
    let width = 16 * usize::from(bits);
    let mut textures = 0;
    let mut palettes = 0;
    for provider in resources {
        if provider.source != record.source {
            continue;
        }
        let (kind, reason) = if let Some(upload) = &provider.upload {
            let overlap = (0..upload.chunks).any(|chunk| {
                let (u, v) = upload.position(chunk);
                (x..x + width).contains(&u)
                    && (y..y + 256).contains(&v)
                    && !upload.skipped_chunks.contains(&chunk)
            });
            if !overlap {
                continue;
            }
            textures += 1;
            (
                "texture-source",
                "The upload overlaps the selected page. UV bounds and write order determine which texels are live.",
            )
        } else if crate::readers::combat::scene::palette_contains(
            provider,
            palette_row << 6 | palette_x.unwrap_or(0) >> 4,
        ) {
            palettes += 1;
            let reason = match (spell(&record.source), palette_row, palette_x) {
                (Some(120), 506, Some(0 | 32)) => {
                    record
                        .evidence
                        .push("MAGIC120#3@0x801EEDD4,0x801EEE08,0x801EEE38:palette-staging".into());
                    "MAGIC120 sets STP on words 1..15 and 33..47 while staging row 506. It copies 17..31 unchanged and clears words 0, 16 and 32."
                }
                _ => {
                    "The upload covers the selected palette start. A variable X selector requires live state."
                }
            };
            ("palette", reason)
        } else {
            continue;
        };
        tag(&mut provider.categories, "textured-effect");
        provider.uses.push(record.id.clone());
        link(record, kind, Some(provider.id.clone()), reason.into());
    }
    if textures != 1 {
        link(
            record,
            "page-writer",
            None,
            "The active upload for this page requires staging, overwrite and UV evidence.".into(),
        );
    }
    if palettes != 1 || palette_x.is_none() {
        link(
            record,
            "active-clut",
            None,
            "Palette selection needs the live controller and resident row.".into(),
        );
    }
}

fn scene_links(
    resources: &mut [Resource],
    record: &mut Record,
    position: Option<[u16; 2]>,
    bits: u8,
    clut: Option<u16>,
) {
    if position == Some([960, 0]) && clut == Some(0x7843) {
        record.evidence.push(
            "SCENA12#0@0x801F760C:argument-1,0x801F7730:x-48,0x801F7744:y-481,0x801F7828:page-15"
                .into(),
        );
        for (kind, entry) in [("texture-source", 3), ("palette", 9)] {
            let target = resources
                .iter_mut()
                .find(|r| r.source == "BIN/ETC/FIRST.EMI" && r.entry == Some(entry))
                .map(|r| {
                    tag(&mut r.categories, "textured-effect");
                    r.uses.push(record.id.clone());
                    r.id.clone()
                });
            link(
                record,
                kind,
                target,
                "The FIRST upload covers this page or row for the observed SCENA12 caller. Replacement writes depend on the current area.".into(),
            );
        }
        return;
    }
    if bits == 16 {
        link(
            record,
            "direct-color-source",
            None,
            "The draw reads 16-bit words at (832,256) without a CLUT. The live writer and buffer contents remain unresolved.".into(),
        );
        return;
    }
    link(
        record,
        "texture-source",
        None,
        "The scene supplies no local page. Resolve the live area, selected rectangle and upload order before attributing a source.".into(),
    );
    link(
        record,
        "palette",
        None,
        "The selected CLUT requires the live resident palette and any later area writes.".into(),
    );
}

fn bind_primitives(resources: &mut [Resource], records: &mut [Record]) {
    let mut motifs = BTreeMap::<String, (usize, usize)>::new();
    let mut providers = BTreeMap::<usize, usize>::new();
    let mut drivers = BTreeMap::new();
    for (i, r) in resources.iter().enumerate() {
        if r.source == "BIN/ETC/FIRST.EMI"
            && let Some(entry) = r.entry
        {
            providers.insert(entry, i);
        }
        if r.entry == Some(0)
            && matches!(
                r.source.as_str(),
                "BIN/SCENARIO/SCENA10.EMI" | "BIN/SCENARIO/SCENA15.EMI"
            )
        {
            drivers.insert(r.source.clone(), r.id.clone());
        }
    }
    for r in records {
        let Some(Binding::EffectPrimitive { source, .. }) = r.binding.as_deref() else {
            continue;
        };
        let totals = motifs.entry(r.parent.clone()).or_default();
        match source {
            PrimitiveSource::Untextured => {
                totals.0 += 1;
                continue;
            }
            PrimitiveSource::SpellPage {
                position,
                bits,
                palette_row,
                palette_x,
                ..
            } => {
                let layout = (*position, *bits, *palette_row, *palette_x);
                r.evidence.push(if r.source.ends_with("MAGIC105.EMI") {
                    "0x801EFA38,0x801EFA5C,0x801EFA6C,0x801EFDA0,0x801EFE3C:controller-page-and-palette"
                }else{
                    "SLUS_004.22@0x8017A620,0x8017A6F0:retail-page-and-CLUT-arguments-after-constructor"
                }.into());
                page_links(resources, r, layout.0, layout.1, layout.2, layout.3);
            }
            PrimitiveSource::ScenePage {
                position,
                bits,
                clut,
                ..
            } => {
                scene_links(resources, r, *position, *bits, *clut);
            }
            PrimitiveSource::Resident {
                position,
                palette_row,
                ..
            } => {
                let texture = if position[1] == 0 { 3 } else { 5 };
                let palette = if *palette_row == 480 { 8 } else { 13 };
                for (kind, entry) in [("texture-source", texture), ("palette", palette)] {
                    let target = providers.get(&entry).map(|&index| {
                        let source = &mut resources[index];
                        tag(&mut source.categories, "textured-effect");
                        source.uses.push(r.id.clone());
                        source.id.clone()
                    });
                    link(
                        r,
                        kind,
                        target,
                        format!(
                            "FIRST entry {entry} covers the selected page or row. Verified resident in the opening battle. Later uploads and the active subpalette at this call remain conditional."
                        ),
                    );
                }
            }
            PrimitiveSource::FieldPage { clut, .. } => {
                let clut = *clut;
                r.evidence.push(
                    "0x80117240,0x80117258,0x801180B0,0x801180CC:retail-page-0x3b-and-CLUT-0x78c5"
                        .into(),
                );
                for kind in ["texture-source", "palette"] {
                    let target = resources
                        .iter_mut()
                        .find(|item| {
                            item.source == r.source
                                && if kind == "palette" {
                                    crate::readers::combat::scene::palette_contains(item, clut)
                                } else {
                                    crate::readers::combat::scene::contains(item, 704, 256)
                                        && crate::readers::combat::scene::contains(item, 767, 511)
                                }
                        })
                        .map(|item| {
                            tag(&mut item.categories, "textured-effect");
                            item.uses.push(r.id.clone());
                            item.id.clone()
                        });
                    link(
                        r,
                        kind,
                        target,
                        "AREA049 retail four-bit page (704,256) and CLUT (80,483), subject to staging and subsequent writes".into(),
                    );
                }
            }
            PrimitiveSource::GeneratedPage { .. } => {
                r.evidence
                    .push("0x801EF970:clear-192x256,0x801F0F14:direct-color-page".into());
                link(
                    r,
                    "generated-texture",
                    None,
                    "Requires the active Rei bank, generator inputs and offscreen draw order."
                        .into(),
                );
            }
            PrimitiveSource::FramebufferCopy { .. } => {
                r.evidence
                    .push("0x801EEDC8,0x801EF25C:MoveImage,0x801EF4C4:retail-page-0x11d".into());
                link(
                    r,
                    "framebuffer",
                    None,
                    "Direct-color copy from the active screen. Source rectangle depends on the actor and buffer.".into(),
                );
            }
            PrimitiveSource::AreaSurface => {
                r.evidence
                    .push("0x801F00B8,0x801F071C,0x801F0AA0:area-surface-word".into());
                link(
                    r,
                    "area-surface",
                    None,
                    "0x80155560 resolves the supplied surface word against the current area."
                        .into(),
                );
            }
            PrimitiveSource::Unresolved => {
                link(
                    r,
                    "texture-source",
                    None,
                    "Draw page, palette and transfer order require the installed effect context."
                        .into(),
                );
            }
        }
        totals.1 += 1;
    }
    for r in resources {
        if let Some((_, driver, site)) = scene_overlay(&r.source) {
            let target = drivers.get(driver).cloned();
            r.dependencies.push(Dependency{
                kind: "field-effect-loader".into(),
                status: if target.is_some() { "conditional" } else { "unresolved" }.into(), target,
                reason: format!("0x{site:08X} requests this overlay. Active scene and load completion depend on game state."),
            });
        }
        if let Some(&(generated, textured)) = motifs.get(&r.id) {
            if generated > 0 {
                tag(&mut r.categories, "procedural-effect");
            }
            if textured > 0 {
                tag(&mut r.categories, "textured-effect");
            }
            r.uses.push(format!("Direct GPU packet constructors: {generated} untextured, {textured} textured. Does not count indirect calls or executed frames."));
        }
    }
}

pub(crate) fn annotate(resources: &mut [Resource], records: &mut [Record]) {
    bind_primitives(resources, records);
    let mut archives = BTreeMap::<u16, Vec<usize>>::new();
    let mut roles = BTreeMap::new();
    for (i, r) in resources.iter_mut().enumerate() {
        if let Some(slot) = request(&r.source) {
            if r.load_argument == Some(0x801e_ec00) {
                r.kind = "effect-overlay".into();
                r.storage = "mips-effect-handler".into();
                r.decode = "entry-address-verified".into();
                r.findings = vec!["Only the documented graphics fields can change. Preserve control instructions and handler pointers.".into()];
            } else if r.upload.is_none() && r.palette_upload.is_none() && !is_bank(r) {
                continue;
            }
            r.evidence
                .push("SLUS_004.22@0x80182444:original-disc-lba".into());
            r.uses.push(format!("battle-effect/stream-slot-{slot}"));
            archives.entry(slot).or_default().push(i);
        }
    }
    for (&slot, group) in &archives {
        let views = group
            .iter()
            .filter_map(|&index| {
                let r = &resources[index];
                let kind = if r.upload.is_some() {
                    "texture-source"
                } else if r.palette_upload.is_some() {
                    "palette"
                } else if r.resident_animation.is_some() {
                    "animation"
                } else {
                    return None;
                };
                Some((kind, r.id.clone()))
            })
            .collect::<Vec<_>>();
        for &index in group {
            let r = &mut resources[index];
            if views.is_empty() {
                r.dependencies.push(Dependency {
                    kind: "effect-disposition".into(),
                    status: "unresolved".into(),
                    target: None,
                    reason: "No local graphics entries. Resident draws, generated primitives and nonvisual code require handler evidence.".into(),
                });
                continue;
            }
            tag(&mut r.categories, "textured-effect");
            if slot <= 292 {
                tag(&mut r.categories, "dragon");
                r.evidence.push("BIN/BMAGIC/MAGIC131.EMI#3@0x801EEF94,0x801EEFCC:form-7-slot-291-form-8-slot-290-default-292".into());
            }
            if slot == 348 {
                r.evidence
                    .push("BIN/BOSS/BOSS028.EMI@0x800C1CC8:slot-348".into());
            }
            if matches!(slot, 352 | 380) {
                r.findings.push("MAGIC080 and MAGIC112 have identical bytes. The slot association uses disc ordering. Only slot 352 occurs in the command table.".into());
            }
            for (kind, id) in &views {
                if id != &r.id {
                    r.dependencies.push(Dependency {
                        kind: (*kind).into(),
                        status: "conditional".into(),
                        target: Some(id.clone()),
                        reason: "Same request. Draw UVs, CLUT, transfer order and retained bytes are conditional.".into(),
                    });
                }
            }
            roles.insert(r.id.clone(), r.categories.clone());
        }
    }
    for r in records {
        if r.kind == "effect-primitive" {
            continue;
        }
        if let Some(categories) = roles.get(&r.parent) {
            r.categories.clone_from(categories);
        }
        let Some(Binding::Effect {
            slot: Some(slot),
            handler,
            ..
        }) = r.binding.as_deref()
        else {
            continue;
        };
        let Some(group) = archives.get(slot) else {
            link(
                r,
                "effect-archive",
                None,
                format!("Slot {slot} is outside this capture."),
            );
            continue;
        };
        let pc = *handler;
        for &index in group {
            let entry = &mut resources[index];
            if entry.load_argument == Some(0x801e_ec00) {
                let target = pc
                    .checked_sub(0x801e_ec00)
                    .filter(|&offset| u64::from(offset) + 4 <= entry.size && offset % 4 == 0)
                    .map(|_| entry.id.clone());
                link(
                    r,
                    "effect-handler",
                    target,
                    format!("0x{pc:08X} after the selected archive completes."),
                );
            }
            entry.uses.push(r.id.clone());
        }
    }
}
