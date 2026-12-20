use crate::{
    Error, Result,
    catalog::Resource,
    record::{Binding, Builder, CoordinateSpace, Record},
    scene::{Cast, link, tag},
};

const ROWS: usize = 8;
const ROW_SIZE: usize = 9;
const TEMPLATES: usize = ROWS * ROW_SIZE;
const STRIDE: usize = 0x88;

pub(crate) fn formations(
    area: u16,
    parent: &Resource,
    source: &[u8],
    figures: &mut [Record],
) -> Result<Vec<Record>> {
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
        record.pack = "preservation-only".into();
        record.evidence_status = "conditional".into();
        record.evidence.extend([
            "GAME#0@0x801C6AEC,0x801CD770:position-rolls-1-to-16-and-0x801463DC".into(),
            "BATTLE#15@0x800ABC30,0x800ABCE0:active-12-byte-slots-template-and-Q16-XY".into(),
            "BATTLE#15@0x800ABF5C:nonzero-mode-uses-explicit-row".into(),
        ]);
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
                reason: format!("Position {position} names template {key}. Placement, activity and loading are runtime decisions."),
            });
        }
        record.binding = Some(Box::new(Binding::Formation {
            area,
            row: slot as u8,
            templates,
            weight,
            normal_rolls: (first <= cumulative.min(16))
                .then_some([first as u8, cumulative.min(16) as u8]),
            position_thresholds: [16, 16, 16, 10, 8, 6, 4, 2],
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
) -> Result<Vec<Record>> {
    if source.len() != TEMPLATES + ROWS * STRIDE {
        return Err(Error::Invalid("invalid area encounter extent".into()));
    }
    let parent = &mut resources[index];
    parent.kind = "encounter-table".into();
    parent.storage = "area-encounters".into();
    parent.decode = "formation-and-sprite-keys-verified".into();
    parent.evidence.extend([
        "BIN/BATTLE/BATTLE.EMI#15@0x800ABF5C:formation-rows".into(),
        "BIN/BATTLE/BATTLE.EMI#15@0x800AC218:class-record-copy".into(),
        "BIN/BATTLE/BATTLE.EMI#15@0x800ABD34,0x800ABEB4:stride-and-sprite-key".into(),
    ]);
    parent.findings = vec![
        "Encounter data is read-only. Formation selection and live entity state are conditional."
            .into(),
    ];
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
        record.pack = "preservation-only".into();
        record.evidence_status = "conditional".into();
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
            link(
                record,
                "active-entity",
                None,
                format!(
                    "Dispatch {dispatch} requires a live position match. If none exists, 0x800AC04C skips the copy and count increment."
                ),
            );
            host(record, &formations, actors)
        };
        let (definition, clut) = if let Some(sprite) = sprite_id {
            cast.associate(resources, record, sprite, &[])
        } else {
            (None, None)
        };
        link(
            record,
            "arena",
            resources.iter().find(|r| r.area_surface.is_some()).map(|r| r.id.clone()),
            "Host geometry read at 0x8015477C by BATTLE 0x800ABE84. Display depends on the retained area and camera.".into(),
        );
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

fn host(record: &mut Record, formations: &[[u8; 2]], actors: &mut [Record]) -> Option<u16> {
    record.evidence.extend([
        "BIN/ETC/GAME.EMI#0@0x801A623C,0x801A64EC:handler-7-position".into(),
        "BIN/BATTLE/BATTLE.EMI#15@0x800ABFBC,0x800AC754,0x800AC07C:field-entity-copy".into(),
    ]);
    let mut ids = std::collections::BTreeSet::new();
    let mut missing = false;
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
            link(
                record,
                "host-actor",
                Some(actor.id.clone()),
                format!(
                    "Formation {formation} position {position} copies 0x74 bytes from the first active handler-7 match. Requires nonzero battle mode, area guards and unchanged entity draw fields."
                ),
            );
        }
        if !found {
            missing = true;
            link(
                record,
                "host-actor",
                None,
                format!(
                    "Formation {formation} position {position} has no local handler-7 initializer."
                ),
            );
        }
    }
    if missing || ids.len() != 1 {
        None
    } else {
        ids.pop_first()
    }
}
