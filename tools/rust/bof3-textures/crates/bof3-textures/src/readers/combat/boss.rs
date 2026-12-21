use crate::{
    Error, Result,
    catalog::record::{Binding, Builder, CoordinateSpace, Record},
    catalog::{Dependency, Resource},
    readers::combat::scene::{link, tag},
    readers::exploration::dispatch::Code,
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
const ROUTES: [(u16, u8, u8); 55] = [
    (24, 0, 5),
    (23, 1, 8),
    (22, 1, 9),
    (24, 0, 6),
    (24, 0, 6),
    (24, 0, 6),
    (2, 0, 7),
    (27, 2, 10),
    (27, 2, 12),
    (27, 2, 13),
    (27, 2, 14),
    (28, 2, 17),
    (11, 2, 19),
    (26, 2, 8),
    (26, 2, 26),
    (41, 3, 3),
    (52, 5, 4),
    (79, 5, 16),
    (79, 5, 16),
    (79, 5, 16),
    (81, 5, 17),
    (80, 5, 18),
    (67, 6, 12),
    (67, 6, 12),
    (92, 6, 8),
    (92, 6, 8),
    (92, 6, 9),
    (77, 6, 14),
    (175, 7, 2),
    (103, 7, 4),
    (85, 7, 6),
    (108, 8, 3),
    (35, 8, 6),
    (43, 8, 11),
    (120, 10, 13),
    (75, 10, 5),
    (144, 13, 7),
    (134, 12, 9),
    (158, 15, 2),
    (159, 15, 2),
    (160, 15, 2),
    (161, 15, 2),
    (162, 15, 2),
    (162, 15, 2),
    (163, 15, 2),
    (164, 15, 2),
    (165, 15, 2),
    (166, 15, 2),
    (196, 14, 2),
    (197, 14, 5),
    (142, 14, 7),
    (172, 14, 7),
    (119, 9, 8),
    (119, 9, 9),
    (198, 15, 6),
];
const SCENE_TABLES: [u16; 16] = [
    0xca1c, 0xe2a8, 0xe294, 0xcfe0, 0xa210, 0xd5e8, 0xe3e4, 0xde1c, 0xe970, 0xe3ec, 0xe900, 0xaefc,
    0xd1c4, 0xbf54, 0xc424, 0xe678,
];
const SETUP: [u32; 55] = [
    0x800c1e50, 0x800c1d50, 0x800c1e3c, 0x800c1c0c, 0x800c1fb0, 0x800c234c, 0x800c1a0c, 0x800c1f9c,
    0x800c2088, 0x800c2184, 0x800c2280, 0x800c1b68, 0x800c200c, 0x800c19e8, 0x800c18f0, 0x800c20d8,
    0x800c19c4, 0x800c2114, 0x800c23f8, 0x800c26dc, 0x800c1ad0, 0x800c1a08, 0x800c1984, 0x800c19e8,
    0x800c2184, 0x800c2710, 0x800c2b60, 0x800c1b40, 0x800c18f0, 0x800c19dc, 0x800c19c8, 0x800c19c8,
    0x800c1d70, 0x800c1ea8, 0x800c1b4c, 0x800c1d78, 0x800c18fc, 0x800c1a34, 0x800c1f08, 0x800c19f4,
    0x800c2340, 0x800c18fc, 0x800c1e0c, 0x800c1b7c, 0x800c19f4, 0x800c1a94, 0x800c1c70, 0x800c1ab0,
    0x800c1a88, 0x800c1908, 0x800c1a14, 0x800c1b0c, 0x800c1a88, 0x800c1930, 0x800c24a0,
];
const INITIALIZERS: usize = 0x800b5108 - 0x80096800;
const SCENA: u32 = 0x801f6c00;

fn route(mode: u8) -> Result<(u16, u8, u8)> {
    ROUTES
        .get(usize::from(mode.wrapping_sub(1)))
        .copied()
        .ok_or_else(invalid)
}
const MODE_TABLE: usize = 0x801cd78c - 0x80195800;
const REQUEST_TABLE: usize = 0x801cd86c - 0x80195800;
const ROUTINES: usize = 0x801eb298 - 0x801d0c00;

fn invalid() -> Error {
    Error::Invalid("unqualified US encounter dispatch".into())
}

pub(crate) fn number(source: &str) -> Option<u8> {
    source
        .strip_prefix("BIN/BOSS/BOSS")?
        .strip_suffix(".EMI")?
        .parse()
        .ok()
}

fn game(parent: &mut Resource, bytes: &[u8]) -> Result<Vec<Record>> {
    if parent.sha256 != crate::readers::display::menu::GAME_SHA {
        return Err(invalid());
    }
    tag(&mut parent.categories, "boss");
    parent.kind = "field-logic".into();
    parent.storage = "field-code-and-tables".into();
    tag(&mut parent.categories, "field-control");
    parent.decode = "field-dispatch-and-interface-tables-verified".into();
    parent.pack = "field-graphics-fields-verified".into();
    parent.findings.push("Edit the qualified sprite lookups, menu rectangles, list entries and icon maps. Preserve the gameplay attributes, command lengths and boss mode selectors. The 40 disc slots precede 0xffff and 152 zero bytes of work storage used at 0x801C61AC and 0x801C6BEC.".into());
    let mut b = Builder::new(parent, bytes, CoordinateSpace::EntryPayload);
    crate::readers::exploration::embedded::lengths(&mut b, bytes)?;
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
        r.pack = "linked-boss-appearance-verified".into();
        r.evidence_status = "consumer-qualified".into();
        r.evidence.extend([
            "BIN/BATTLE/BATTLE.EMI#15@0x800ABFA0:formation-byte".into(),
            format!("0x{:08X}:US-disc-slot-{slot}", 0x80195800 + slot_offset),
        ]);
        r.binding = Some(Box::new(Binding::BossMode {
            mode,
            area: route(mode)?.0,
            flags: bytes[offset],
            facing: bytes[offset + 1],
            setup: SETUP[usize::from(mode) - 1],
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
    let code = crate::readers::exploration::dispatch::Code::new(SCENA, bytes)?;
    let mut states = BTreeMap::new();
    for (i, call) in bytes.windows(8).step_by(4).enumerate() {
        if call[..4] != 0x0c071e95u32.to_le_bytes() {
            continue;
        }
        let address = SCENA + 4 * i as u32;
        let inputs = if call[5..] == [0, 4, 0x24] {
            vec![(4 * i, 8, call[4], None, "Mode in the call delay slot.")]
        } else if address == 0x801faefc && parent.source == "BIN/SCENARIO/SCENA15.EMI" {
            let mut v = Vec::new();
            for j in 0..10 {
                let at = (0x801fe611 - SCENA) as usize + 10 * j;
                v.push((at,1,*bytes.get(at).ok_or_else(invalid)?,Some(j as u8),"Controller argument at +11 selects one of ten rows at 0x801FE608. The last byte supplies the mode."));
            }
            v
        } else if matches!(address, 0x801fab94 | 0x801fb430)
            && parent.source == "BIN/SCENARIO/SCENA05.EMI"
        {
            let mut v = Vec::new();
            for (delta, mode, why) in [
                (4, 18, "Flag 30 clear."),
                (32, 19, "Flag 30 set and flag 31 clear."),
                (64, 20, "Both flags 30 and 31 set."),
            ] {
                let at = address - delta;
                if code.word(at)? != 0x24040000 + u32::from(mode) {
                    return Err(invalid());
                }
                v.push(((at - SCENA) as usize, 4, mode, None, why));
            }
            v
        } else {
            return Err(invalid());
        };
        for (offset, size, mode, selector, condition) in inputs {
            let (area, scene, state) = route(mode)?;
            if parent.source != format!("BIN/SCENARIO/SCENA{scene:02}.EMI") {
                return Err(invalid());
            }
            let table = 0x801f0000 | u32::from(SCENE_TABLES[usize::from(scene)]);
            let routine = code.word(table + 4 * u32::from(state))?;
            if let std::collections::btree_map::Entry::Vacant(e) = states.entry(state) {
                e.insert(code.calls(routine)?);
            }
            if !states[&state]
                .external
                .iter()
                .any(|c| c.site == address && c.target == 0x801c7a54)
            {
                return Err(Error::Invalid(format!(
                    "unreachable SCENA{scene:02} call at {address:#010x} via {routine:#010x}"
                )));
            }
            let id = b.add(
                "boss-call",
                offset,
                size,
                format!("mode-{mode}/call-0x{address:08x}"),
            )?;
            let r = b.record_mut(&id);
            r.categories = vec!["boss".into()];
            r.pack = "linked-boss-appearance-verified".into();
            r.evidence_status = "consumer-qualified".into();
            r.evidence.push(format!("Primary state {state} at {table:#010x} calls {routine:#010x}. The path at {address:#010x} requests mode {mode} for AREA{area:03}. {condition}"));
            r.binding = Some(Box::new(Binding::BossCall {
                mode,
                address,
                selector,
                state,
                routine,
                condition: condition.into(),
            }));
        }
    }
    Ok(b.finish())
}

#[derive(Default)]
pub(crate) struct Overlays(BTreeMap<u8, Vec<u8>>);
impl Overlays {
    pub(crate) fn tables(&mut self, parent: &mut Resource, bytes: &[u8]) -> Result<Vec<Record>> {
        if parent.load_argument == Some(0x80096800) && parent.kind == "battle-logic" {
            for (i, addr) in SETUP.iter().enumerate() {
                let p = INITIALIZERS + 4 * (i + 1);
                if bytes.get(p..p + 4) != Some(&addr.to_le_bytes()) {
                    return Err(invalid());
                }
            }
            parent.evidence.push("0x800ABBA4 chooses ordinary slots or explicit formation and 0x800ABC10 calls the mode entry from 0x800B5108.".into());
        }
        if parent.source == "BIN/ETC/GAME.EMI" && parent.entry == Some(0) {
            return game(parent, bytes);
        }
        if parent.source.starts_with("BIN/SCENARIO/SCENA")
            && parent.load_argument == Some(0x801f6c00)
        {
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
            parent.decode = "partial-hud-consumers".into();
            parent
                .evidence
                .push("0x801E21EC,0x801EB298:nonzero-figure-handlers".into());
        }
        if parent.load_argument == Some(0x800c1800) && parent.emi_type == Some(0) {
            parent.kind = "boss-overlay".into();
            parent.storage = "battle-overlay-code".into();
            if self.0.insert(n, bytes.to_vec()).is_some() {
                return Err(invalid());
            }
            parent.decode = "boss-handlers-and-pose-tables-verified".into();
            parent.pack = "in-place-boss-graphics-verified".into();
            parent.evidence_status = "consumer-qualified".into();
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
        if n == 55 && parent.kind == "boss-overlay" {
            return crate::readers::combat::boss_part::records(parent, bytes);
        }
        Ok(Vec::new())
    }
}

fn candidate(mode: usize, area: u16) -> bool {
    ROUTES[mode - 1].0 == area || matches!((mode, area), (2 | 3, 22 | 23) | (7, 32))
}

const OVERLAY: u32 = 0x800c1800;

fn handler(code: &Code<'_>, dispatch: u8) -> Result<String> {
    let pc = OVERLAY + *OFFSETS.get(usize::from(dispatch)).ok_or_else(invalid)? as u32;
    let mut start = pc;
    let mut predicate = "";
    if dispatch == 26 {
        if code.word(pc + 16)? != 0x90430005
            || code.word(pc + 20)? != 0x24020004
            || code.word(pc + 44)? != 0x24050034
            || code.word(pc + 0x74)? != 0x24050033
        {
            return Err(invalid());
        }
        predicate = "Entity 4 tests flag 52 and the other entities test flag 51 before selecting the state table. ";
        start += 0xac;
    }
    let state = start + if dispatch == 26 { 12 } else { 16 };
    let load = code.word(state + 20)?;
    if code.word(start)? != 0x3c021f80
        || code.word(start + 4)? != 0x8c420044
        || code.word(state)? != 0x90420001
        || code.word(state + 8)? != 0x00021080
        || code.word(state + 12)? != 0x3c01800c
        || code.word(state + 16)? != 0x00220821
        || load >> 16 != 0x8c22
        || code.word(state + 28)? != 0x0040f809
    {
        return Err(invalid());
    }
    let table = 0x800c0000u32.wrapping_add_signed(i32::from(load as i16));
    let entry = code.word(table)?;
    code.word(entry)?;
    Ok(format!(
        "0x801E224C calls {pc:#010x} for class {dispatch}. {predicate}The entity byte at +1 indexes {table:#010x}. The first call after 0x800AC0E0 uses state zero at {entry:#010x}."
    ))
}

struct Mode {
    id: String,
    area: u16,
    formation: u8,
    archive: u8,
    overlay: usize,
    logic: usize,
}

fn ordinary(resources: &mut [Resource], r: &mut Record) -> Result<()> {
    for (slot, path, when) in [
        (6, "BIN/BATTLE/BATTLE.EMI", "below 8"),
        (7, "BIN/BATTLE/BATTLE2.EMI", "at least 8"),
    ] {
        for (kind, dependency, reason) in [
            (
                "battle-logic",
                "active-entity",
                "0x800ABC30 compacts the surviving 12-byte positions. 0x800ABCE0 builds the entity and uses the template key at +22. No survivor means no draw.",
            ),
            (
                "battle-interface",
                "figure-dispatch",
                "For an active entity in mode zero, 0x801E2234 indexes 0x801EB294 with dispatch zero and calls 0x801E31C8.",
            ),
            (
                "resident-animation-bank",
                "battle-load",
                "This loads the common battle bank. The enemy sprite still uses its retained AREA definition.",
            ),
        ] {
            let target = resources
                .iter_mut()
                .find(|v| v.source == path && v.kind == kind)
                .ok_or_else(invalid)?;
            if target.transfer.as_ref().is_none_or(|t| t.slot != slot) {
                return Err(invalid());
            }
            if dependency == "figure-dispatch" {
                crate::readers::combat::enemy_pose::ordinary(r, &target.id);
            }
            target.uses.push(r.id.clone());
            r.dependencies.push(Dependency::verified(
                dependency,
                &target.id,
                &format!(
                    "GAME 0x80197DD4 requests slot {slot} if signed 0x80146870 is {when}. {reason}"
                ),
            ));
        }
    }
    Ok(())
}

impl Overlays {
    pub(crate) fn associate(
        self,
        resources: &mut [Resource],
        records: &mut [Record],
        complete: bool,
    ) -> Result<()> {
        let code = self
            .0
            .iter()
            .map(|(&n, b)| Ok((n, Code::new(OVERLAY, b)?)))
            .collect::<Result<BTreeMap<_, _>>>()?;
        let mut files = BTreeMap::new();
        for (i, r) in resources.iter().enumerate() {
            if let Some(n) = number(&r.source)
                && r.evidence_status != "owner-qualified"
                && (r.emi_type == Some(0) || r.upload.is_some())
            {
                files.entry(n).or_insert_with(Vec::new).push(i);
            }
        }
        let mut formations = BTreeMap::new();
        let mut figures = BTreeMap::new();
        let mut calls = BTreeMap::<u8, Vec<String>>::new();
        for r in records.iter() {
            match r.binding.as_deref() {
                Some(Binding::Formation {
                    area,
                    row,
                    weight: 0,
                    ..
                }) => {
                    formations.insert((*area, *row), r.id.clone());
                }
                Some(Binding::Encounter {
                    area,
                    slot,
                    enemy_id,
                    ..
                }) => {
                    figures.insert((*area, *slot), (*enemy_id, r.id.clone()));
                }
                Some(Binding::BossCall { mode, .. }) => {
                    calls.entry(*mode).or_default().push(r.id.clone())
                }
                _ => {}
            }
        }
        let mut modes = BTreeMap::new();
        let mut reverse = BTreeMap::<String, Vec<String>>::new();
        for r in records.iter_mut() {
            let Some(&Binding::BossMode {
                mode,
                area,
                formation,
                slot,
                setup,
                ref archive,
                ..
            }) = r.binding.as_deref()
            else {
                continue;
            };
            let n = number(archive).ok_or_else(invalid)?;
            if !complete {
                link(
                    r,
                    "battle-load",
                    None,
                    format!("BOSS{n:03} is outside this capture."),
                );
                continue;
            }
            let users = calls.remove(&mode).ok_or_else(invalid)?;
            r.uses.extend(users);
            let row = formations.get(&(area, formation)).ok_or_else(invalid)?;
            r.dependencies.push(Dependency::verified("scripted-formation",row,"GAME 0x801C7A54 installs the mode. BATTLE 0x800ABFA0 uses its formation byte directly, without the ordinary rolls."));
            reverse.entry(row.clone()).or_default().push(r.id.clone());
            let indices = files.get(&n).ok_or_else(invalid)?;
            let member = |kind: &str| {
                indices
                    .iter()
                    .copied()
                    .find(|&i| resources[i].kind == kind)
                    .ok_or_else(invalid)
            };
            let overlay = member("boss-overlay")?;
            let logic = member("battle-logic")?;
            let bank = code.get(&n).ok_or_else(invalid)?;
            if bank.word(setup)? == 0 {
                return Err(invalid());
            }
            r.evidence.push(format!("GAME 0x80197DB0,0x80197DC4. BATTLE 0x800ABC10 calls {setup:#010x} from 0x800B5108 + 4 * {mode} in BOSS{n:03}."));
            for &i in indices {
                let resource = &mut resources[i];
                if resource.transfer.as_ref().is_none_or(|t| t.slot != slot) {
                    return Err(invalid());
                }
                resource.uses.push(r.id.clone());
                r.dependencies.push(Dependency::verified("battle-load",&resource.id,&format!("Nonzero mode {mode} requests BOSS{n:03} slot {slot}. A draw still needs an active entity.")));
            }
            modes.insert(
                mode,
                Mode {
                    id: r.id.clone(),
                    area,
                    formation,
                    archive: n,
                    overlay,
                    logic,
                },
            );
        }
        if complete
            && (!calls.is_empty() || modes.len() != ROUTES.len() || code.len() != DISC.len())
        {
            return Err(invalid());
        }
        for r in records.iter_mut() {
            match r.binding.as_deref() {
                Some(Binding::BossCall { mode, .. }) => {
                    if let Some(m) = modes.get(mode) {
                        r.dependencies.push(Dependency::verified("battle-mode",&m.id,"The reachable call to 0x801C7A54 supplies this mode in a0. Bypassing the call makes no request."));
                    } else {
                        link(
                            r,
                            "battle-mode",
                            None,
                            "The GAME mode table is outside this capture.".into(),
                        );
                    }
                }
                Some(Binding::Encounter { dispatch: 0, .. }) => {
                    if complete {
                        ordinary(resources, r)?
                    } else {
                        link(
                            r,
                            "active-entity",
                            None,
                            "The battle slot setup is outside this capture.".into(),
                        );
                    }
                }
                Some(Binding::Encounter { .. }) => {
                    if complete {
                        scripted(r, resources, &code, &modes, &figures, &mut reverse)?;
                    } else {
                        link(
                            r,
                            "active-entity",
                            None,
                            "The battle slot setup is outside this capture.".into(),
                        );
                        link(
                            r,
                            "figure-dispatch",
                            None,
                            "The selected overlay is outside this capture.".into(),
                        );
                    }
                }
                _ => {}
            }
        }
        for r in records {
            if let Some(users) = reverse.remove(&r.id) {
                r.uses.extend(users)
            }
        }
        if !reverse.is_empty() {
            return Err(invalid());
        }
        Ok(())
    }
}

fn scripted(
    r: &mut Record,
    resources: &mut [Resource],
    code: &BTreeMap<u8, Code<'_>>,
    modes: &BTreeMap<u8, Mode>,
    figures: &BTreeMap<(u16, u8), (u8, String)>,
    reverse: &mut BTreeMap<String, Vec<String>>,
) -> Result<()> {
    let Some(&Binding::Encounter {
        area,
        slot,
        dispatch,
        ref formations,
        ..
    }) = r.binding.as_deref()
    else {
        return Err(invalid());
    };
    let mut found = false;
    let mut live = false;
    for (&mode, m) in modes {
        let reload = match (area, slot, mode) {
            (92, 1, 26) => Some((
                0,
                88,
                89,
                "BOSS025 0x800C18E8 requires mode 26. 0x800C18FC reloads class 89 into the first actor. 0x800C1920 restores dispatch 30. Mode 27 instead copies position 1 with dispatch 31.",
            )),
            (134, 6, 38) => Some((
                5,
                149,
                150,
                "BOSS038 0x800C18A4 tests flag 2. When set, 0x800C18D4 reloads class 150 at entity number minus three after loading class 149. Both use dispatch 45. No position 2 or 3 host is allocated.",
            )),
            _ => None,
        };
        if reload.is_none()
            && (!candidate(usize::from(mode), area)
                || !formations.iter().any(|f| f[0] == m.formation))
        {
            continue;
        }
        let bank = code.get(&m.archive).ok_or_else(invalid)?;
        let (selected, why) = if let Some((base, old, new, reason)) = reload {
            let source = figures.get(&(area, base)).ok_or_else(invalid)?;
            if source.0 != old || figures.get(&(area, slot)).ok_or_else(invalid)?.0 != new {
                return Err(invalid());
            }
            r.dependencies
                .push(Dependency::verified("replacement-of", &source.1, reason));
            reverse
                .entry(source.1.clone())
                .or_default()
                .push(r.id.clone());
            if area == 92 {
                if bank.word(0x800c18fc)? != 0x0c02b086 || bank.word(0x800c1920)? != 0xa06200f0 {
                    return Err(invalid());
                }
                (30, reason)
            } else {
                if bank.word(0x800c18d4)? != 0x0c02b086 {
                    return Err(invalid());
                }
                (dispatch, reason)
            }
        } else if area == m.area {
            (
                dispatch,
                "The mode selects this AREA and row. 0x800AC754 takes the first matching handler and position. 0x800AC04C skips a missing match. Only a copy supplies the entity.",
            )
        } else if area == 32 {
            (
                dispatch,
                "Excluded. Mode 7 selects AREA002. AREA032 uses SCENA08 and has no Worker host.",
            )
        } else {
            (
                dispatch,
                "Excluded. SCENA01 0x801F873C selects state 9 for AREA022 and 0x801F8840 selects state 8 for AREA023. Sharing BOSS002 does not exchange the actors.",
            )
        };
        let target = &mut resources[m.overlay];
        let result = handler(bank, selected)?;
        if area == m.area {
            crate::readers::combat::enemy_pose::scripted(
                &mut r.dependencies,
                &target.id,
                m.archive,
                selected,
                slot,
                mode,
            )?;
        }
        reverse.entry(m.id.clone()).or_default().push(r.id.clone());
        target.uses.push(r.id.clone());
        r.dependencies.push(Dependency::verified(
            "candidate-mode",
            &m.id,
            &format!("Mode {mode} row {}. {why}", m.formation),
        ));
        r.dependencies.push(Dependency::verified(
            "figure-dispatch",
            &target.id,
            &format!("Mode {mode}. {why} {result}"),
        ));
        r.dependencies.push(Dependency::verified("active-entity",&resources[m.logic].id,&format!("Mode {mode}. {why} 0x800AC07C copies 0x74 bytes before hiding the field actor. 0x801E21C0 skips a zero activity byte.")));
        found = true;
        live |= area == m.area;
    }
    if !found || live != (area != 32) {
        return Err(invalid());
    }
    r.evidence.push(format!(
        "0x{:08X}:class-{dispatch}-callback-0x{:08X}",
        0x801eb298 + 4 * usize::from(dispatch),
        OVERLAY as usize + OFFSETS[usize::from(dispatch)]
    ));

    Ok(())
}
