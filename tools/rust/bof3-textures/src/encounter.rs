use crate::{
    Error, Result,
    catalog::{Dependency, Resource},
    graphics::Field,
    record::{Binding, Builder, CoordinateSpace, Record},
    scene::{Cast, tag},
};

const ROWS: usize = 8;
const ROW_SIZE: usize = 9;
const TEMPLATES: usize = ROWS * ROW_SIZE;
const STRIDE: usize = 0x88;

pub const THRESHOLDS: [u8; ROWS] = [16, 16, 16, 10, 8, 6, 4, 2];
const ENTITY_SIZE: usize = 0x98;
const CAPACITY: usize = 30;

fn invalid() -> Error {
    Error::Invalid("invalid encounter formation, figure or position source".into())
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Candidate {
    pub position: u8,
    pub template: u8,
    pub sprite_id: u16,
    pub clearance: [u8; 2],
}

#[derive(Clone, Debug, PartialEq, Eq)]
pub struct HostCopy {
    pub position: u8,
    pub template: u8,
    pub destination: u8,
    pub entity: Option<u8>,
    pub draw: Option<[u8; 0x74]>,
}

impl HostCopy {
    pub fn initial_entity(&self, facing: u8) -> Option<[u8; 0x74]> {
        let mut body = self.draw?;
        body[1..8].fill(0);
        body[5] = self.destination.wrapping_add(3);
        body[8] = facing ^ 2;
        body[0x0c..0x24].fill(0);
        body[0x29] = 4;
        body[0x2b] = 0;
        body[0x48] = 0;
        body[0x5c..0x60].fill(0);
        Some(body)
    }
}

pub struct Table<'a> {
    rows: &'a [[u8; ROW_SIZE]],
    templates: &'a [[u8; STRIDE]],
}

impl<'a> Table<'a> {
    pub fn decode(bytes: &'a [u8]) -> Result<Self> {
        if bytes.len() != TEMPLATES + ROWS * STRIDE {
            return Err(invalid());
        }
        let rows = bytes[..TEMPLATES].as_chunks::<ROW_SIZE>().0;
        let templates = bytes[TEMPLATES..].as_chunks::<STRIDE>().0;
        let mut used = [false; ROWS];
        let mut total = 0u8;
        for row in rows {
            total = total.checked_add(row[ROWS]).ok_or_else(invalid)?;
            for &id in &row[..ROWS] {
                if id == 255 {
                    continue;
                }
                let i = usize::from(id);
                let class = templates.get(i).ok_or_else(invalid)?;
                let host = class[22..24] == [255, 255];
                if host != (row[ROWS] == 0) || host != (class[0x84] != 0) {
                    return Err(invalid());
                }
                used[i] = true;
            }
        }
        for (i, class) in templates.iter().enumerate() {
            if used[i] != class.iter().any(|&b| b != 0) {
                return Err(invalid());
            }
        }
        if total < 16 && rows[0][..ROWS] != [255; ROWS] {
            return Err(invalid());
        }
        Ok(Self { rows, templates })
    }

    pub fn row(&self, random: u8) -> u8 {
        let roll = (random & 15) + 1;
        let mut sum = 0;
        for (i, row) in self.rows.iter().enumerate() {
            sum += row[ROWS];
            if sum >= roll {
                return i as u8;
            }
        }
        0
    }

    pub fn ordinary(&self, random: u8, mut next: impl FnMut() -> u8) -> Vec<Candidate> {
        let row = &self.rows[usize::from(self.row(random))];
        let mut choices = Vec::new();
        for (i, &key) in row[..ROWS].iter().enumerate() {
            if key == 255 || (next() & 15) + 1 > THRESHOLDS[i] {
                continue;
            }
            let class = &self.templates[usize::from(key)];
            choices.push(Candidate {
                position: i as u8,
                template: key,
                sprite_id: u16::from_le_bytes([class[22], class[23]]),
                clearance: [class[0x82], class[0x83]],
            });
        }
        choices
    }

    pub fn scripted(&self, row: u8, entities: &mut [u8]) -> Result<Vec<HostCopy>> {
        let row = self.rows.get(usize::from(row)).ok_or_else(invalid)?;
        if row[ROWS] != 0 || entities.len() != CAPACITY * ENTITY_SIZE {
            return Err(invalid());
        }
        let entries = entities.as_chunks_mut::<ENTITY_SIZE>().0;
        let mut copies = Vec::new();
        for (position, &template) in row[..ROWS].iter().enumerate() {
            if template == 255 {
                continue;
            }
            let position = position as u8;
            let entity = entries
                .iter()
                .position(|e| e[6] == 7 && e[0x92] == position);
            let draw = entity.map(|i| {
                let mut body = [0; 0x74];
                body.copy_from_slice(&entries[i][..0x74]);
                entries[i][0] |= 0x40;
                body
            });
            copies.push(HostCopy {
                position,
                template,
                destination: copies.len() as u8,
                entity: entity.map(|i| i as u8),
                draw,
            });
        }
        Ok(copies)
    }
}

pub(crate) fn formations(
    area: u16,
    parent: &Resource,
    source: &[u8],
    figures: &mut [Record],
) -> Result<Vec<Record>> {
    let table = Table::decode(source)?;
    let mut builder = Builder::new(parent, source, CoordinateSpace::EntryPayload);
    let mut cumulative = 0u16;
    for (slot, row) in source[..TEMPLATES]
        .as_chunks::<ROW_SIZE>()
        .0
        .iter()
        .enumerate()
    {
        let weight = row[ROWS];
        let first = cumulative + 1;
        cumulative += u16::from(weight);
        if cumulative > 255 {
            return Err(Error::Invalid(
                "US encounter weights exceed the selector byte".into(),
            ));
        }
        let templates: [Option<u8>; ROWS] =
            std::array::from_fn(|i| (row[i] != 255).then_some(row[i]));
        if templates.iter().all(Option::is_none) && weight == 0 {
            continue;
        }
        let id = builder.add(
            "encounter-formation",
            slot * ROW_SIZE,
            ROW_SIZE,
            format!("area-{area}/formation-{slot}"),
        )?;
        let record = builder.record_mut(&id);
        record.categories.clear();
        record.pack = "linked-figure-edits-verified".into();
        record.evidence_status = "consumer-qualified".into();
        record.evidence.extend([
            "GAME#0@0x801C6A7C,0x801C6AEC,0x801CD770:cumulative-weight-and-position-rolls-at-0x801463DC".into(),
            "BATTLE#15@0x800ABC30,0x800ABCE0:active-12-byte-slots-template-and-Q16-XY".into(),
            "BATTLE#15@0x800ABF5C:nonzero-mode-uses-explicit-row".into(),
        ]);
        let rolls = (0..16)
            .filter(|&v| usize::from(table.row(v)) == slot)
            .collect::<Vec<_>>();
        let normal_rolls = rolls
            .first()
            .zip(rolls.last())
            .map(|(&a, &b)| [a + 1, b + 1]);
        if normal_rolls
            != (first <= cumulative.min(16)).then_some([first as u8, cumulative.min(16) as u8])
        {
            return Err(invalid());
        }
        record.uses.push(if area==32 && slot==7 {
            "Stored Worker row. AREA032 +0x140C requests SCENA08. Only SCENA00 in AREA002 requests mode 7. No US caller selects this row.".into()
        } else if weight==0 {
            "Scripted row. The mode supplies the row directly and each nonempty position searches 30 field entities in order.".into()
        }else if normal_rolls.is_none(){
            "Stored row after cumulative weight 16. No ordinary roll or US boss mode selects it.".into()
        }else{
            "For each non-255 position draw another value 1..16. A passing threshold still requires placement and clearance. BATTLE compacts survivors in position order.".into()
        });
        for (position, template) in templates.iter().enumerate() {
            let Some(key) = template else { continue };
            let figure = figures
                .iter_mut()
                .find(|f| matches!(f.binding.as_deref(), Some(Binding::Encounter { slot, .. }) if slot == key))
                .ok_or_else(|| {
                    Error::Invalid(format!("AREA{area:03} formation {slot} references empty template {key}"))
                })?;
            for role in &figure.categories {
                tag(&mut record.categories, role);
            }
            if !figure.uses.contains(&id) {
                figure.uses.push(id.clone());
            }
            record.dependencies.push(crate::catalog::Dependency {
                kind: "encounter-template".into(),
                target: Some(figure.id.clone()),
                status: "verified".into(),
                reason: format!("Position {position} names template {key}. Edit its linked graphics. Changing the template or its weight would change gameplay."),
            });
        }
        record.binding = Some(Box::new(Binding::Formation {
            area,
            row: slot as u8,
            templates,
            weight,
            normal_rolls,
            position_thresholds: THRESHOLDS,
        }));
    }
    Ok(builder.finish())
}

pub(crate) fn figures(
    area: u16,
    index: usize,
    source: &[u8],
    resources: &mut [Resource],
    cast: &Cast,
    actors: &mut [Record],
    script: &[u8],
) -> Result<Vec<Record>> {
    let table = Table::decode(source)?;
    let parent = &mut resources[index];
    parent.kind = "encounter-table".into();
    parent.storage = "area-encounters".into();
    parent.decode = "formation-and-sprite-keys-verified".into();
    parent.evidence.extend([
        "BIN/BATTLE/BATTLE.EMI#15@0x800ABF5C:formation-rows".into(),
        "BIN/BATTLE/BATTLE.EMI#15@0x800AC218:class-record-copy".into(),
        "BIN/BATTLE/BATTLE.EMI#15@0x800ABD34,0x800ABEB4:stride-and-sprite-key".into(),
    ]);
    parent.evidence_status = "consumer-qualified".into();
    parent.evidence.push("GAME 0x801C6178 selects a row, 0x801C61B4 aborts on zero positions. 0x801C61D8, 0x801C61FC, 0x801C6220 and 0x801C6318 apply field, placement, party and final clearance checks.".into());
    let mut empty = true;
    for (i, class) in table.templates.iter().enumerate() {
        if class.iter().all(|&v| v == 0) {
            continue;
        }
        empty = false;
        if class[0x84] != 0 {
            tag(&mut parent.categories, "boss");
            continue;
        }
        tag(&mut parent.categories, "enemy");
        let key = u16::from_le_bytes([class[22], class[23]]);
        let d = cast.definitions.select(key).ok_or_else(invalid)?;
        parent.graphics.choice(
            TEMPLATES + i * STRIDE + 22,
            Field::EncounterSprite,
            table.templates.iter().filter_map(|other| {
                if other[0x84] != 0 || other.iter().all(|&v| v == 0) {
                    return None;
                }
                let id = u16::from_le_bytes([other[22], other[23]]);
                let candidate = cast.definitions.select(id)?;
                (candidate.group == d.group
                    && candidate.page == d.page
                    && candidate.v_base == d.v_base
                    && candidate.indexed_8bit == d.indexed_8bit
                    && crate::lookup::attributes(id) == crate::lookup::attributes(key)
                    && matches!(key, 717 | 737) == matches!(id, 717 | 737))
                .then_some(id)
            }),
        );
    }
    parent.findings.clear();
    if empty {
        tag(&mut parent.categories, "enemy");
        parent.pack = "fixed-empty-encounter-verified".into();
        parent.findings.push("Eight empty rows and zero class data. The fallback selects row zero, consumes no position rolls and declines the encounter.".into());
    } else {
        parent.pack = if parent.graphics.choices.is_empty() {
            "linked-appearance-verified"
        } else {
            "encounter-sprites-verified"
        }
        .into();
        parent.findings.push("Weights, position templates, stats, dispatch numbers and mode selection are fixed. Use a listed sprite or edit the linked definition and host graphics.".into());
    }
    let mut builder = Builder::new(&resources[index], source, CoordinateSpace::EntryPayload);
    for (slot, row) in source[TEMPLATES..]
        .as_chunks::<STRIDE>()
        .0
        .iter()
        .enumerate()
    {
        if row.iter().all(|&value| value == 0) {
            continue;
        }
        let name: String = row[..8]
            .iter()
            .take_while(|&&v| v != 0)
            .map(|&v| if v == 0xff { ' ' } else { char::from(v) })
            .collect();
        let id = builder.add(
            "encounter-figure",
            TEMPLATES + slot * STRIDE,
            STRIDE,
            format!("area-{area}/slot-{slot}/enemy-{}/{}", row[8], name),
        )?;
        let record = builder.record_mut(&id);
        record.pack = if resources[index]
            .graphics
            .choices
            .iter()
            .any(|c| c.offset == record.offset + 22)
        {
            "parent-package-controls-edits"
        } else {
            "linked-appearance-verified"
        }
        .into();
        record.evidence_status = "consumer-qualified".into();
        let mut formations = Vec::new();
        for (formation, group) in source[..TEMPLATES]
            .as_chunks::<ROW_SIZE>()
            .0
            .iter()
            .enumerate()
        {
            for (position, &key) in group[..8].iter().enumerate() {
                if usize::from(key) == slot {
                    formations.push([formation as u8, position as u8]);
                }
            }
        }
        let key = u16::from_le_bytes([row[22], row[23]]);
        let dispatch = row[0x84];
        let sprite_id = if key != u16::MAX {
            record.categories = vec!["enemy".into()];
            record.evidence.extend([
                "BIN/BATTLE/BATTLE.EMI#15@0x800ABBA4,0x800ABEB8:zero-mode-class-definition".into(),
                "SLUS_004.22@0x8014DD3C,0x8014D878:definition-and-program".into(),
            ]);
            Some(key)
        } else {
            record.categories = vec!["boss".into()];
            record.evidence.extend([
                "BIN/BATTLE/BATTLE.EMI#15@0x800AC654:class-dispatch-code".into(),
                "BIN/BATTLE/BATTLE.EMI#3@0x801E2170,0x801E2234:conditional-handler".into(),
            ]);
            let script_id = &resources
                .iter()
                .find(|r| r.kind == "area-initializer")
                .ok_or_else(invalid)?
                .id;
            host(record, &formations, actors, area, script, script_id)?
        };
        let (definition, clut) = if let Some(sprite) = sprite_id {
            cast.associate(resources, record, sprite, &[])
        } else {
            (None, None)
        };
        let arena = resources
            .iter()
            .find(|r| r.area_surface.is_some())
            .ok_or_else(invalid)?;
        record.dependencies.push(Dependency::verified("arena",&arena.id,if key==u16::MAX{
            "BATTLE 0x800AC07C copies the host's position and height on a match. A failed search supplies no geometry."
        }else{
            "GAME 0x801C6BB4 tries up to 49 offsets per enabled position. BATTLE 0x800ABE84 samples 0x8015477C at the accepted Q16 coordinates in this retained AREA."
        }));
        record.binding = Some(Box::new(Binding::Encounter {
            area,
            slot: slot as u8,
            enemy_id: row[8],
            name,
            formations,
            class_key: key,
            sprite_id,
            dispatch,
            variant: row[0x85],
            group: definition.map(|d| d.group),
            clut,
            page: definition.map(|d| d.page),
            v_base: definition.map(|d| d.v_base),
        }));
    }
    Ok(builder.finish())
}

fn host(
    record: &mut Record,
    formations: &[[u8; 2]],
    actors: &mut [Record],
    area: u16,
    script: &[u8],
    script_id: &str,
) -> Result<Option<u16>> {
    record.evidence.extend([
        "BIN/ETC/GAME.EMI#0@0x801A623C,0x801A64EC:handler-7-position".into(),
        "BIN/BATTLE/BATTLE.EMI#15@0x800ABFBC,0x800AC754,0x800AC07C:field-entity-copy".into(),
    ]);
    if area == 85 {
        let bytes = |at: usize, n: usize| crate::area::bytes(script, at, n);
        let word =
            |at| -> Result<u32> { Ok(u32::from_le_bytes(bytes(at, 4)?.try_into().unwrap())) };
        let directory = usize::from(crate::scene::DIRECTORIES[85]);
        if formations != [[7, 0]]
            || word(directory + 16)? != 0x801f3fb0
            || word(0x13b8)? != 0x801f3e64
            || word(directory + 60)? != 0x801f429c
            || word(0x16b0)? != 0x801f3af8
            || word(0x16a4)? != 0x801f38d0
            || bytes(0x12bc, 2)? != [0xde, 5]
            || bytes(0x12c4, 2)? != [0xde, 2]
            || word(0xf0c)? != 0x24040184
            || word(0xcd8)? != 0x24030007
            || word(0xcdc)? != 0xa0430006
            || word(0xcec)? != 0xa0400092
        {
            return Err(invalid());
        }
        let party = actors
            .iter_mut()
            .find(|r| {
                matches!(
                    r.binding.as_deref(),
                    Some(Binding::AreaParty {
                        identifier: 2,
                        slot: 2,
                        ..
                    })
                ) && r.offset == 0x11b6
            })
            .ok_or_else(invalid)?;
        tag(&mut party.categories, "boss");
        party.uses.push(record.id.clone());
        record.dependencies.push(Dependency::verified("host-actor",&party.id,"The handler-6 field actor uses script 2. DE 05 clears streaming and selects resident ID 388 program 0. DE 02 changes the handler to 7 and position to 0. If either allocation or promotion is skipped, no such host is copied."));
        let lookup = crate::record::entry_id(&party.parent, "sprite-lookup", 0xf0c);
        record.dependencies.push(Dependency::verified("host-lookup",&lookup,"AREA085 0x801F3B14 changes the actor's definition before promotion. The selected group supplies the boss's programs."));
        record.evidence.push("GAME 0x801A67F0,0x801A140C,0x801AAA9C. AREA085 +0x1264, +0x12BC, +0x12C4, 0x801F3AF8, 0x801F38D0.".into());
        return Ok(Some(388));
    }
    let mut ids = std::collections::BTreeSet::new();
    for &[formation, position] in formations {
        let mut found = false;
        for actor in actors.iter_mut() {
            let Some(Binding::AreaActor {
                battle_position: Some(slot),
                sprite_id,
                ..
            }) = actor.binding.as_deref()
            else {
                continue;
            };
            if *slot != position {
                continue;
            }
            found = true;
            ids.insert(*sprite_id);
            actor.uses.push(record.id.clone());
            tag(&mut actor.categories, "boss");
            record.dependencies.push(Dependency::verified("host-actor",&actor.id,&format!(
                "Row {formation} position {position}. After the guards and allocation, the first of 30 records with handler 7 and this position supplies 0x74 bytes. The search itself ignores byte zero."
            )));
        }
        if !found {
            let why = match (area, formation, position) {
                (32, 7, 0) if script.get(0x140c..0x140f) == Some(&[0xf0, 0, 8]) => {
                    "SCENA08 has no Worker call. No handler-7 actor is installed."
                }
                (134, 7, 2 | 3) => {
                    "Only positions 0 and 1 are installed. 0x800AC04C skips the copy and count increment. BOSS038 may reload the class into an existing actor."
                }
                _ => return Err(invalid()),
            };
            record.dependencies.push(Dependency::verified("host-actor",script_id,&format!("Row {formation} position {position} has no matching host in this initializer. {why}")));
        }
    }
    if ids.len() > 1 {
        return Err(invalid());
    }
    Ok(ids.pop_first())
}
