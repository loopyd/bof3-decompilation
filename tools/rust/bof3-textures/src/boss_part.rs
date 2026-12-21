use crate::{
    Error, Result,
    area::bytes,
    catalog::{Dependency, Resource},
    dispatch::Code,
    graphics::Field,
    record::{Binding, Builder, CoordinateSpace, Record},
    scene::link,
};
use std::collections::BTreeMap;

const BASE: u32 = 0x800c1800;
const ANCHORS: usize = 0x34d4 - 0x1800;
const AREA: &str = "BIN/WORLD04/AREA198.EMI";

struct Part {
    sprite: u16,
    count: u8,
    offset: usize,
    init: u32,
    pointer: u32,
    call: u32,
}

const PARTS: [Part; 7] = [
    Part {
        sprite: 781,
        count: 14,
        offset: 4,
        init: 0x2788,
        pointer: 0x27fc,
        call: 0x2858,
    },
    Part {
        sprite: 780,
        count: 6,
        offset: 16,
        init: 0x28e8,
        pointer: 0x295c,
        call: 0x29b8,
    },
    Part {
        sprite: 780,
        count: 6,
        offset: 28,
        init: 0x2a48,
        pointer: 0x2abc,
        call: 0x2b18,
    },
    Part {
        sprite: 781,
        count: 14,
        offset: 40,
        init: 0x2be4,
        pointer: 0x2bac,
        call: 0x2c30,
    },
    Part {
        sprite: 792,
        count: 6,
        offset: 52,
        init: 0x2d70,
        pointer: 0x2d38,
        call: 0x2dbc,
    },
    Part {
        sprite: 792,
        count: 6,
        offset: 64,
        init: 0x2f10,
        pointer: 0x2ed8,
        call: 0x2f5c,
    },
    Part {
        sprite: 792,
        count: 6,
        offset: 88,
        init: 0x30a0,
        pointer: 0x3068,
        call: 0x30ec,
    },
];

fn invalid() -> Error {
    Error::Invalid("invalid BOSS055 part, pose, origin or AREA198 program".into())
}

fn part(index: u8) -> Result<&'static Part> {
    PARTS.get(usize::from(index)).ok_or_else(invalid)
}

pub fn selection(
    data: &[u8],
    index: u8,
    pose: u16,
    state: u8,
    refresh: bool,
) -> Result<Option<(u16, u8)>> {
    let p = part(index)?;
    let select = match (index, state) {
        (0..=2, 0 | 1) | (6, 1) => refresh,
        (3..=6, 0) => true,
        (3..=5, 1) | (6, 2) => false,
        _ => return Err(invalid()),
    };
    if !select {
        return Ok(None);
    }
    let &program = bytes(data, p.offset, 10)?
        .get(usize::from(pose))
        .ok_or_else(invalid)?;
    if program >= p.count {
        return Err(invalid());
    }
    Ok(Some((p.sprite, program)))
}

fn anchor(data: &[u8], index: u8) -> Result<[i16; 2]> {
    part(index)?;
    let b = bytes(data, ANCHORS + 4 * usize::from(index), 4)?;
    Ok([
        i16::from_le_bytes([b[0], b[1]]),
        i16::from_le_bytes([b[2], b[3]]),
    ])
}

pub fn position(
    data: &[u8],
    index: u8,
    mut origin: [i16; 2],
    scale: Option<[i32; 2]>,
) -> Result<[i16; 2]> {
    let offsets = anchor(data, index)?;
    for (i, factor) in scale.unwrap_or([65536; 2]).into_iter().enumerate() {
        let product = i32::from(offsets[i]).wrapping_mul(factor);
        let adjust = i32::from(factor >= 0 && product & 65535 != 0);
        origin[i] = origin[i].wrapping_add(((product >> 16) + adjust) as i16);
    }
    Ok(origin)
}

fn verify(data: &[u8]) -> Result<()> {
    let code = Code::new(BASE, data)?;
    let word = |low: u32| code.word(0x800c0000 + low);
    for (site, expected) in [
        (0x2708, 0x8c2235f8),
        (0x2710, 0x0040f809),
        (0x3148, 0x24c61858),
        (0x31a4, 0x0c0535ae),
        (0x3254, 0x04a00009),
        (0x3280, 0x00041403),
        (0x33d8, 0x1040001d),
        (0x33f4, 0x842434d4),
        (0x3404, 0x0c030c95),
        (0x3434, 0x842434d6),
        (0x3464, 0x842434d4),
        (0x3498, 0x842434d6),
        (0x34a4, 0x0c030c95),
    ] {
        if word(site)? != expected {
            return Err(invalid());
        }
    }
    for (i, p) in PARTS.iter().enumerate() {
        let op = if i < 3 { 0x24c60000 } else { 0x24a50000 };
        if word(0x35f8 + i as u32 * 4)?
            != 0x800c0000 + [0x2728, 0x2888, 0x29e8, 0x2b48, 0x2cd4, 0x2e74, 0x2ffc][i]
            || word(p.init)? != 0x0c05374f
            || word(p.init + 4)? != 0x24040000 + u32::from(p.sprite)
            || word(p.pointer)? != op + 0x1800 + p.offset as u32
            || word(p.call)? != 0x0c0535ae
        {
            return Err(invalid());
        }
        for pose in 0..10 {
            selection(data, i as u8, pose, 0, true)?;
        }
    }
    Ok(())
}

pub(crate) fn records(parent: &mut Resource, data: &[u8]) -> Result<Vec<Record>> {
    verify(data)?;
    parent.decode = "boss-parts-and-handlers-verified".into();
    parent.pack = "in-place-boss-part-fields-verified".into();
    for (i, p) in PARTS.iter().enumerate() {
        for j in 0..10 {
            parent
                .graphics
                .choice(p.offset + j, Field::PartProgram, 0..u16::from(p.count));
        }
        let a = ANCHORS + 4 * i;
        parent
            .graphics
            .choice(a, Field::PartX, (-320i16..=320).map(|v| v as u16));
        parent
            .graphics
            .choice(a + 2, Field::PartY, (-240i16..=240).map(|v| v as u16));
    }
    let mut b = Builder::new(parent, data, CoordinateSpace::EntryPayload);
    for (i, p) in PARTS.iter().enumerate() {
        let part = i as u8;
        let origin = b.add(
            "boss-anchor",
            ANCHORS + 4 * i,
            4,
            format!("part-{i}/anchor"),
        )?;
        let id = b.add("boss-part", p.offset, 10, format!("part-{i}/programs"))?;
        let r = b.record_mut(&origin);
        r.binding = Some(Box::new(Binding::BossAnchor {
            part,
            anchor: anchor(data, part)?,
        }));
        r.uses.push(id.clone());
        r.evidence.push("0x800C33D8 uses parent +0x48. With scaling, signed X and Y multiply +0x40 and +0x44. 0x800C3254 increments the high half if the low half is nonzero and the factor is nonnegative. Without scaling add the offsets directly at +0x2E and +0x30.".into());
        let r = b.record_mut(&id);
        r.binding = Some(Box::new(Binding::BossPart {
            part,
            sprite_id: p.sprite,
            programs: bytes(data, p.offset, 10)?.try_into().unwrap(),
        }));
        r.dependencies.push(Dependency::verified("part-anchor",&origin,"0x800C3284 copies the parent position and mirror. The child state at +1 selects the offset pair."));
        link(
            r,
            "part-sprite",
            None,
            "Requires AREA198 and the active mode 55 encounter.".into(),
        );
        r.evidence.push(format!("0x800C{:04X} loads sprite {}. 0x800C{:04X} takes a ten-byte table and 0x800C{:04X} selects by 0x801463BE. The halfword is reset to 0, written from a2 at 0x800C2374 or set to 8 at 0x800C22C8.",p.init,p.sprite,p.pointer,p.call));
        r.evidence.push(match i {
            0..=2=>"0x800C1904..0x800C191C create parts 0..2. A clear parent +0x0B preserves the pose, including during initialization.",
            6=>"0x800C1F28 requests part 6 for action 0x81. State zero selects once. State one reuses the table at 0x800C3148 only if parent +0x0B is set, then advances. State two keeps the program.",
            _=>"0x800C1A9C, 0x800C1CD8 and 0x800C1F3C..0x800C1F54 request action parts. State zero selects once. State one does not select again."
        }.into());
    }
    Ok(b.finish())
}

pub(crate) fn associate(records: &mut [Record]) -> Result<()> {
    let mut host = None;
    let mut definitions = BTreeMap::new();
    let mut groups = BTreeMap::new();
    let mut parts = Vec::new();
    for (i, r) in records.iter().enumerate() {
        if r.kind == "boss-part" {
            parts.push(i);
        }
        if r.source != AREA {
            continue;
        }
        match r.binding.as_deref() {
            Some(Binding::Encounter {
                dispatch: 62,
                slot: 0,
                ..
            }) => host = Some(i),
            Some(Binding::SpriteDefinition {
                definition,
                first_match: true,
                ..
            }) => {
                definitions.insert(definition.id, i);
            }
            Some(Binding::ResidentGroup { program_offsets }) => {
                groups.insert(r.id.clone(), program_offsets.len());
            }
            _ => {}
        }
    }
    let host = host.ok_or_else(invalid)?;
    if parts.len() != PARTS.len() {
        return Err(invalid());
    }
    for i in parts {
        let Some(&Binding::BossPart {
            part: index,
            sprite_id,
            ..
        }) = records[i].binding.as_deref()
        else {
            return Err(invalid());
        };
        let def = *definitions.get(&sprite_id).ok_or_else(invalid)?;
        let group = records[def]
            .dependencies
            .iter()
            .find(|d| d.kind == "resident-group" && d.status == "verified")
            .and_then(|d| d.target.as_ref())
            .ok_or_else(invalid)?;
        let count = part(index)?.count;
        if groups.get(group) != Some(&usize::from(count)) {
            return Err(invalid());
        }
        let selected = Dependency::verified(
            "part-sprite",
            &records[def].id,
            &format!(
                "0x8014DD3C selects the first definition of {sprite_id}. After clearing +0x24 the part can use programs 0..{}.",
                count - 1
            ),
        );
        let id = records[i].id.clone();
        Dependency::resolve(&mut records[i].dependencies, vec![selected], &id)?;
        records[def].uses.push(id.clone());
        records[i].uses.push(records[host].id.clone());
        records[host].dependencies.push(Dependency::verified("boss-part",&id,"Only on creation of this work item by 0x800C238C. The work record at 0x801EB630 supplies the parent state."));
    }
    Ok(())
}
