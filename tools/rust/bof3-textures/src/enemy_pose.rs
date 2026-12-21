use crate::{
    Error, Result,
    area::bytes,
    battle_resident::COMMON,
    catalog::{Dependency, Resource},
    graphics::Field,
    record::{Binding, Builder, CoordinateSpace, Record, entry_id},
    scene::link,
};
use std::collections::BTreeMap;

const COMMON_TABLE: usize = 0x801eb288 - 0x801d0c00;
const BASE: u32 = 0x800c1800;
const PARTY_SELECTOR: u8 = 17;

fn invalid() -> Error {
    Error::Invalid("invalid enemy pose script, writer or host program".into())
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct Pose {
    pub index: usize,
    pub program: u8,
    pub restart: bool,
    pub mirror: bool,
}

pub fn select(
    script: &[u8],
    argument: u32,
    facing: u8,
    current: u8,
    after_call: &[u8],
) -> Result<Option<Pose>> {
    if facing > 3 {
        return Ok(None);
    }
    let index = usize::from(argument as u8) + usize::from(facing >> 1);
    let program = script.get(index).ok_or_else(invalid)? & 127;
    let flag = after_call.get(index).ok_or_else(invalid)? >> 7;
    Ok(Some(Pose {
        index,
        program,
        restart: current != program,
        mirror: flag != facing & 1,
    }))
}

fn layout(archive: u8) -> Result<(usize, &'static [u8])> {
    let (base, counts): (usize, &[u8]) = match archive {
        1 => (0x217c, &[28, 2, 23, 2]),
        2 => (0x1f9c, &[9]),
        4 => (0x2720, &[6, 2]),
        7 => (0x1d78, &[10, 12]),
        8 => (0x264c, &[8]),
        12 => (0x1e14, &[3]),
        13 => (0x25d8, &[3, 3, 6, PARTY_SELECTOR + 1]),
        14 | 46 => (0x1b28, &[5]),
        15 => (0x199c, &[4]),
        17 => (0x1a70, &[7, 0, 0]),
        18 => (0x2c38, &[6, 0, 0, 5, 5, 5, 5]),
        19 => (0x2c38, &[0, 6, 0, 5, 5, 5, 5]),
        20 => (0x2c38, &[0, 0, 7, 5, 5, 5, 5]),
        21 => (0x1cb0, &[10, 3]),
        22 => (0x1b18, &[4]),
        23 => (0x1a40, &[5, 6]),
        24 => (0x1b44, &[4]),
        25 => (0x3174, &[19, 0]),
        27 => (0x3174, &[19, 15]),
        28 => (0x2140, &[7]),
        29 => (0x19a8, &[19]),
        30 => (0x1ab4, &[6, 4]),
        31 => (0x1ab8, &[5]),
        32 => (0x1c2c, &[6]),
        33 => (0x2744, &[8]),
        34 => (0x26b8, &[4]),
        35 => (0x1d04, &[5, 7]),
        36 => (0x2020, &[5]),
        37 => (0x1990, &[4]),
        38 => (0x1c10, &[4]),
        40 => (0x1b1c, &[5]),
        42 => (0x1990, &[5]),
        47 => (0x1d04, &[5, 0]),
        49 => (0x1b1c, &[7]),
        50 => (0x1b34, &[7]),
        51 => (0x1db0, &[4]),
        52 => (0x1f3c, &[25]),
        54 => (0x2078, &[5]),
        55 => (0x34f0, &[14]),
        _ => return Err(invalid()),
    };
    Ok((base - 0x1800, counts))
}

fn writers(data: &[u8]) -> Result<BTreeMap<usize, Vec<u32>>> {
    let mut result = BTreeMap::<usize, Vec<u32>>::new();
    let words = data
        .as_chunks::<4>()
        .0
        .iter()
        .copied()
        .map(u32::from_le_bytes)
        .collect::<Vec<_>>();
    for (i, &word) in words.iter().enumerate() {
        if !matches!(word, 0xac6200ec | 0xac8200ec | 0xaca200ec) {
            continue;
        }
        let reg = (word >> 21) & 31;
        let load = [0x3c00801f | (reg << 16), 0x8c00b4e8 | ((reg * 33) << 16)];
        if !words[i.saturating_sub(25)..i]
            .windows(2)
            .any(|pair| pair == load)
        {
            return Err(invalid());
        }
        let addr = words[i.saturating_sub(17)..i]
            .windows(2)
            .rev()
            .find(|v| v[0] == 0x3c02800c && v[1] >> 16 == 0x2442)
            .ok_or_else(invalid)?;
        let at = (addr[1] as u16).checked_sub(0x1800).ok_or_else(invalid)?;
        result
            .entry(usize::from(at))
            .or_default()
            .push(BASE + i as u32 * 4);
    }
    Ok(result)
}

fn programs(archive: u8, index: usize, count: u8) -> impl Iterator<Item = u16> {
    (0..count)
        .filter(move |&p| !(archive == 13 && index == 3 && p == 16))
        .map(u16::from)
}

pub(crate) fn records(parent: &mut Resource, data: &[u8]) -> Result<Vec<Record>> {
    let common = parent.sha256 == COMMON;
    let (archive, base, limits, mut stores) = if common {
        let active = parent.source.starts_with("BIN/BATTLE/");
        let limits: &[u8] = if active { &[8] } else { &[0] };
        (
            0,
            COMMON_TABLE,
            limits,
            BTreeMap::from([(COMMON_TABLE, vec![0x801e3224])]),
        )
    } else if parent.kind == "boss-overlay" {
        let n = crate::boss::number(&parent.source).ok_or_else(invalid)?;
        let (at, counts) = layout(n)?;
        (n, at, counts, writers(data)?)
    } else {
        return Ok(Vec::new());
    };
    let size = match archive {
        2 => 14,
        55 => 12,
        _ => 10,
    };
    for (i, &count) in limits.iter().enumerate() {
        let at = base + 12 * i;
        let row = bytes(data, at, size)?;
        if count == 0 {
            continue;
        }
        for (j, &v) in row.iter().enumerate() {
            if !programs(archive, i, count).any(|p| p == u16::from(v & 127)) {
                return Err(invalid());
            }
            parent
                .graphics
                .choice(at + j, Field::EnemyProgram, programs(archive, i, count));
            parent.graphics.choice(at + j, Field::EnemyMirror, [0, 1]);
        }
    }
    let mut b = Builder::new(parent, data, CoordinateSpace::EntryPayload);
    for (i, &count) in limits.iter().enumerate() {
        let at = base + 12 * i;
        let writers = stores.remove(&at).unwrap_or_default();
        if writers.is_empty() != (archive == 17 && i > 0) {
            return Err(invalid());
        }
        let id = b.add("enemy-pose", at, size, format!("script-{i}"))?;
        let r = b.record_mut(&id);
        r.categories = vec![if common { "enemy" } else { "boss" }.into()];
        let table = bytes(data, at, size)?.to_vec();
        r.binding = Some(Box::new(Binding::EnemyPose {
            archive,
            row: i as u8,
            writers,
            table,
            program_limit: count,
        }));
        r.evidence.push("0x801E2314 reads work +0xEC at (a0 & 255) + (facing >> 1) for facings 0..3. 0x8014D8D4 restarts only when the low seven bits differ from +0x4B. After the call, reread bit 7 XOR facing bit 0 into +0x2A. Other facings leave both fields unchanged.".into());
        r.evidence.push("0x801E24F8 switches both work and scratch for the selected enemy. 0x801E257C retains the scratch target. Both restore the caller. Common offsets are 0, 2, 4, 6 and 8.".into());
        if count == 0 {
            r.pack = "inactive-script-preservation-verified".into();
            r.evidence.push(match archive {
                0=>"The nonzero battle route indexes 0x801EB298. Only ordinary battles use 0x801EB294 and reach 0x801E3224.",
                17=>"Two adjacent stored rows have no +0xEC writer. 0x800C1860 installs only 0x800C1A70 before the sound table at 0x800C1A94.",
                18..=20=>"The three files share code. Each formation selects one of classes 21..23 plus class 26. This class has no position in the installed mode.",
                25=>"The shared class 32 initializer requires mode 27, which loads BOSS027.",
                47=>"Class 42 requires the torch in mode 35. Mode 47 uses class 54.",
                _=>return Err(invalid())
            }.into());
        } else {
            link(
                r,
                "pose-source",
                None,
                "Requires the selected enemy or party sprite from the original tree.".into(),
            );
        }
        if archive == 55 {
            r.evidence.push("0x800C1F60 selects offset 6 for action 0x82 or 10 for the other admitted branches, including 0x3A and 0x81.".into());
        }
        if archive == 2 {
            r.evidence.push("MAGIC001 uses 0x801E257C at 0x801EF0F8, 0x801EF190, 0x801EF2D0, 0x801EF348, 0x801EF3B8 and 0x801EF4A4. With this caster installed, bases 10, 11 and 12 overlap and facing 2 or 3 reaches byte 13.".into());
        }
    }
    if !stores.is_empty() {
        return Err(invalid());
    }
    Ok(b.finish())
}

pub(crate) fn ordinary(r: &mut Record, parent: &str) {
    r.dependencies.push(Dependency::verified("pose-script",&entry_id(parent,"enemy-pose",COMMON_TABLE),
    "0x801E31C8 calls the initial state at 0x801E320C only for a live ordinary foe. 0x801E3224 installs 0x801EB288."));
}

pub(crate) fn scripted(
    dependencies: &mut Vec<Dependency>,
    parent: &str,
    archive: u8,
    class: u8,
    slot: u8,
    mode: u8,
) -> Result<()> {
    let (base, limits) = layout(archive)?;
    let mut add = |i: usize, rule: &str| -> Result<()> {
        if limits.get(i).is_none_or(|&count| count == 0) {
            return Err(invalid());
        }
        let id = entry_id(parent, "enemy-pose", base + 12 * i);
        dependencies.push(Dependency::verified(
            "pose-script",
            &id,
            &format!(
                "Mode {mode}, class {class}, template {slot}. Only for an active host. {rule}"
            ),
        ));
        Ok(())
    };
    match (archive, class) {
        (1, 6 | 7) | (4, 3) => {
            let i = if class == 7 { 2 } else { 0 };
            add(i, "Initial state before the replacement.")?;
            add(
                i + 1,
                "Only after loading sprite 95 and replacing +0xEC. Before the switch the previous script remains active.",
            )
        }
        (13, 17) => {
            add(
                2,
                "Use the AREA sprite before GAME 0x801C1254 switches the work item to party member 1.",
            )?;
            add(
                3,
                "0x800C1FC8 or 0x800C22EC publishes the party script after GAME 0x801C1254(1,1).",
            )
        }
        (18..=20, 21..=23) if class == archive + 3 => add(
            usize::from(class - 21),
            "The formation chooses this one of three opponents.",
        ),
        (18..=20, 26) => {
            let (base, off, on) = match slot {
                3 => (
                    3,
                    "Entity 4 with flag 52 clear or after 0x800C1E9C initializes state zero.",
                    "Entity 4 with flag 52 set on a later update.",
                ),
                4 => (
                    5,
                    "Entity 5 with flag 51 clear or after 0x800C1E88 initializes state zero and sets facing bit 1.",
                    "Entity 5 with flag 51 set on a later update.",
                ),
                _ => return Err(invalid()),
            };
            add(base, off)?;
            add(base + 1, on)
        }
        (23, 28) => match slot {
            1 => add(1, "0x800C1860 selects the second script for entity 3."),
            2 | 3 => add(
                0,
                "0x800C1860 selects the first script for entities 4 and 5.",
            ),
            _ => Err(invalid()),
        },
        (7, 5) | (13, 14) | (21, 25) | (27, 32) | (30, 36) | (35, 42) => add(
            1,
            "The second character installs this script on initialization.",
        ),
        _ => add(
            0,
            "The state initializer installs this script at work +0xEC.",
        ),
    }
}

fn target<'a>(r: &'a Record, kind: &str) -> Result<&'a str> {
    r.dependencies
        .iter()
        .find(|d| d.kind == kind && d.status == "verified")
        .and_then(|d| d.target.as_deref())
        .ok_or_else(invalid)
}

#[derive(Default)]
struct Sources {
    groups: BTreeMap<String, usize>,
    definitions: BTreeMap<(String, u16), usize>,
    party: Vec<(u8, usize)>,
    users: BTreeMap<String, Vec<usize>>,
}

impl Sources {
    fn collect(records: &[Record]) -> Result<Self> {
        let mut s = Self::default();
        for (i, r) in records.iter().enumerate() {
            match r.binding.as_deref() {
                Some(Binding::ResidentGroup { program_offsets }) => {
                    s.groups.insert(r.id.clone(), program_offsets.len());
                }
                Some(Binding::SpriteDefinition {
                    definition,
                    first_match: true,
                    ..
                }) => {
                    s.definitions.insert((r.source.clone(), definition.id), i);
                }
                Some(Binding::FieldSelection {
                    party_id: Some(1),
                    selector,
                    ..
                }) if *selector < 16 || *selector == PARTY_SELECTOR => s.party.push((*selector, i)),
                Some(Binding::Encounter { area, dispatch, .. }) => {
                    let mut found = false;
                    for d in r.dependencies.iter().filter(|d| d.kind == "pose-script") {
                        let id = d.target.as_ref().ok_or_else(invalid)?;
                        s.users.entry(id.clone()).or_default().push(i);
                        found = true;
                    }
                    let active = (*area, *dispatch) != (32, 4);
                    if found != active {
                        return Err(invalid());
                    }
                }
                _ => {}
            }
        }
        Ok(s)
    }

    fn definition(&self, host: &Record, archive: u8, row: u8) -> Result<(usize, &'static str)> {
        let Some(&Binding::Encounter {
            sprite_id,
            area,
            slot,
            ..
        }) = host.binding.as_deref()
        else {
            return Err(invalid());
        };
        let (sprite, reason) = match (archive, row) {
            (1, 1 | 3) | (4, 1) => (
                95,
                "Sprite 95 is installed by 0x8014DD3C before replacing the previous script.",
            ),
            (13, 0) => (238, "0x800C18D0 loads sprite 238 in both modes 13 and 16."),
            (13, 1) => (239, "0x800C1AE8 loads sprite 239 in both modes 13 and 16."),
            (22, 0) => (
                339,
                "0x800C188C installs sprite 339 before the first pose. The later sprite 170 has more programs.",
            ),
            _ if (area, slot) == (134, 6) => (
                403,
                "Class 150 reuses the live slot 5 sprite in place of an unallocated host.",
            ),
            _ => (
                sprite_id.ok_or_else(invalid)?,
                "Use this retained AREA definition only for the associated live encounter.",
            ),
        };
        Ok((
            *self
                .definitions
                .get(&(host.source.clone(), sprite))
                .ok_or_else(invalid)?,
            reason,
        ))
    }
}

fn bind(
    records: &mut [Record],
    table: usize,
    def: usize,
    reason: &str,
    edges: &mut Vec<Dependency>,
) {
    let id = records[table].id.clone();
    edges.push(Dependency::verified(
        "pose-source",
        &records[def].id,
        reason,
    ));
    records[def].uses.push(id);
}

pub(crate) fn associate(resources: &mut [Resource], records: &mut [Record]) -> Result<()> {
    let mut s = Sources::collect(records)?;
    let mut tables = 0;
    for i in 0..records.len() {
        let Some(&Binding::EnemyPose {
            archive,
            row,
            program_limit,
            ..
        }) = records[i].binding.as_deref()
        else {
            continue;
        };
        tables += 1;
        let id = records[i].id.clone();
        let hosts = s.users.remove(&id).unwrap_or_default();
        if hosts.is_empty() != (program_limit == 0) {
            return Err(invalid());
        }
        if hosts.is_empty() {
            continue;
        }
        let mut edges = Vec::new();
        for host in hosts {
            let user = records[host].id.clone();
            records[i].uses.push(user);
            if (archive, row) == (13, 3) {
                continue;
            }
            let (def, reason) = s.definition(&records[host], archive, row)?;
            let group = target(&records[def], "resident-group")?;
            if s.groups
                .get(group)
                .is_none_or(|&n| n < usize::from(program_limit))
            {
                return Err(Error::Invalid(format!("{id} exceeds {group}")));
            }
            bind(records, i, def, reason, &mut edges);
        }
        if (archive, row) == (13, 3) {
            for selector in programs(archive, usize::from(row), program_limit) {
                let mut count = 0;
                for &(p, j) in &s.party {
                    if u16::from(p) != selector {
                        continue;
                    }
                    count += 1;
                    if p == PARTY_SELECTOR {
                        let domain = records[j]
                            .dependencies
                            .iter_mut()
                            .find(|d| d.kind == "selector-domain")
                            .ok_or_else(invalid)?;
                        domain.target = Some(id.clone());
                        records[i].uses.push(records[j].id.clone());
                    }
                    bind(
                        records,
                        i,
                        j,
                        "GAME 0x801C1254 searches the installed party for ID 1. Use that root only when present. A miss leaves index 3 outside the three roots. The script supplies the mirror after 0x8014DC08.",
                        &mut edges,
                    );
                }
                if count != 3 {
                    return Err(invalid());
                }
            }
        }
        if archive == 2 {
            let effect = resources
                .iter_mut()
                .find(|r| r.source == "BIN/BMAGIC/MAGIC001.EMI" && r.kind == "effect-overlay")
                .ok_or_else(invalid)?;
            effect.dependencies.push(Dependency::verified("caster-script",&id,"0x801EF0F8..0x801EF4A4 read offsets 10..13 only with this enemy script installed as caster. The scratch target remains the effect work item."));
            records[i].uses.push(effect.id.clone());
        }
        Dependency::resolve(&mut records[i].dependencies, edges, &id)?;
    }
    if tables != 117 || !s.users.is_empty() {
        return Err(invalid());
    }
    Ok(())
}
