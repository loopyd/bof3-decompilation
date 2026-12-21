use crate::{
    Error, Result,
    catalog::record::{Binding, Builder, CoordinateSpace, Record},
    catalog::{Dependency, Resource},
    readers::combat::{graphics::Field, scene::tag},
    readers::exploration::{area, vram::Pages},
};

const BASE: u32 = 0x801f2c00;

struct Master {
    name: &'static str,
    area: u16,
    prompt: usize,
    sprite: u16,
    interaction: u8,
    selector: u8,
    callback: usize,
}

const fn master(
    name: &'static str,
    area: u16,
    prompt: usize,
    sprite: u16,
    interaction: u8,
    selector: u8,
    callback: usize,
) -> Master {
    Master {
        name,
        area,
        prompt,
        sprite,
        interaction,
        selector,
        callback,
    }
}

const MASTERS: [Master; 17] = [
    master("Bunyan", 3, 3293, 51, 3, 22, 0x1e0),
    master("Mygas", 61, 1970, 583, 0, 21, 0x138),
    master("Yggdrasil", 55, 2505, 0, 0, 23, 0x170),
    master("D'lonzo", 68, 7357, 708, 8, 25, 0x1348),
    master("Fahl", 50, 9640, 347, 3, 43, 0x1a0),
    master("Durandal", 59, 1598, 2, 0, 24, 0x334),
    master("Giotto", 113, 1882, 502, 0, 27, 0x148),
    master("Hondara", 74, 9066, 380, 30, 28, 0x294),
    master("Emitai", 116, 1748, 291, 0, 26, 0x268),
    master("Deis", 98, 4225, 489, 1, 44, 0x32bc),
    master("Hachio", 41, 5939, 325, 8, 29, 0x1650),
    master("Bais", 37, 7130, 673, 23, 45, 0xe34),
    master("Lang", 37, 7130, 675, 24, 46, 0xe6c),
    master("Lee", 37, 7130, 674, 26, 48, 0xedc),
    master("Wynn", 37, 7130, 676, 25, 47, 0xea4),
    master("Ladon", 143, 7470, 2, 1, 50, 0x1200),
    master("Meryleep", 91, 1711, 391, 0, 49, 0x9bc),
];

fn invalid() -> Error {
    Error::Invalid("AREA interaction, master selector or draw source changed".into())
}
fn word(b: &[u8], offset: usize) -> Result<u32> {
    Ok(u32::from_le_bytes(
        area::bytes(b, offset, 4)?.try_into().unwrap(),
    ))
}
fn pointer(b: &[u8], offset: usize) -> Result<usize> {
    Ok(word(b, offset)?.checked_sub(BASE).ok_or_else(invalid)? as usize)
}

pub(crate) fn game(b: &[u8]) -> Result<()> {
    for m in &MASTERS {
        if word(b, 0x801c85f0 - 0x80195800 + 4 * usize::from(m.selector))?
            != BASE + m.callback as u32
        {
            return Err(invalid());
        }
    }
    Ok(())
}

pub(crate) fn configure(area: u16, parent: &mut Resource, b: &[u8]) -> Result<()> {
    if MASTERS.iter().any(|m| m.area == area) {
        tag(&mut parent.categories, "npc");
    }
    if area == 143 {
        for (slot, expected) in [0x630, 0x678, 0x704].into_iter().enumerate() {
            if pointer(b, 0x1714 + 4 * slot)? != expected {
                return Err(invalid());
            }
        }
        for at in [0x1720, 0x1722] {
            parent.graphics.choice(at, Field::RingU, 0..=255);
            parent.graphics.choice(at + 1, Field::RingV, 0..=255);
        }
    }
    Ok(())
}

pub(crate) fn fairy(area: u16, sprite: u16, r: &mut Record) -> Option<String> {
    if !(175..=185).contains(&area) || !matches!(sprite,390..=392 | 732..=735) {
        return None;
    }
    tag(&mut r.categories, "minigame");
    r.evidence.push(format!("Village AREA{area:03}: guarded actor ID {sprite}, first local definition and its selected resident program."));
    Some("fairy".into())
}

impl Master {
    fn script(&self, source: &[u8], dir: usize, index: u8) -> Result<(usize, usize)> {
        let offset = pointer(
            source,
            pointer(source, dir + 4)? + 4 * usize::from(self.interaction),
        )?;
        let select = [0xd0, 8, 0x80, self.selector];
        let mut program = Vec::new();
        if self.area == 55 {
            program.extend([0xf1, 11, 6, 0xd0, 0, 0, 21, 0xfd]);
        }
        program.extend([0xd0, 0, 255, 255]);
        if self.area == 143 {
            program.extend([0xf0, 11, 7]);
            program.extend(select);
            program.extend([0xfd, 0xf0, 11, 0]);
        }
        program.extend(select);
        match self.area {
            143 => program.extend([0xfe, 0xfe]),
            55 => program.push(0xfe),
            _ => {}
        }
        program.push(255);
        if area::bytes(source, offset, program.len())? != program
            || word(source, self.callback + 8)? != 0x0c057022
        {
            return Err(invalid());
        }
        let code = |at| word(source, self.callback + at);
        let id = u32::from(index);
        let valid = match index {
            0 => code(0x20)? == 0xa02048ed,
            4 => code(0x10)? == 0x24030004 && code(0x20)? == 0xa02348ed,
            3 | 5 | 9 => code(0x78)? == 0x24030000 | id && code(0x88)? == 0xa02348ed,
            6 => code(0x1c)? == 0x24020006 && code(0x24)? == 0xa02248ed,
            15 => code(0x24)? == 0x2402000f && code(0x2c)? == 0xa02248ed,
            _ => code(0x1c)? == 0x24030000 | id && code(0x24)? == 0xa02348ed,
        };
        if !valid {
            return Err(invalid());
        }
        Ok((offset, program.len()))
    }
}

fn link(r: &mut Record, target: &str, reason: &str) {
    r.dependencies.push(Dependency {
        kind: "master-appearance".into(),
        target: Some(target.into()),
        status: "verified".into(),
        reason: reason.into(),
    });
}
fn rings(r: &mut Record, archive: &[Resource], source: &[u8]) -> Result<()> {
    let pages = Pages::new(archive)?;
    let tex = pages.page(0x95).ok_or_else(invalid)?;
    let pal = pages.palette(0x7940, 256).ok_or_else(invalid)?;
    if pages.page(0x97) != Some(tex) || word(source, 0xd40)? != 0x0c055682 {
        return Err(invalid());
    }
    r.dependencies.retain(|d| d.kind != "controller-draw");
    for (kind, owner, reason) in [
        (
            "texture-source",
            tex,
            "32 angular sectors per ring. State 1 expands page 0x97. State 2 alternates pages 0x97 and 0x95 across eight rings. UV centers at +0x1722 and +0x1720 wrap modulo 256.",
        ),
        (
            "palette",
            pal,
            "CLUT 0x7940 uses row 485. The fade at 0x801F3E60 writes the staged row before upload.",
        ),
    ] {
        r.dependencies.push(Dependency {
            kind: kind.into(),
            target: Some(archive[owner].id.clone()),
            status: "verified".into(),
            reason: reason.into(),
        });
    }
    r.evidence.push("AREA143#13@0x801F3230,0x801F32C0,0x801F3478,0x801F3584,0x801F3778,0x801F37E4,0x801F3940:wall-rings".into());
    tag(&mut r.categories, "textured-effect");
    r.pack = "parent-package-controls-edits".into();
    Ok(())
}

pub(crate) fn bind(
    parent: &Resource,
    area: u16,
    dir: usize,
    b: &[u8],
    archive: &[Resource],
    records: &mut Vec<Record>,
) -> Result<()> {
    let mut builder = Builder::new(parent, b, CoordinateSpace::EntryPayload);
    for (index, m) in MASTERS.iter().enumerate().filter(|(_, m)| m.area == area) {
        let (offset, len) = m.script(b, dir, index as u8)?;
        let id = builder.add("master-interaction", offset, len, m.name.into())?;
        let row = builder.record_mut(&id);
        row.pack = "fixed-interaction-verified".into();
        row.categories = vec!["npc".into()];
        row.binding = Some(Box::new(Binding::MasterInteraction {
            index: index as u8,
            name: m.name.into(),
            interaction: 0xc000 | u16::from(m.interaction),
            selector: m.selector,
            callback: BASE + m.callback as u32,
        }));
        row.evidence.extend([
            format!("FIRST#11:name-{}-location-{}",274+index,291+index),
            format!("{}#11+{:#x}:prompt",parent.source,m.prompt),
            format!("GAME#0@0x801A17FC,0x801A1814,0x801B2EDC,0x801B2F00,0x801C85F0:directory[1]-slot-{}-writes-0x801448ED",m.interaction)
        ]);
        let mut matches = 0;
        for r in records.iter_mut().filter(|r| r.parent == parent.id) {
            let data = area::bytes(b, r.offset, r.size)?;
            let reason = match r.binding.as_deref_mut() {
                Some(Binding::AreaActor {
                    sprite_id,
                    role,
                    flags,
                    ..
                }) if *sprite_id == m.sprite => {
                    let direct = data.get(14..16) == Some(&[0xc0, m.interaction]);
                    let reason = match area {
                        143 if direct && *flags & 1 != 0 => {
                            "ID 2 is the initially hidden interaction at (11,33.5). Its ordinary human sprite does not identify the visible master."
                        }
                        91 if data.get(14..16) == Some(&[255, 255]) => {
                            let slot = usize::from(data[16]);
                            let start = pointer(b, pointer(b, dir + 16)? + 4 * slot)?;
                            let at = match slot {
                                0 => 22,
                                1 => 14,
                                _ => return Err(invalid()),
                            };
                            if area::bytes(b, start + at, 4)? != [0xe2, 0xc0, 0, 0xff] {
                                return Err(invalid());
                            }
                            r.evidence.push(format!("GAME#0@0x801A5DF8,0x801A140C,0x801A1420,0x801A9ACC,0x801A9AF4:entity+0x77-script-{start:#x}"));
                            "Both flag branches start hidden. The selected behavior script issues E2 C000 for the winged ID 391 actor."
                        }
                        37 if data.get(14) == Some(&0xc0) && data[15] == m.interaction + 4 => {
                            "The alternate dialogue uses the same local actor and resident artwork. This branch does not open the apprenticeship menu."
                        }
                        _ if direct => {
                            "This guarded actor selects the interaction through the low 12 bits of its dialogue field. A hidden or skipped actor draws no parts."
                        }
                        _ => continue,
                    };
                    *role = Some(format!("master-{}", m.name));
                    reason
                }
                Some(Binding::ObjectPlacement {
                    handler: 11,
                    selector: 0,
                    ..
                }) if area == 55 && data.get(12..14) == Some(&[0xc0, 0]) => {
                    "Placement B3 at (16,19) selects mesh 0. Interaction C000 shows line 21 or dispatches the tree's menu according to flag 0x0B06."
                }
                Some(Binding::AreaController {
                    callback: Some(0x801f31ec),
                    selector: 24,
                    argument: 69,
                    ..
                }) if area == 143 => {
                    rings(r, archive, b)?;
                    "On the first menu request 0x801F3E40 sets 0x8014933B to 1, starting the expanding wall effect. State zero waits and a full controller list installs nothing."
                }
                _ => continue,
            };
            tag(&mut r.categories, "npc");
            link(row, &r.id, reason);
            r.uses.push(id.clone());
            matches += 1;
        }
        if matches
            != match area {
                3 => 6,
                37 | 91 | 143 => 2,
                59 => 3,
                _ => 1,
            }
        {
            return Err(invalid());
        }
    }
    records.extend(builder.finish());
    Ok(())
}
