use crate::{
    Error, Result,
    catalog::Resource,
    record::{Binding, Builder, CoordinateSpace, Record},
    scene::{link, tag},
};
use std::collections::BTreeMap;

const DISC: [u8; 40] = [
    1, 2, 4, 7, 8, 12, 13, 14, 15, 17, 18, 19, 20, 21, 22, 23, 24, 25, 27, 28, 29, 30, 31, 32, 33,
    34, 35, 36, 37, 38, 40, 42, 46, 47, 49, 50, 51, 52, 54, 55,
];
const OFFSETS: [usize; 63] = [
    0x0, 0x4, 0x2a8, 0x60, 0x20, 0x10c, 0x20, 0x340, 0x4, 0x4d8, 0x5c4, 0x6b0, 0x4, 0x1c, 0x234,
    0x4, 0x4, 0x4c4, 0x4, 0x1b4, 0x1bc, 0x4c, 0x1e8, 0x384, 0x1c, 0x1e4, 0x4d8, 0x4, 0x4, 0x4,
    0x50, 0x36c, 0x588, 0x4, 0x4, 0x4, 0xf0, 0x4, 0x4, 0x4, 0x1c, 0x1c, 0x150, 0x10, 0x4, 0x4,
    0x458, 0x4, 0x5b0, 0x4, 0x498, 0x13c, 0x4, 0xf0, 0x254, 0xf0, 0xfc, 0x10, 0x14, 0x10, 0xfc,
    0x38, 0x64,
];
const HOST_LEADS: [u16; 56] = [
    0, 24, 23, 22, 24, 24, 24, 2, 27, 27, 27, 27, 28, 11, 26, 26, 41, 52, 79, 79, 79, 81, 80, 67,
    67, 92, 92, 92, 77, 175, 103, 85, 108, 35, 43, 120, 75, 144, 134, 158, 159, 160, 161, 162, 162,
    163, 164, 165, 166, 196, 197, 142, 172, 119, 119, 198,
];
const MODE_TABLE: usize = 0x801cd78c - 0x80195800;
const REQUEST_TABLE: usize = 0x801cd86c - 0x80195800;
const ROUTINES: usize = 0x801eb298 - 0x801d0c00;

fn invalid() -> Error {
    Error::Invalid("unqualified US encounter dispatch".into())
}

fn number(source: &str) -> Option<u8> {
    source
        .strip_prefix("BIN/BOSS/BOSS")?
        .strip_suffix(".EMI")?
        .parse()
        .ok()
}

fn game(parent: &mut Resource, bytes: &[u8]) -> Result<Vec<Record>> {
    if parent.sha256 != "1663ff2e78134fe15f3cae6fb4074acf14b68b79cfa02be0c7651eaf6a1728ff" {
        return Err(invalid());
    }
    tag(&mut parent.categories, "boss");
    parent.kind = "field-logic".into();
    parent.storage = "field-code-and-tables".into();
    parent.decode = "partial-controller-and-encounter-tables".into();
    let mut b = Builder::new(parent, bytes, CoordinateSpace::EntryPayload);
    for mode in 1u8..=55 {
        let offset = MODE_TABLE + 4 * usize::from(mode);
        let formation = bytes[offset + 2];
        let request_index = bytes[offset + 3];
        let slot_offset = REQUEST_TABLE + 2 * usize::from(request_index);
        let slot = u16::from_le_bytes([bytes[slot_offset], bytes[slot_offset + 1]]);
        let file = DISC
            .get(slot.checked_sub(435).ok_or_else(invalid)? as usize)
            .ok_or_else(invalid)?;
        let archive = format!("BIN/BOSS/BOSS{file:03}.EMI");
        let id = b.add(
            "boss-mode",
            offset,
            4,
            format!("mode-{mode}/formation-{formation}/request-{slot}"),
        )?;
        let r = b.record_mut(&id);
        r.categories = vec!["boss".into()];
        r.pack = "preservation-only".into();
        r.evidence.extend([
            "BIN/BATTLE/BATTLE.EMI#15@0x800ABFA0:formation-byte".into(),
            format!("0x{:08X}:US-disc-slot-{slot}", 0x80195800 + slot_offset),
        ]);
        r.binding = Some(Box::new(Binding::BossMode {
            mode,
            formation,
            request_index,
            slot,
            archive,
        }));
    }
    Ok(b.finish())
}

fn scenario(parent: &Resource, bytes: &[u8]) -> Result<Vec<Record>> {
    let mut b = Builder::new(parent, bytes, CoordinateSpace::EntryPayload);
    for (i, call) in bytes.windows(8).step_by(4).enumerate() {
        if call[..4] != [0x95, 0x1e, 7, 12] {
            continue;
        }
        let address = 0x801f6c00 + 4 * i as u32;
        let (start, count, stride) = if call[5..] == [0, 4, 0x24] {
            (0, 1, 0)
        } else if address == 0x801faefc && parent.source == "BIN/SCENARIO/SCENA15.EMI" {
            (0x801fe611 - 0x801f6c00, 10, 10)
        } else {
            continue;
        };
        for j in 0..count {
            let indexed = count > 1;
            let offset = if indexed { start + j * stride } else { i * 4 };
            let mode = if indexed {
                *bytes.get(offset).ok_or_else(invalid)?
            } else {
                call[4]
            };
            if !(1..=55).contains(&mode) {
                return Err(invalid());
            }
            let id = b.add(
                "boss-call",
                offset,
                if indexed { 1 } else { 8 },
                format!("mode-{mode}/call-0x{address:08x}"),
            )?;
            let r = b.record_mut(&id);
            r.categories = vec!["boss".into()];
            r.pack = "preservation-only".into();
            r.evidence_status = "conditional".into();
            r.evidence.push(format!(
                "0x{address:08X}:{}",
                if indexed {
                    "controller-argument-times-ten-at-0x801FE611"
                } else {
                    "constant-mode-in-delay-slot"
                }
            ));
            r.binding = Some(Box::new(Binding::BossCall {
                mode,
                address,
                selector: indexed.then_some(j as u8),
            }));
        }
    }
    Ok(b.finish())
}

pub(crate) fn tables(parent: &mut Resource, bytes: &[u8]) -> Result<Vec<Record>> {
    if parent.source == "BIN/ETC/GAME.EMI" && parent.entry == Some(0) {
        return game(parent, bytes);
    }
    if parent.source.starts_with("BIN/SCENARIO/SCENA") && parent.load_argument == Some(0x801f6c00) {
        let result = scenario(parent, bytes)?;
        if !result.is_empty() {
            tag(&mut parent.categories, "boss");
        }
        return Ok(result);
    }
    let Some(n) = number(&parent.source) else {
        return Ok(Vec::new());
    };
    let slot = DISC.iter().position(|&v| v == n).ok_or_else(invalid)? + 435;
    if parent.emi_type == Some(0) && parent.load_argument == Some(0x801d0c00) {
        for (d, &offset) in OFFSETS.iter().enumerate().skip(1) {
            let pointer = 0x800c1800u32 + offset as u32;
            let p = ROUTINES + 4 * d;
            if bytes.get(p..p + 4) != Some(pointer.to_le_bytes().as_slice()) {
                return Err(invalid());
            }
        }
        parent.kind = "battle-dispatch".into();
        parent.storage = "battle-code-and-tables".into();
        parent.decode = "partial-figure-dispatch".into();
        parent
            .evidence
            .push("0x801E21EC,0x801EB298:nonzero-figure-handlers".into());
    }
    if parent.load_argument == Some(0x800c1800) && parent.emi_type == Some(0) {
        parent.kind = "boss-overlay".into();
        parent.storage = "battle-overlay-code".into();
        parent.decode = "conditional-figure-handlers".into();
        parent
            .evidence
            .push(format!("US-disc-slot-{slot}:0x800C1800"));
    }
    if parent.evidence_status != "owner-qualified"
        && (parent.emi_type == Some(0) || parent.upload.is_some())
    {
        tag(&mut parent.categories, "boss");
        parent.uses.push(format!("battle/slot-{slot}/boss-{n:03}"));
    }
    Ok(Vec::new())
}

fn candidate(mode: usize, area: u16) -> bool {
    HOST_LEADS[mode] == area || matches!((mode, area), (2 | 3, 22 | 23) | (7, 32))
}

pub(crate) fn associate(resources: &mut [Resource], records: &mut [Record]) -> Result<()> {
    let mut files = BTreeMap::new();
    for (i, r) in resources.iter().enumerate() {
        if let Some(n) = number(&r.source)
            && r.evidence_status != "owner-qualified"
            && (r.emi_type == Some(0) || r.upload.is_some())
        {
            files.entry(n).or_insert_with(Vec::new).push(i);
        }
    }
    let mut modes = BTreeMap::new();
    for r in records.iter_mut() {
        let Some(Binding::BossMode {
            mode,
            formation,
            archive,
            ..
        }) = r.binding.as_deref()
        else {
            continue;
        };
        let (mode, formation, n) = (*mode, *formation, number(archive).ok_or_else(invalid)?);
        modes.insert(mode, (formation, n, r.id.clone()));
        if let Some(indices) = files.get(&n) {
            for &i in indices {
                let resource = &mut resources[i];
                resource.uses.push(r.id.clone());
                link(
                    r,
                    "battle-load",
                    Some(resource.id.clone()),
                    format!("Qualified US request for BOSS{n:03}. Loading does not imply a draw."),
                );
            }
        } else {
            link(
                r,
                "battle-load",
                None,
                format!("BOSS{n:03} is outside this capture."),
            );
        }
    }
    let mut reverse = BTreeMap::<String, Vec<String>>::new();
    for r in records.iter_mut() {
        match r.binding.as_deref() {
            Some(Binding::BossCall { mode, .. }) => {
                let target = modes.get(mode).map(|v| v.2.clone());
                if let Some(id) = &target {
                    reverse.entry(id.clone()).or_default().push(r.id.clone());
                }
                link(
                    r,
                    "battle-mode",
                    target,
                    "Scenario control flow must reach the call.".into(),
                );
            }
            Some(Binding::Encounter {
                area,
                dispatch,
                formations,
                ..
            }) if *dispatch != 0 => {
                let (area, d) = (*area, usize::from(*dispatch));
                let offset = *OFFSETS.get(d).ok_or_else(invalid)?;
                let forms = formations.clone();
                r.evidence.push(format!(
                    "0x{:08X}:class-{d}-callback-0x{:08X}",
                    0x801eb298 + 4 * d,
                    0x800c1800 + offset
                ));
                let mut found = false;
                for (&mode, (formation, n, id)) in &modes {
                    if !candidate(usize::from(mode), area)
                        || !forms.iter().any(|f| f[0] == *formation)
                    {
                        continue;
                    }
                    reverse.entry(id.clone()).or_default().push(r.id.clone());
                    link(
                        r,
                        "candidate-mode",
                        Some(id.clone()),
                        format!(
                            "Mode {mode} selects formation {formation}. Area, scenario and handler layout suggest this route but do not prove the live caller."
                        ),
                    );
                    for &i in files.get(n).into_iter().flatten() {
                        let overlay = &mut resources[i];
                        if overlay.kind != "boss-overlay" {
                            continue;
                        }
                        if offset + 8 > overlay.size as usize {
                            return Err(invalid());
                        }
                        link(
                            r,
                            "figure-dispatch",
                            Some(overlay.id.clone()),
                            format!(
                                "Mode {mode} candidate. Entry +0x{offset:x} reads the active entity. The overlay supplies code, the host supplies the copied figure."
                            ),
                        );
                        overlay.uses.push(r.id.clone());
                        found = true;
                    }
                }
                if !found {
                    link(
                        r,
                        "figure-dispatch",
                        None,
                        format!(
                            "No matched overlay for class {d} at 0x{:08X} in this capture.",
                            0x800c1800 + offset
                        ),
                    );
                }
            }
            _ => {}
        }
    }
    for r in records {
        if let Some(users) = reverse.remove(&r.id) {
            r.uses.extend(users);
        }
    }
    Ok(())
}
