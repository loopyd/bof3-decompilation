use std::collections::BTreeMap;

use crate::{
    Error, Result,
    catalog::Resource,
    catalog::record::{Binding, Builder, CoordinateSpace, LookupRow, Record},
    readers::combat::scene::{link, tag},
    readers::exploration::{area, controller::regional},
};

const GAME: &str = "BIN/ETC/GAME.EMI";
const ALTERNATE: [u8; 9] = [7, 8, 9, 10, 14, 17, 19, 29, 96];

pub(crate) fn attributes(id: u16) -> u16 {
    match id {
        356 => 0x0001,
        11 | 52 | 94 | 103 | 159 | 215 | 281 | 298 | 327 | 340 | 374 | 484 | 489 | 504 | 558
        | 767 | 791 => 0x0100,
        0
        | 10
        | 25
        | 26
        | 33
        | 51
        | 57
        | 69
        | 73
        | 129
        | 149
        | 167..=170
        | 241
        | 312
        | 328
        | 339
        | 346
        | 348
        | 353
        | 362
        | 382
        | 387..=389
        | 394
        | 403
        | 426
        | 445
        | 449
        | 495
        | 507
        | 525
        | 543
        | 559
        | 560
        | 568
        | 575
        | 580
        | 583
        | 585
        | 600
        | 603
        | 613
        | 618
        | 629
        | 693
        | 700
        | 774
        | 785
        | 794 => 0x0101,
        88 => 0x0200,
        783 => 0x0202,
        707 => 0x0203,
        7 => 0x0300,
        437 | 506 => 0x0301,
        471 | 539 | 542 | 624 => 0x0302,
        47 | 48 => 0x0303,
        _ => 0,
    }
}

pub(crate) fn regional_call(area: u16, selector: u8) -> Option<(u32, u32)> {
    let (slot, delta) = match selector {
        0 => (0, 0x18c),
        14 => (1, 0x8c),
        22 => (2, 0x188),
        _ => return None,
    };
    let call = regional(area, slot)? + delta;
    Some((call, if selector == 0 { call - 8 } else { call + 4 }))
}

fn invalid(address: u32) -> Error {
    Error::Invalid(format!(
        "unexpected US sprite lookup instruction at 0x{address:08X}"
    ))
}

struct CallSite<'a> {
    base: u32,
    source: &'a [u8],
    records: Builder<'a>,
}

impl CallSite<'_> {
    fn word(&self, address: u32) -> Result<u32> {
        let offset = address
            .checked_sub(self.base)
            .ok_or_else(|| invalid(address))? as usize;
        Ok(u32::from_le_bytes(
            area::bytes(self.source, offset, 4)?.try_into().unwrap(),
        ))
    }

    fn add(
        &mut self,
        call: u32,
        load: u32,
        role: &str,
        selectors: &[u8],
        condition: &str,
    ) -> Result<()> {
        if self.word(call)? != 0x0c05374f {
            return Err(invalid(call));
        }
        let instruction = self.word(load)?;
        if instruction >> 16 != 0x2404 || instruction & 0x8000 != 0 {
            return Err(invalid(load));
        }
        let sprite_id = instruction as u16;
        let id = self.records.add(
            "sprite-lookup",
            (load - self.base) as usize,
            4,
            format!("0x{call:08X}/id-{sprite_id}"),
        )?;
        let record = self.records.record_mut(&id);
        record.categories = vec![role.to_owned()];
        record.evidence_status = "conditional".into();
        record.pack = "preservation-only".into();
        record.evidence.push(format!(
            "{}@0x{load:08X}:A0-{sprite_id}-for-0x{call:08X}",
            record.parent
        ));
        record.binding = Some(Box::new(Binding::SpriteLookup {
            call,
            sprite_id,
            selectors: selectors.to_owned(),
            condition: condition.to_owned(),
            rows: Vec::new(),
            no_match: Vec::new(),
        }));
        Ok(())
    }

    fn attachments(&mut self) -> Result<()> {
        let call = 0x801f3b10;
        if self.word(call)? != 0x0c05374f
            || self.word(0x801f3b0c)? != 0x942443d8
            || self.word(0x801f3b68)? != 0x902443da
        {
            return Err(invalid(call));
        }
        for slot in 0..3 {
            let offset = 0x17d4 + slot * 8;
            let pair = self.word(self.base + offset + 4)?;
            let id = self.records.add(
                "sprite-lookup",
                offset as usize,
                8,
                format!("attachment-{slot}"),
            )?;
            let record = self.records.record_mut(&id);
            record.categories = vec!["object-decoration".into()];
            record
                .evidence
                .push("AREA198#13@0x801F3B10,0x801F3B6C,0x801F3CD0:8-byte-attachment".into());
            record.binding = Some(Box::new(Binding::SpriteLookup {
                call,
                sprite_id: pair as u16,
                rows: Vec::new(),
                no_match: Vec::new(),
                selectors: vec![(pair >> 16) as u8],
                condition: format!(
                    "Entity byte 6 selects row {slot}. Byte 7 selects the host in the 152-byte array. Update at 0x801F3BD8 copies its active flag."
                ),
            }));
        }
        Ok(())
    }

    fn game(&mut self) -> Result<()> {
        crate::readers::exploration::masters::game(self.source)?;
        if area::bytes(self.source, 0x801c818c - self.base as usize, 9)? != ALTERNATE {
            return Err(invalid(0x801c818c));
        }
        let effect = "textured-effect";
        self.add(
            0x8019a404,
            0x8019a408,
            effect,
            &[],
            "0x8019A518 indexes 0x801C809C with entity byte 6. The next state uses the corresponding six-entry jump table at 0x801C80A4.",
        )?;
        self.add(
            0x8019ae08,
            0x8019adfc,
            effect,
            &[8],
            "0x8019AE3C initializes selector 8.",
        )?;
        self.add(
            0x8019dff8,
            0x8019dff0,
            effect,
            &[0, 1],
            "Area at 0x80143F00 matches one of nine entries at 0x801C818C. The branch at 0x8019E11C initializes selector 0 or 1.",
        )?;
        self.add(
            0x8019dff8,
            0x8019dff4,
            effect,
            &[0, 1],
            "Area at 0x80143F00 is absent from the nine entries at 0x801C818C. The branch at 0x8019E11C initializes selector 0 or 1.",
        )?;
        self.add(
            0x8019e2b0,
            0x8019e2b4,
            effect,
            &[8],
            "0x8019E33C initializes selector 8.",
        )?;
        self.add(
            0x8019e5dc,
            0x8019e5e0,
            effect,
            &[11, 12, 13],
            "0x8019E678 limits the two-bit random value to 2 before adding 11 at 0x8019E6C4.",
        )?;
        self.add(
            0x8019e7cc,
            0x8019e7d0,
            effect,
            &[9],
            "0x8019E854 initializes selector 9.",
        )?;
        self.add(
            0x8019e964,
            0x8019e968,
            effect,
            &[0],
            "After a successful lookup, 0x8019EA2C initializes selector 0.",
        )?;
        for (load, value) in [(0x801c01ec, 0), (0x801c0210, 9), (0x801c0218, 7)] {
            self.add(
                0x801c021c,
                load,
                "world-map",
                &[],
                &format!("Leader state with bit 0 set at 0x80143F02 and byte 0x8014496D equal to {value}. The visible branch at 0x801B02E4 selects a direction pair at 0x801CD06C. SLUS 0x8014D8D4 retains an unchanged selector."),
            )?;
        }
        for (load, test) in [(0x801c0270, "nonzero"), (0x801c0274, "zero")] {
            self.add(
                0x801c0278,
                load,
                "minigame",
                &[0,1,2,3,4,5,6,7],
                &format!("Bit 0 clear and bit 3 set at 0x80143F02 with byte 0x80145F09 {test}. Entity byte 8 supplies the unmirrored direction outside the world-map branch at 0x801B5BF8."),
            )?;
        }
        Ok(())
    }
}

fn inputs(parent: &mut Resource, r: &mut Record, source: &[u8]) -> Result<()> {
    let Some(Binding::SpriteLookup {
        call,
        sprite_id,
        selectors,
        condition,
        rows,
        ..
    }) = r.binding.as_deref_mut()
    else {
        return Err(invalid(0));
    };
    let call = *call;
    let game = parent.source == GAME;
    let mut add = |input: u16, offset: usize, mirrored: bool| -> Result<()> {
        let data = area::bytes(source, offset, if mirrored { 2 } else { 1 })?;
        if mirrored && data[1] > 1 {
            return Err(invalid(call));
        }
        selectors.push(data[0]);
        rows.push(LookupRow {
            input,
            offset,
            program: data[0],
            mirror: mirrored.then(|| data[1] != 0),
        });
        Ok(())
    };
    if game {
        match call {
            0x8019a404 => {
                for n in 0..6 {
                    add(n, 0x801c809c - 0x80195800 + usize::from(n), false)?;
                }
            }
            0x801c021c => {
                for n in 0..16 {
                    add(n, 0x801cd06c - 0x80195800 + 2 * usize::from(n), true)?;
                }
            }
            _ => {}
        }
        r.pack = if call == 0x801c021c && matches!(*sprite_id, 82 | 634) {
            parent.graphics.choice(
                r.offset,
                crate::readers::combat::graphics::Field::SpriteLookup,
                [82, 634],
            );
            "parent-package-controls-edits"
        } else {
            "fixed-lookup-verified"
        }
        .into();
    } else if let Some(req) = area::source_request(&parent.source) {
        let index = req.index;
        let read = |delta: usize, op: u16| -> Result<usize> {
            let at = (call - 0x801f2c00) as usize + delta;
            if area::half(source, at + 2)? != usize::from(op) {
                return Err(invalid(call));
            }
            area::half(source, at)?
                .checked_sub(0x2c00)
                .ok_or_else(|| invalid(call))
        };
        if regional_call(index, 0).is_some_and(|(pc, _)| pc == call) {
            let count = match index {
                16 => 9,
                33 => 6,
                45 | 87 => 10,
                65 => 11,
                88 | 151 => 7,
                104 => 1,
                115 => 5,
                121 => 4,
                152 => 3,
                _ => return Err(invalid(call)),
            };
            let p = read(0xc8, 0x9422)?;
            if read(0x148, 0x9024)? != p + 2 {
                return Err(invalid(call));
            }
            for i in 0..count {
                let offset = p + i * 4;
                let area = area::half(source, offset)?;
                if area >= 200 || area::half(source, offset + 2)? >= 128 {
                    return Err(invalid(call));
                }
                add(area as u16, offset + 2, false)?;
            }
            selectors.extend([0, 1, 3]);
            condition.push_str(" Argument 1 searches four-byte rows by 0x80143F10 without a sentinel. Arguments 2, 3 and 4 select programs 3, 0 and 1. The default branch does not start a program.");
        } else if regional_call(index, 22).is_some_and(|(pc, _)| pc == call) {
            let p = read(0x1e0, 0x9024)?;
            if read(0x20c, 0x9022)? != p + 1 {
                return Err(invalid(call));
            }
            for i in 0..4 {
                add(i, p + 2 * usize::from(i), true)?
            }
            condition
                .push_str(" Byte 8 selects one of four direction pairs after the position update.");
        }
    }
    selectors.sort_unstable();
    selectors.dedup();
    Ok(())
}

pub(crate) fn records(parent: &mut Resource, source: &[u8]) -> Result<Vec<Record>> {
    let game = parent.source == GAME && parent.entry == Some(0);
    let region = area::source_request(&parent.source).filter(|request| {
        parent.load_argument == Some(0x801f2c00)
            && (regional(request.index, 0).is_some()
                || matches!(request.index, 43 | 85 | 189 | 198))
    });
    if !game && region.is_none() {
        return Ok(Vec::new());
    }
    let mut sites = CallSite {
        base: if game { 0x80195800 } else { 0x801f2c00 },
        source,
        records: Builder::new(parent, source, CoordinateSpace::EntryPayload),
    };
    if let Some(request) = region {
        match request.index {
            43 => sites.add(
                0x801f2fd4,
                0x801f2fd8,
                "npc",
                &[0],
                "Local actor reset at 0x801F2FCC. Program zero at 0x801F2FDC.",
            )?,
            85 => sites.add(
                0x801f3b14,
                0x801f3b0c,
                "npc",
                &[0],
                "Clear streaming bit in the delay slot. Select zero at 0x801F3B1C.",
            )?,
            189 => sites.add(
                0x801f3488,
                0x801f348c,
                "object-decoration",
                &[0],
                "Select program zero at 0x801F349C. The update can replace it at 0x801F3544.",
            )?,
            198 => sites.attachments()?,
            _ => {}
        }
        for selector in [0, 14, 22] {
            if let Some((call, load)) = regional_call(request.index, selector) {
                sites.add(
                    call,
                    load,
                    "world-map",
                    if selector == 14 { &[0] } else { &[] },
                    &format!("Regional controller {selector} via GAME entry 0 at 0x8019A194 and 0x801C7F5C. Requires the matching callback and state."),
                )?;
            }
        }
    } else {
        sites.game()?;
    }
    let mut records = sites.records.finish();
    for record in &mut records {
        inputs(parent, record, source)?;
        tag(&mut parent.categories, &record.categories[0]);
    }
    Ok(records)
}

pub(crate) fn party_actions(parent: &mut Resource, file: &[u8]) -> Result<Vec<Record>> {
    if parent.source != crate::targets::sources::RELEASE {
        return Ok(Vec::new());
    }
    const BASE: u32 = 0x80096000;
    const TABLE: usize = (0x80181c7c - BASE) as usize;
    const START: usize = (0x80181bdc - BASE) as usize;
    let flags = area::bytes(file, (0x80181484 - BASE) as usize, 2 * 797)?;
    if flags
        .as_chunks::<2>()
        .0
        .iter()
        .enumerate()
        .any(|(i, pair)| *pair != attributes(i as u16).to_le_bytes())
    {
        return Err(invalid(0x80181484));
    }
    let hints = crate::readers::combat::stream_family::SELECTORS;
    if file.get(0x18..0x1c) != Some(0x80096800u32.to_le_bytes().as_slice())
        || file.get(0xebb34..0xebb34 + hints.len() * 3) != Some(hints.as_flattened())
        || file.get(0xebb10..0xebb1b)
            != Some(crate::readers::combat::stream_family::PARTY_RECORDS.as_slice())
    {
        return Err(invalid(0x80181b34));
    }
    let tables = file
        .get(TABLE..TABLE + 11 * 4)
        .ok_or_else(|| invalid(0x80181c7c))?;
    let mut offsets = Vec::new();
    for word in tables.as_chunks::<4>().0 {
        let pointer = u32::from_le_bytes(*word);
        let offset = pointer.checked_sub(BASE).ok_or_else(|| invalid(pointer))? as usize;
        if !(START..TABLE).contains(&offset)
            || !offset.is_multiple_of(4)
            || offsets.last().is_some_and(|last| *last >= offset)
        {
            return Err(invalid(pointer));
        }
        offsets.push(offset);
    }
    offsets.push(TABLE);
    if offsets.first() != Some(&START) {
        return Err(invalid(0x80181bdc));
    }
    parent.graphics.party_lists = offsets.clone();
    tag(&mut parent.categories, "field-character");
    let mut builder = Builder::new(parent, file, CoordinateSpace::File);
    for (selector_id, pair) in offsets.windows(2).enumerate() {
        let mut party_slots = Vec::new();
        for (hint, ids) in hints.iter().enumerate() {
            for (root, &id) in ids.iter().enumerate() {
                if id as usize == selector_id {
                    party_slots.push([hint as u8, root as u8]);
                }
            }
        }
        for (slot, offset) in (pair[0]..pair[1]).step_by(4).enumerate() {
            let [lo, hi, program, mirror] = file[offset..offset + 4].try_into().unwrap();
            if slot > 127 || mirror > 1 {
                return Err(invalid(BASE + offset as u32));
            }
            let sprite_id = u16::from_le_bytes([lo, hi]);
            let command = 0x80 | slot as u8;
            let id = builder.add(
                "party-action",
                offset,
                4,
                format!("identifier-{selector_id}/command-0x{command:02X}"),
            )?;
            let record = builder.record_mut(&id);
            record.pack = if sprite_id == 0 {
                "zero-action-preservation-verified"
            } else {
                "parent-package-controls-edits"
            }
            .into();
            record.evidence_status = "consumer-qualified".into();
            record.categories = vec!["field-character".into()];
            record.evidence.push(format!(
                "SLUS_004.22@0x80181B34,0x80181C7C:identifier-{selector_id}/word-0x{:08X}",
                BASE + offset as u32
            ));
            record.binding = Some(Box::new(Binding::PartyAction {
                selector_id: selector_id as u8,
                command,
                sprite_id,
                program,
                mirror: mirror != 0,
                party_slots: party_slots.clone(),
            }));
            link(
                record,
                "party-state",
                Some(parent.id.clone()),
                "0x8014D6F4 selects the list by hint and root on entry, saves the identifier and V, then reuses +0x64 while flag 2 holds. A low command restores the stream root.".into(),
            );
        }
    }
    Ok(builder.finish())
}

struct Selection {
    area: u16,
    id: String,
    group: Option<usize>,
}

pub(crate) fn associate(
    records: &mut [Record],
    slots: &BTreeMap<String, usize>,
) -> Result<Vec<Record>> {
    let mut definitions = BTreeMap::<u16, Vec<Selection>>::new();
    for record in records.iter() {
        if let Some(Binding::SpriteDefinition {
            definition,
            first_match: true,
            ..
        }) = record.binding.as_deref()
            && let Some(request) = area::source_request(&record.source)
        {
            let group = record
                .dependencies
                .iter()
                .find(|d| d.kind == "resident-group")
                .and_then(|d| d.target.as_ref())
                .and_then(|id| slots.get(id))
                .copied();
            definitions
                .entry(definition.id)
                .or_default()
                .push(Selection {
                    area: request.index,
                    id: record.id.clone(),
                    group,
                });
        }
    }
    let mut requests = Vec::new();
    for (slot, record) in records.iter().enumerate() {
        let (key, selectors) = match record.binding.as_deref() {
            Some(Binding::SpriteLookup {
                sprite_id,
                selectors,
                ..
            }) => (*sprite_id, selectors.as_slice()),
            Some(Binding::PartyAction {
                sprite_id, program, ..
            }) => (*sprite_id, std::slice::from_ref(program)),
            _ => continue,
        };
        let local = area::source_request(&record.source);
        let call = match record.binding.as_deref() {
            Some(Binding::SpriteLookup { call, .. }) => Some(*call),
            _ => None,
        };
        let accepts = |index: u16| {
            if let Some(req) = &local {
                return req.index == index;
            }
            call != Some(0x8019dff8) || ALTERNATE.contains(&(index as u8)) == (key == 530)
        };
        let mut request = record.clone();
        let mut matches = std::collections::BTreeSet::new();
        for selection in definitions.get(&key).into_iter().flatten() {
            if !accepts(selection.area) {
                continue;
            }
            if !matches.insert(selection.area) {
                return Err(invalid(call.unwrap_or(0x8014dd3c)));
            }
            link(
                &mut request,
                "sprite-definition",
                Some(selection.id.clone()),
                "Requires this area's active table and a successful first-match lookup.".into(),
            );
            for selector in selectors {
                let target = selection.group.and_then(|i| {
                    let group = &records[i];
                    let Binding::ResidentGroup { program_offsets } = group.binding.as_deref()?
                    else {
                        return None;
                    };
                    let offset = program_offsets.get(usize::from(*selector))?;
                    Some(crate::catalog::record::entry_id(
                        &group.parent,
                        "animation-program",
                        *offset,
                    ))
                });
                link(
                    &mut request,
                    "animation",
                    target,
                    format!(
                        "AREA{:03} resident program {selector} under the normal base and the selected definition.",
                        selection.area
                    ),
                );
            }
        }
        if matches.is_empty() {
            link(
                &mut request,
                "sprite-definition",
                None,
                "No matching area definition in the selected input.".into(),
            );
        } else if let Some(Binding::SpriteLookup { no_match, .. }) = request.binding.as_deref_mut()
        {
            let call = call.ok_or_else(|| invalid(0x8014dd3c))?;
            for e in &mut request.dependencies {
                let expected = match e.kind.as_str() {
                    "animation" => "animation-program",
                    "sprite-definition" => "sprite-definition",
                    _ => continue,
                };
                let t = e
                    .target
                    .as_ref()
                    .and_then(|id| slots.get(id))
                    .map(|&i| &records[i])
                    .ok_or_else(|| invalid(call))?;
                let area = area::source_request(&t.source).ok_or_else(|| invalid(call))?;
                if t.kind != expected || !matches.contains(&area.index) {
                    return Err(invalid(call));
                }
                e.status = "verified".into();
            }
            if record.source == GAME {
                no_match.extend((0..200).filter(|i| accepts(*i) && !matches.contains(i)));
            }
            request.evidence_status = "consumer-qualified".into();
            request.evidence.push(format!(
                "SLUS@0x8014DD3C,0x8014DE38,0x8014DE50:ID-{key}-attributes-{:#06x}",
                attributes(key)
            ));
            request.evidence.push("SLUS@0x8014DE68:exhausted search returns 1 without replacing draw fields. Later state writes by the caller still apply.".into());
        }
        requests.push((slot, request));
    }
    Ok(requests
        .into_iter()
        .map(|(slot, request)| {
            records[slot].clone_from(&request);
            request
        })
        .collect())
}
