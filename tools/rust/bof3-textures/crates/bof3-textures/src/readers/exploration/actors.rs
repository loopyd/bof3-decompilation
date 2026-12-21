use crate::{
    Error, Result,
    catalog::record::{Binding, Builder, Record},
    catalog::{Dependency, Resource},
    readers::combat::{
        graphics::{Field, Layout},
        scene::{Cast, Operation, tag},
        stream_family::SELECTORS,
    },
    readers::exploration::area,
};
use std::collections::{BTreeMap, BTreeSet};

fn invalid(reason: &str) -> Error {
    Error::Invalid(format!("area actors: {reason}"))
}

pub(crate) fn party(builder: &mut Builder<'_>, area: u16, op: Operation<'_>) -> Result<()> {
    let d = op.data;
    let (identifier, slot, selector) = (d[1], d[15], d[0] & 15);
    if identifier > 10 || slot >= 3 || selector > 7 {
        return Err(invalid("party root, slot or direction"));
    }
    let id = builder.add(
        "area-party",
        op.offset,
        16,
        format!("area-{area}/party-{identifier}/slot-{slot}"),
    )?;
    let r = builder.record_mut(&id);
    r.categories = vec!["field-character".into()];
    r.binding = Some(Box::new(Binding::AreaParty {
        area,
        identifier,
        slot,
        selector,
        flags: d[11],
        guards: op.guards,
    }));
    r.evidence.extend([
        "GAME#0@0x801A65C0,0x801A6604,0x801A6608:limit-30-identifier-slot".into(),
        "SLUS@0x8015BAE8,0x8015BB88:handler-six-uses-raw-direction".into(),
    ]);
    r.dependencies.push(Dependency {
        kind: "field-party".into(),
        target: None,
        status: "unresolved".into(),
        reason: "Requires the installed PLCHAR bank and hint.".into(),
    });
    Ok(())
}

pub(crate) fn initial(
    cast: &Cast,
    bank: &[u8],
    resources: &[Resource],
    record: &mut Record,
    script: &[u8],
    selectors: &[u8],
) -> Result<Option<crate::readers::combat::resident::Startup>> {
    let data = area::bytes(script, record.offset, record.size)?;
    let area = area::source_request(&record.source)
        .ok_or_else(|| invalid("actor outside an area"))?
        .index;
    let key = u16::from_be_bytes([data[1], data[2]]);
    if data[0] >> 4 == 9 {
        let mask = 1u8 << (data[8] & 7);
        let at = 0x80144fc4u32 + u32::from(data[8] >> 3);
        let set = if data[12] & 1 != 0 {
            "deactivate without selecting a program"
        } else {
            "select 1 after the optional whole-tile write"
        };
        record.dependencies.push(Dependency::verified(
            "saved-state",
            &record.parent,
            &format!(
                "GAME 0x801A7644 checks {at:#010x} mask {mask:#x}. Clear selects 0. If set, {set}."
            ),
        ));
    }
    let (flags, _, _) = crate::readers::combat::scene::selection(data);
    let hidden = data[0] >> 4 <= 7 && flags & 1 != 0;
    if hidden {
        record
            .evidence
            .push("GAME#0@0x801A49AC,0x801A49CC:flag-1-sets-entity-bit-0x40".into());
        record
            .evidence
            .push("SLUS@0x8014C510,0x8014C514:skip-hidden-before-cell".into());
    }
    let Some(def) = cast.definitions.select(key) else {
        if (area, record.offset, key) != (127, 194, 20) || !hidden || selectors != [0] {
            return Err(invalid("unknown actor lookup miss"));
        }
        record
            .evidence
            .push("GAME#0@0x801A4AA8,0x801A4DD8,0x801A4DE0:lookup-result-unused".into());
        for e in &mut record.dependencies {
            if e.target.is_some() {
                continue;
            }
            let (target, reason) = match e.kind.as_str() {
                "sprite-definition" => (
                    &resources[cast.table].id,
                    "No ID 20. SLUS 0x8014DE68 returns one and leaves the previous page, V, CLUT and group in this slot.",
                ),
                "animation" => (
                    &resources[cast.bank].id,
                    "GAME clears +0x24. Selector 0 reads the normal bank through the retained group at +0x2C. The hidden slot produces no initial cell draw.",
                ),
                "palette" | "texture-source" => (
                    &record.parent,
                    "The failed lookup installs no new draw state. Flag 1 prevents an initial packet, so no texture or CLUT is sampled.",
                ),
                _ => return Err(invalid("unexplained missing actor link")),
            };
            *e = Dependency::verified(&e.kind, target, reason);
        }
        return Ok(Some(
            crate::readers::combat::resident::Startup::RetainedGroup,
        ));
    };
    let group = cast
        .resident
        .groups
        .get(usize::from(def.group))
        .ok_or_else(|| invalid("invalid group"))?;
    let mut startup = None;
    for &selector in selectors {
        if group.programs.get(usize::from(selector)).is_some() {
            continue;
        }
        let lookup = group.offset + 2 * usize::from(selector);
        let destination = group.offset + area::half(bank, lookup)?;
        let expected = match (area, key, selector, hidden) {
            (4, 13, 4, false) => 10054,
            (10, 37, 5, true) => 25970,
            (23, 227, 4, true) => 58000,
            (24, 97, 4, true) => 11438,
            (95 | 96, 74, 4, true) => 38980,
            _ => return Err(invalid("unknown unchecked selector")),
        };
        if destination != expected || startup.is_some() {
            return Err(invalid("unexpected unchecked address"));
        }
        let read = crate::readers::combat::resident::Startup::read(bank, lookup, destination)?;
        let dep = record
            .dependencies
            .iter_mut()
            .find(|e| e.kind == "animation" && e.target.is_none())
            .ok_or_else(|| invalid("missing unchecked selector"))?;
        *dep = Dependency::verified(
            "animation",
            &resources[cast.bank].id,
            &format!(
                "SLUS 0x8014D8A0 reads group {} + 2*{selector} outside the {} pointer slots. {} {}",
                def.group,
                group.programs.len(),
                read.description(),
                if hidden {
                    "Hidden until a later state change. No initial texture fetch."
                } else {
                    "The first behavior update replaces this state before the actor draw."
                }
            ),
        );
        record.evidence.push(
            "SLUS@0x8014D8A0,0x8014D928,0x8014DBB4,0x8014DBE4,0x8014DBFC:unchecked-initial-reads"
                .into(),
        );
        if !hidden {
            let slot = usize::from(data[16]);
            let pointer = |at| -> Result<usize> {
                let p = u32::from_le_bytes(area::bytes(script, at, 4)?.try_into().unwrap());
                Ok(p.checked_sub(0x801f2c00)
                    .ok_or_else(|| invalid("local script pointer"))? as usize)
            };
            let directory =
                usize::from(crate::readers::combat::scene::DIRECTORIES[usize::from(area)]);
            let start = pointer(pointer(directory + 16)? + 4 * slot)?;
            if data[10] != 7 || data[11] == 0 || area::bytes(script, start, 2)? != [14, 0] {
                return Err(invalid("missing first program replacement"));
            }
            record.evidence.push(format!("GAME#0@0x801A0968,0x801A3410,0x801A355C,0x801A140C,0x801A94D0,0x801A9600:script-{start:#x}-0E00"));
            let program = crate::catalog::record::entry_id(
                &resources[cast.bank].id,
                "animation-program",
                group.programs[0].offset(),
            );
            record.dependencies.push(Dependency::verified("animation",&program,"Update 7 applies the attachment transform and enters the behavior interpreter with byte 9 clear and speed nonzero. The first instruction selects program zero."));
        }
        startup = Some(read);
    }
    Ok(startup)
}
fn count(cast: &Cast, id: u16) -> usize {
    cast.definitions
        .select(id)
        .and_then(|d| cast.resident.groups.get(usize::from(d.group)))
        .map_or(0, |g| g.programs.len())
}

fn options(cast: &Cast, id: u16, limit: u16) -> Vec<u16> {
    let n = count(cast, id);
    cast.definitions
        .definitions
        .iter()
        .filter(|d| {
            d.id <= limit
                && n != 0
                && count(cast, d.id) >= n
                && crate::readers::exploration::lookup::attributes(d.id)
                    == crate::readers::exploration::lookup::attributes(id)
        })
        .map(|d| d.id)
        .collect()
}

fn actor_fields(layout: &mut Layout, cast: &Cast, record: &Record, source: &[u8]) {
    let at = record.offset;
    match record.binding.as_deref() {
        Some(Binding::AreaParty { flags, .. }) => {
            layout.choice(at, Field::ActorProgram, 0..8);
            if flags & 8 != 0 {
                layout.choice(at + 11, Field::ActorMirror, [0, 1]);
            }
        }
        Some(Binding::AreaActor {
            handler,
            sprite_id,
            argument,
            flags,
            selectors,
            ..
        }) => {
            let n = count(cast, *sprite_id);
            if selectors.iter().any(|&s| usize::from(s) >= n) {
                return;
            }
            if *handler == 9 || *handler == 8 || flags & 8 != 0 {
                let off = match handler {
                    0..=4 => 13,
                    5 | 7 => 12,
                    _ => 11,
                };
                layout.choice(at + off, Field::ActorMirror, [0, 1]);
                if *handler != 9 {
                    layout.choice(at, Field::ActorProgram, 0..n.min(16) as u16);
                }
            } else {
                let mut data = source[at..at + record.size].to_vec();
                let limit = if *argument < 8 { 8 } else { 16 };
                layout.choice(
                    at,
                    Field::ActorDirection,
                    (0..limit).filter_map(|i| {
                        data[0] = (*handler << 4) | i;
                        let (_, selectors, _) = crate::readers::combat::scene::selection(&data);
                        selectors
                            .iter()
                            .all(|&s| usize::from(s) < n)
                            .then_some(u16::from(i))
                    }),
                );
            }
        }
        Some(Binding::AreaController {
            selector, argument, ..
        }) => match *selector {
            23 => layout.choice(
                at + 6,
                Field::ControllerSprite,
                options(cast, u16::from(*argument), 255),
            ),
            48 => layout.choice(
                at + 6,
                Field::ControllerMesh,
                0..layout.meshes.len().min(256) as u16,
            ),
            _ => {}
        },
        _ => {}
    }
}

pub(crate) fn choices(
    resources: &mut [Resource],
    script: usize,
    cast: &Cast,
    records: &mut [Record],
    actors: &mut [Record],
    source: &[u8],
) -> Result<()> {
    let parent = &mut resources[script];
    for r in records.iter_mut().filter(|r| r.parent == parent.id) {
        let Some(Binding::SpriteLookup {
            sprite_id,
            call,
            rows,
            ..
        }) = r.binding.as_deref()
        else {
            continue;
        };
        let layout = &mut parent.graphics;
        let before = layout.choices.len();
        for row in rows {
            layout.choice(
                row.offset,
                Field::LookupProgram,
                0..count(cast, *sprite_id).min(128) as u16,
            );
            if row.mirror.is_some() {
                layout.choice(row.offset + 1, Field::LookupMirror, [0, 1]);
            }
        }
        if *call == 0x801f3b10 {
            layout.choice(
                r.offset + 6,
                Field::AttachmentProgram,
                0..count(cast, *sprite_id).min(128) as u16,
            );
        } else {
            layout.choice(
                r.offset,
                Field::SpriteLookup,
                options(cast, *sprite_id, 0x7fff),
            );
        }
        r.pack = if layout.choices.len() == before {
            "fixed-lookup-verified"
        } else {
            "parent-package-controls-edits"
        }
        .into();
    }
    for r in actors {
        let before = parent.graphics.choices.len();
        actor_fields(&mut parent.graphics, cast, r, source);
        r.pack = if before == parent.graphics.choices.len() {
            "fixed-initializer-verified"
        } else {
            "parent-package-controls-edits"
        }
        .into();
    }
    parent.pack = if parent.graphics.is_empty() {
        "fixed-operations-verified"
    } else {
        "graphics-fields-verified"
    }
    .into();
    crate::readers::combat::graphics::decode(parent, source)?;
    Ok(())
}

pub(crate) fn classify(
    resources: &mut [Resource],
    records: &mut [Record],
    owners: &BTreeMap<String, usize>,
) -> Vec<Record> {
    let mut copies = Vec::new();
    for record in records {
        if !record
            .categories
            .iter()
            .any(|c| c == "unclassified-graphics")
        {
            continue;
        }
        let Some(Binding::SpriteDefinition {
            definition,
            first_match,
            ..
        }) = record.binding.as_deref()
        else {
            continue;
        };
        let (role, appearance) = match (definition.id, *first_match) {
            (27, false) => ("textured-effect", "shadowed leaf particle"),
            (15, true) => ("interface", "question mark"),
            (30, true) => ("minigame", "stored ripple matching the fishing areas"),
            (
                34
                | 44
                | 77
                | 303
                | 410
                | 545
                | 546
                | 548..=550
                | 552..=554
                | 580
                | 704
                | 718
                | 780
                | 784
                | 792,
                true,
            ) => ("object-decoration", "prop, part or attachment"),
            (136 | 182 | 192 | 238 | 239 | 648 | 707, true) => {
                ("enemy", "creature or hostile figure")
            }
            (
                195..=200
                | 228
                | 242
                | 331
                | 339
                | 415
                | 427
                | 513
                | 582
                | 595
                | 680
                | 706
                | 714
                | 773
                | 774,
                true,
            ) => ("npc", "local figure"),
            _ => continue,
        };
        tag(&mut record.categories, role);
        tag(&mut resources[owners[&record.parent]].categories, role);
        record.evidence.push(format!("Original AREA atlas, ID {}, group {}, first nonempty cell with reset CLUT: {appearance}.",definition.id,definition.group));
        record.dependencies.push(Dependency::verified("local-draw",&record.parent,if *first_match{
            "Select by the first matching local ID, including an ID supplied by the script at GAME 0x801AB2F0. Without a matching request the stored row has no draw."
        }else{
            "AREA009 ID 27 matches at offset 92 first. The row at 108 supplies no draw to this ordered search."
        }));
        copies.push(record.clone());
    }
    copies
}

struct Local {
    table: String,
    bank: String,
    texture: String,
    colors: String,
    script: String,
    definitions: BTreeMap<u16, String>,
    selected_groups: BTreeMap<String, String>,
    groups: BTreeSet<String>,
    programs: BTreeSet<String>,
}

impl Local {
    fn installed(entries: &mut [Resource]) -> Result<Self> {
        let find = |kind: &str| {
            entries
                .iter()
                .position(|r| r.kind == kind)
                .ok_or_else(|| invalid("missing AREA graphics source"))
        };
        let table = find("sprite-definition-table")?;
        let bank = find("resident-animation-bank")?;
        let script = find("area-initializer")?;
        let pages = crate::readers::exploration::vram::Pages::new(entries)?;
        let texture = pages
            .rectangle([448, 0], [512, 256])
            .ok_or_else(|| invalid("incomplete AREA atlas"))?;
        let colors = pages
            .palette(496 << 6, 256)
            .ok_or_else(|| invalid("missing AREA reset palette"))?;
        if [table, bank].iter().any(|i| {
            !entries[*i]
                .dependencies
                .iter()
                .any(|d| d.kind == "resident-base" && d.status == "verified")
        }) {
            return Err(invalid("missing AREA resident evidence"));
        }
        let local = Self {
            table: entries[table].id.clone(),
            bank: entries[bank].id.clone(),
            texture: entries[texture].id.clone(),
            colors: entries[colors].id.clone(),
            script: entries[script].id.clone(),
            definitions: BTreeMap::new(),
            selected_groups: BTreeMap::new(),
            groups: BTreeSet::new(),
            programs: BTreeSet::new(),
        };
        for i in [table, bank, texture, colors] {
            let r = &mut entries[i];
            for dep in &mut r.dependencies {
                let (id, reason) = match dep.kind.as_str() {
                    "texture-source" => (
                        &local.texture,
                        "Resident cells use the completed 512 by 256 word upload starting at (448,0), indexed by the first matching definition.",
                    ),
                    "texture-page" => (
                        &local.table,
                        "The definition selects page, V base and depth. SLUS 0x8014C6F8 applies the per-part horizontal page correction and UV wrapping.",
                    ),
                    "palette" => (
                        &local.colors,
                        "Normal reset uses the palette at (0,496) through SLUS 0x8014CE78. Later writes to a slot supersede that color.",
                    ),
                    "consumer-selection" => (
                        &local.table,
                        "Read the CLUT selector and mode from definition bytes 2 and 6. The last staged copy owns each selected word.",
                    ),
                    "entity-selection" => (
                        &local.script,
                        "GAME 0x801A4BF8 dispatches after guards. SLUS 0x8014DD3C scans the active definition table in order. A failed search leaves the entity's prior draw fields intact.",
                    ),
                    _ => continue,
                };
                *dep = Dependency::verified(&dep.kind, id, reason);
            }
            r.evidence_status = "consumer-qualified".into();
        }
        Ok(local)
    }

    fn owns(&self, parent: &str) -> bool {
        parent == self.bank || parent == self.table || parent == self.script
    }

    fn bind(&self, r: &mut Record) {
        if !self.owns(&r.parent) && r.kind != "encounter-figure" {
            return;
        }
        let shadow = matches!(
            r.binding.as_deref(),
            Some(Binding::SpriteDefinition {
                first_match: false,
                ..
            })
        );
        let requested = match r.binding.as_deref() {
            Some(Binding::AreaActor { sprite_id, .. }) => Some(*sprite_id),
            Some(Binding::Encounter { sprite_id, .. }) => *sprite_id,
            Some(Binding::AreaController {
                selector: 23,
                argument,
                ..
            }) => Some(u16::from(*argument)),
            _ => None,
        };
        for e in &mut r.dependencies {
            if e.status == "verified" {
                continue;
            }
            let target = e.target.as_deref();
            let reason = match e.kind.as_str() {
                "local-draw" if target.is_none() && r.parent == self.table => {
                    e.target = Some(self.table.clone());
                    "Local draw requires a matching first ID. GAME 0x801AB2F0 takes it from the script. Without a request the copy remains stored."
                }
                "texture-source" if target == Some(&self.texture) => {
                    "Source on completed AREA load, before replacement. Part page correction and wrapping use the selected draw state."
                }
                "palette" if target == Some(&self.colors) => {
                    "Reset CLUT from the local definition. When a newer palette is staged the last writer takes precedence."
                }
                "resident-group" if target.is_some_and(|s| self.groups.contains(s)) => {
                    if shadow {
                        "The stored group belongs to a shadowed duplicate. The normal lookup stops before this row."
                    } else {
                        "First match supplies the group. Read its relative word from the installed AREA animation table."
                    }
                }
                "sprite-definition"
                    if r.parent == self.bank
                        && target.and_then(|id| self.selected_groups.get(id)) == Some(&r.id) =>
                {
                    "This first-match definition selects the group under the active AREA base. Use the definition's page and CLUT before later writes."
                }
                "sprite-definition"
                    if requested
                        .and_then(|id| self.definitions.get(&id))
                        .is_some_and(|id| Some(id.as_str()) == target) =>
                {
                    if r.kind == "encounter-figure" {
                        "The first matching definition at 0x800E3804 supplies the ordinary battler or the copied host before later state changes."
                    } else {
                        "Requires a free slot, a passing guard and a matching first ID at 0x800E3804. A bypass leaves the slot unchanged."
                    }
                }
                "animation" if target.is_some_and(|s| self.programs.contains(s)) => {
                    "Within the selected resident group, SLUS 0x8014D8A0 reads the relative halfword at twice the program selector."
                }
                _ => continue,
            };
            e.status = "verified".into();
            e.reason = reason.into();
        }
    }
}

pub(crate) fn associate(resources: &mut [Resource], records: &mut [Record]) -> Result<()> {
    let mut areas = BTreeMap::new();
    let mut start = 0;
    while start < resources.len() {
        let archive = &resources[start..];
        let len = archive
            .iter()
            .take_while(|r| r.source == archive[0].source)
            .count();
        if let Some(req) = area::source_request(&archive[0].source) {
            let archive = &mut resources[start..start + len];
            let local = Local::installed(archive)?;
            areas.insert(req.index, local);
        }
        start += len;
    }
    if areas.len() != 200 {
        return Err(invalid("incomplete AREA set"));
    }
    let mut parties = BTreeMap::<(u8, u8), Vec<String>>::new();
    for r in records.iter() {
        if matches!(
            r.kind.as_str(),
            "sprite-definition" | "resident-group" | "animation-program"
        ) && let Some(req) = area::source_request(&r.source)
        {
            let local = areas
                .get_mut(&req.index)
                .ok_or_else(|| invalid("unexpected area"))?;
            match r.binding.as_deref() {
                Some(Binding::SpriteDefinition {
                    definition,
                    first_match: true,
                    ..
                }) if r.parent == local.table => {
                    let group = r
                        .dependencies
                        .iter()
                        .find(|d| d.kind == "resident-group")
                        .and_then(|e| e.target.clone())
                        .ok_or_else(|| invalid("missing definition group"))?;
                    local.selected_groups.insert(r.id.clone(), group);
                    if local
                        .definitions
                        .insert(definition.id, r.id.clone())
                        .is_some()
                    {
                        return Err(invalid("duplicate first match"));
                    }
                }
                Some(Binding::ResidentGroup { .. }) if r.parent == local.bank => {
                    local.groups.insert(r.id.clone());
                }
                _ if r.kind == "animation-program" && r.parent == local.bank => {
                    local.programs.insert(r.id.clone());
                }
                _ => {}
            }
        }
        if let Some(Binding::FieldSelection {
            party_id: Some(id),
            selector: sel,
            ..
        }) = r.binding.as_deref()
            && *sel < 8
            && r.source.starts_with("BIN/PLCHAR/PL")
        {
            parties.entry((*id, *sel)).or_default().push(r.id.clone());
        }
    }
    for r in records {
        if let Some(Binding::AreaParty {
            identifier,
            selector,
            ..
        }) = r.binding.as_deref()
        {
            let ids = parties
                .get(&(*identifier, *selector))
                .ok_or_else(|| invalid("unknown party selector"))?;
            if ids.len()
                != SELECTORS
                    .iter()
                    .filter(|row| row.contains(identifier))
                    .count()
            {
                return Err(invalid("missing compatible party bank"));
            }
            let index = r
                .dependencies
                .iter()
                .position(|d| d.kind == "field-party")
                .ok_or_else(|| invalid("party request"))?;
            r.dependencies.remove(index);
            for id in ids {
                r.dependencies.push(Dependency::verified("field-party",id,"If fewer than 30 actors exist, use this identifier in the installed hint row and stage palette zero at the script's explicit slot. No allocation skips the write."));
            }
        }
        if let Some(req) = area::source_request(&r.source) {
            areas[&req.index].bind(r);
        }
    }
    Ok(())
}
