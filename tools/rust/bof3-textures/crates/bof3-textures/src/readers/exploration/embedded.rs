use crate::{
    Error, Result,
    catalog::record::{Binding, Builder, CoordinateSpace, Record},
    catalog::{Dependency, Resource},
    readers::combat::scene::{self, DIRECTORIES},
    readers::display::interface::{entry, executable},
    readers::exploration::area::{self, bytes},
    targets::sources::RELEASE,
};
use serde::{Deserialize, Serialize};

const SLUS: usize = 0x80096000;
const GAME: usize = 0x80195800;
const AREA: u32 = 0x801f2c00;
const POINTERS: usize = 0x8017f974 - SLUS;
const LENGTHS: usize = 0x801c8444 - GAME;
const END: usize = 0x801cd8c0 - GAME;
const DIRECTORY: &str = "GAME 0x8019FD84 indexes SLUS 0x8017F974 by the active AREA. It submits the first pointer to 0x801A3E50 and calls the optional routine at +64. Pointers refer to this overlay only.";
const COMMANDS: &str = "GAME 0x801A43E4, 0x801A4764, 0x801A4810, 0x801A48E0 and 0x801A4D34 read the command lengths at 0x801C8444. Control codes starting at 0xf0 use separate branches.";

fn invalid(reason: &str) -> Error {
    Error::Invalid(format!("US graphics tables: {reason}"))
}

fn word(data: &[u8], at: usize) -> Result<u32> {
    Ok(u32::from_le_bytes(bytes(data, at, 4)?.try_into().unwrap()))
}

#[derive(Clone, Copy, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct Directory {
    pub area: u16,
    pub offsets: [Option<u16>; 12],
    pub controls: [u8; 4],
    pub extra_offsets: [Option<u16>; 4],
}

impl Directory {
    pub fn read(data: &[u8], area: u16) -> Result<Self> {
        let at = *DIRECTORIES
            .get(usize::from(area))
            .ok_or_else(|| invalid("unknown area"))?;
        let row = bytes(data, usize::from(at), 68)?;
        let mut offsets = [None; 12];
        let mut extra_offsets = [None; 4];
        for (i, slot) in offsets.iter_mut().enumerate().chain(
            extra_offsets
                .iter_mut()
                .enumerate()
                .map(|(i, s)| (13 + i, s)),
        ) {
            let ptr = word(row, i * 4)?;
            if ptr == 0 && !matches!(i, 0 | 2 | 4) {
                continue;
            }
            let offset = ptr
                .checked_sub(AREA)
                .and_then(|v| u16::try_from(v).ok())
                .filter(|&v| v.is_multiple_of(4) && (v < at || i == 2 && v == at))
                .ok_or_else(|| invalid("invalid local AREA pointer"))?;
            *slot = Some(offset);
        }
        if row[51] != 0 {
            return Err(invalid("AREA directory reserved byte"));
        }
        Ok(Self {
            area,
            offsets,
            controls: row[48..52].try_into().unwrap(),
            extra_offsets,
        })
    }
}

pub(crate) fn directory(b: &mut Builder<'_>, data: &[u8], area: u16) -> Result<()> {
    let directory = Directory::read(data, area)?;
    let at = usize::from(DIRECTORIES[usize::from(area)]);
    let id = b.add("area-directory", at, 68, format!("AREA{area:03}/directory"))?;
    let r = b.record_mut(&id);
    r.binding = Some(Box::new(Binding::AreaDirectory { directory }));
    r.categories = vec!["field-control".into()];
    r.pack = "fixed-area-dispatch-verified".into();
    r.evidence.push("Offsets 0, 4, 8 and 16 select the initializer, interaction list, object table and action list. +60 selects the local function table. A zero pointer omits an optional list.".into());
    Ok(())
}

fn reserved(data: &[u8], start: usize, end: usize, tags: &[(usize, u8)]) -> Result<()> {
    let mut cursor = start;
    for &(address, tag) in tags {
        if address < cursor
            || address >= end
            || data.get(address - SLUS) != Some(&tag)
            || bytes(data, cursor - SLUS, address - cursor)?
                .iter()
                .any(|&v| v != 0)
        {
            return Err(invalid("SLUS overlay reservation or tag"));
        }
        cursor = address + 1;
    }
    if bytes(data, cursor - SLUS, end - cursor)?
        .iter()
        .any(|&v| v != 0)
    {
        return Err(invalid("SLUS overlay padding"));
    }
    Ok(())
}

fn slus(data: &[u8]) -> Result<()> {
    reserved(
        data,
        0x80096800,
        0x80149800,
        &[
            (0x80096800, 9),
            (0x800c1800, 10),
            (0x800f5000, 13),
            (0x80117000, 8),
        ],
    )?;
    reserved(
        data,
        0x8018b2b4,
        0x801f7000,
        &[
            (0x80195800, 6),
            (0x801ce400, 7),
            (0x801d0c00, 11),
            (0x801eec00, 12),
            (0x801f2c00, 14),
            (0x801f6c00, 15),
        ],
    )?;
    for (n, &off) in DIRECTORIES.iter().enumerate() {
        if word(data, POINTERS + n * 4)? != AREA + u32::from(off) {
            return Err(invalid("SLUS AREA directory selection"));
        }
    }
    Ok(())
}

pub(crate) fn pointers(parent: &mut Resource, data: &[u8]) -> Result<Vec<Record>> {
    if parent.source != RELEASE {
        return Ok(Vec::new());
    }
    slus(data)?;
    scene::tag(&mut parent.categories, "field-control");
    parent.decode = "boot-and-resident-graphics-verified".into();
    parent.pack = "resident-actions-and-icon-palettes-verified".into();
    parent.findings.push("Edit the command icon palettes and party action lists. Preserve boot code, the AREA pointers, disc sectors, library tables, and the ten one-byte overlay tags in the two zero-filled reservations.".into());
    let mut b = Builder::new(parent, data, CoordinateSpace::File);
    for i in 0..DIRECTORIES.len() {
        let at = POINTERS + 4 * i;
        let id = b.add(
            "area-directory-pointer",
            at,
            4,
            format!("AREA{i:03}/resident-pointer"),
        )?;
        let r = b.record_mut(&id);
        r.binding = Some(Box::new(Binding::AreaDirectoryPointer {
            area: i as u16,
            address: word(data, at)?,
        }));
        r.categories = vec!["field-control".into()];
        r.pack = "fixed-resident-pointer-verified".into();
    }
    Ok(b.finish())
}

fn game(data: &[u8]) -> Result<()> {
    if bytes(data, LENGTHS, 15)? != scene::LENGTHS || data.get(LENGTHS + 15) != Some(&0) {
        return Err(invalid("GAME area command lengths"));
    }
    for site in [0x801a43e4, 0x801a4764, 0x801a4810, 0x801a48e0, 0x801a4d34] {
        if word(data, site - GAME)? != 0x90228444 {
            return Err(invalid("GAME area command reader"));
        }
    }
    let slots = bytes(data, 0x801cd86c - GAME, 84)?;
    let mut seen = [false; 40];
    for pair in slots[2..82].as_chunks::<2>().0 {
        let slot = u16::from_le_bytes(*pair);
        if !(435..475).contains(&slot)
            || std::mem::replace(&mut seen[usize::from(slot - 435)], true)
        {
            return Err(invalid("GAME boss request slots"));
        }
    }
    if slots[..2] != [6, 0]
        || slots[82..] != [255, 255]
        || data.len() != END + 152
        || data[END..].iter().any(|&v| v != 0)
    {
        return Err(invalid("GAME boss request terminator or work storage"));
    }
    Ok(())
}

pub(crate) fn lengths(b: &mut Builder<'_>, data: &[u8]) -> Result<()> {
    game(data)?;
    let id = b.add(
        "area-command-lengths",
        LENGTHS,
        15,
        "GAME/area-commands".into(),
    )?;
    let r = b.record_mut(&id);
    r.binding = Some(Box::new(Binding::AreaCommandLengths {
        lengths: scene::LENGTHS,
    }));
    r.categories = vec!["field-control".into()];
    r.pack = "fixed-area-interpreter-verified".into();
    r.evidence.push(COMMANDS.into());
    Ok(())
}

pub(crate) fn validate(resource: &Resource, data: &[u8]) -> Result<()> {
    if resource.source == RELEASE {
        slus(data)?;
    }
    if resource.sha256 == crate::readers::display::menu::GAME_SHA {
        game(data)?;
    }
    if resource.kind == "area-initializer" {
        let n = area::source_request(&resource.source)
            .ok_or_else(|| invalid("unknown AREA"))?
            .index;
        Directory::read(data, n)?;
    }
    Ok(())
}

pub(crate) fn qualify(resources: &mut [Resource], records: &mut [Record]) -> Result<()> {
    let slus = executable(resources)?;
    let game = entry(resources, "BIN/ETC/GAME.EMI", 0)?;
    let mut pointers = [None; 200];
    let mut directories = [None; 200];
    let lengths = records
        .iter()
        .position(|r| r.kind == "area-command-lengths" && r.parent == resources[game].id)
        .ok_or_else(|| invalid("missing GAME reader table"))?;
    for (i, r) in records.iter().enumerate() {
        let slot = match r.binding.as_deref() {
            Some(Binding::AreaDirectoryPointer { area, address })
                if r.parent == slus
                    && *address
                        == AREA
                            + u32::from(
                                *DIRECTORIES
                                    .get(usize::from(*area))
                                    .ok_or_else(|| invalid("area pointer outside table"))?,
                            ) =>
            {
                pointers.get_mut(usize::from(*area))
            }
            Some(Binding::AreaDirectory { directory: d })
                if area::source_request(&r.source).is_some_and(|req| req.index == d.area) =>
            {
                directories.get_mut(usize::from(d.area))
            }
            _ => continue,
        };
        if slot
            .ok_or_else(|| invalid("area index"))?
            .replace(i)
            .is_some()
        {
            return Err(invalid("duplicate AREA binding"));
        }
    }
    let lengths_id = records[lengths].id.clone();
    for (pointer, directory) in pointers.into_iter().zip(directories) {
        let (Some(p), Some(d)) = (pointer, directory) else {
            return Err(invalid("missing AREA directory or pointer"));
        };
        let id = records[d].id.clone();
        let pid = records[p].id.clone();
        records[p]
            .dependencies
            .push(Dependency::verified("area-directory", &id, DIRECTORY));
        records[d].dependencies.extend([
            Dependency::verified("resident-pointer", &pid, DIRECTORY),
            Dependency::verified("command-lengths", &lengths_id, COMMANDS),
        ]);
        records[p].evidence_status = "consumer-qualified".into();
        records[d].evidence_status = "consumer-qualified".into();
        records[lengths].uses.push(id);
    }
    records[lengths].evidence_status = "consumer-qualified".into();
    Ok(())
}
