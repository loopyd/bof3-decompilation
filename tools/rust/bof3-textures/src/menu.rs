use crate::{
    Error, Result,
    area::bytes,
    catalog::{Dependency, Resource},
    facility::{self, Tile},
    graphics::{Field, Layout},
    interface::entry,
    record::{Binding, Builder, CoordinateSpace, Record},
    residency::Load,
    scene::tag,
    vram::Pages,
};
use serde::{Deserialize, Serialize};
use std::collections::{BTreeMap, BTreeSet};

const GAME: &str = "BIN/ETC/GAME.EMI";
pub(crate) const GAME_SHA: &str =
    "1663ff2e78134fe15f3cae6fb4074acf14b68b79cfa02be0c7651eaf6a1728ff";
const GAME_BASE: u32 = 0x80195800;
const TABLES: [(usize, u8); 2] = [
    (0x801cce84 - GAME_BASE as usize, 62),
    (0x801ccf7c - GAME_BASE as usize, 53),
];

fn invalid() -> Error {
    Error::Invalid("invalid US menu sprite selector, list or page binding".into())
}

#[derive(Clone, Copy, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct Piece {
    pub offset: [i16; 2],
    pub sprite: u8,
}

impl Piece {
    pub fn position(self, base: [i16; 2]) -> [i16; 2] {
        std::array::from_fn(|i| base[i].wrapping_add(self.offset[i]))
    }
}

fn table(flags: u8) -> (usize, u8) {
    TABLES[usize::from(flags & 1)]
}

fn clut(flags: u8) -> u16 {
    if flags & 2 == 0 { 0x784b } else { 0x7888 }
}

pub fn pieces(data: &[u8], start: usize, flags: u8) -> Result<Vec<Piece>> {
    let mut result = Vec::new();
    let (_, count) = table(flags);
    for row in data.get(start..).ok_or_else(invalid)?.as_chunks::<3>().0 {
        if row[2] == 255 {
            return Ok(result);
        }
        if row[2] >= count {
            return Err(invalid());
        }
        result.push(Piece {
            offset: [row[0], row[1]].map(|v| i16::from(v as i8) * 8),
            sprite: row[2],
        });
    }
    Err(invalid())
}

pub fn sprite(game: &[u8], selector: u8, flags: u8) -> Result<Tile> {
    let (start, count) = table(flags);
    if selector >= count {
        return Err(invalid());
    }
    let row = bytes(game, start + 4 * usize::from(selector), 4)?;
    Tile {
        page: 0x1e - u16::from(flags & 1),
        clut: Some(clut(flags)),
        uv: [row[0], row[1]],
        size: [u16::from(row[2]), u16::from(row[3])],
        consumer: 0x801af2a0,
    }
    .bounded()
}

pub fn status_marker(game: &[u8]) -> Result<Tile> {
    let mut tile = sprite(game, 44, 1)?;
    tile.clut = Some(0x784c);
    tile.consumer = 0x801e6860;
    Ok(tile)
}

pub(crate) fn validate(resource: &Resource, data: &[u8]) -> Result<()> {
    if resource.sha256 == GAME_SHA {
        for flags in 0..=1 {
            for selector in 0..table(flags).1 {
                sprite(data, selector, flags)?;
            }
        }
    }
    Ok(())
}

pub(crate) fn list_fields(layout: &mut Layout, start: usize, count: usize, flags: u8) {
    for i in 0..count {
        let at = start + i * 3;
        layout.choice(at, Field::MenuX, 0..=255);
        layout.choice(at + 1, Field::MenuY, 0..=255);
        layout.choice(at + 2, Field::MenuSprite, 0..u16::from(table(flags).1));
    }
}

#[derive(Clone, Copy, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(rename_all = "kebab-case", deny_unknown_fields)]
pub enum Condition {
    Always,
    PanelBit { byte: u8, mask: u8, set: bool },
    CompareS1S6 { equal: bool },
    CompareS0 { value: u32, equal: bool },
}

#[derive(Clone, Copy, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct Call {
    pub site: u32,
    pub condition: Condition,
}

impl Call {
    pub fn selected(self, panel: &[u8; 0x24], [s0, s1, s6]: [u32; 3]) -> Result<bool> {
        Ok(match self.condition {
            Condition::Always => true,
            Condition::CompareS1S6 { equal } => (s1 == s6) == equal,
            Condition::CompareS0 { value, equal } => (s0 == value) == equal,
            Condition::PanelBit { byte, mask, set } => {
                (*panel.get(usize::from(byte)).ok_or_else(invalid)? & mask != 0) == set
            }
        })
    }
}

pub fn list_flags(choices: &[u8], panel: &[u8; 0x24]) -> Result<u8> {
    match choices {
        [flag @ 0..=1] => Ok(*flag),
        [0, 2] => Ok(if panel[0x14] == 0 { 0 } else { 2 }),
        _ => Err(invalid()),
    }
}

fn condition(setup: &[u32], first: bool) -> Result<Condition> {
    if setup.contains(&0x12360003) {
        return Ok(Condition::CompareS1S6 { equal: first });
    }
    if setup.contains(&0x16000003) || setup.windows(2).any(|w| w == [0x24020001, 0x16020003]) {
        return Ok(Condition::CompareS0 {
            value: u32::from(!setup.contains(&0x16000003)),
            equal: !first,
        });
    }
    let byte = setup
        .iter()
        .rev()
        .find_map(|w| match w {
            0x96220010 => Some(0x10),
            0x92220009 => Some(9),
            0x9262000d | 0x9263000d => Some(13),
            _ => None,
        })
        .ok_or_else(invalid)?;
    let mask = setup
        .windows(2)
        .rev()
        .find_map(|w| match w {
            [0x30420001, 0x10400003] | [0x30630001, 0x10600003] => Some(1),
            [0x30420002, 0x10400003] => Some(2),
            _ => None,
        })
        .ok_or_else(invalid)?;
    Ok(Condition::PanelBit {
        byte,
        mask,
        set: !first,
    })
}

struct List {
    flags: Vec<u8>,
    calls: Vec<Call>,
    pieces: Vec<Piece>,
}

fn immediate(setup: &[u32], reg: u32) -> Result<u8> {
    for (distance, &instruction) in setup.iter().rev().enumerate() {
        if instruction >> 16 == 0x2400 | reg {
            return u8::try_from(instruction as u16).map_err(|_| invalid());
        }
        if instruction == reg << 11 | 0x21 {
            return Ok(0);
        }
        if distance >= 2 && instruction >> 26 == 3 {
            break;
        }
    }
    Err(invalid())
}

fn pointers(words: &[u32], call: usize) -> Result<Vec<u32>> {
    let mut result = Vec::new();
    for i in (call.saturating_sub(13)..=call + 1).rev() {
        let word = words[i];
        if i < call && word >> 26 == 3 {
            break;
        }
        let (hi, lo) = if word >> 16 == 0x24c6 {
            let hi = words[i.saturating_sub(7)..i]
                .iter()
                .rev()
                .find(|&&v| v >> 16 == 0x3c06)
                .ok_or_else(invalid)?;
            (*hi, word)
        } else if word == 0x02803021 {
            let pair = words[i.saturating_sub(112)..i]
                .windows(2)
                .rev()
                .find(|w| w[0] >> 16 == 0x3c14 && w[1] >> 16 == 0x2694)
                .ok_or_else(invalid)?;
            (pair[0], pair[1])
        } else {
            continue;
        };
        result.push((hi << 16).wrapping_add_signed(lo as i16 as i32));
    }
    if !(1..=2).contains(&result.len()) {
        return Err(invalid());
    }
    result.reverse();
    Ok(result)
}

fn limits(parent: &Resource) -> Option<(usize, usize, usize, usize)> {
    match parent.sha256.as_str() {
        GAME_SHA => Some((10, 2, 4, 12)),
        crate::battle_resident::MENU => Some((59, 12, 10, 34)),
        crate::casino::GAMES => Some((4, 2, 2, 87)),
        _ if parent.load_argument == Some(0x801d0c00) => match parent.source.as_str() {
            "BIN/ETC/START.EMI" | "BIN/ETC/STATUS.EMI" => Some((75, 32, 30, 413)),
            "BIN/ETC/BATE.EMI" => Some((65, 24, 23, 274)),
            "BIN/ETC/SHISU.EMI" => Some((74, 26, 25, 280)),
            "BIN/ETC/SHOP.EMI" => Some((107, 37, 36, 330)),
            "BIN/ETC/SISYOU.EMI" => Some((0, 4, 4, 68)),
            _ => None,
        },
        _ => None,
    }
}

pub(crate) fn records(parent: &mut Resource, data: &[u8]) -> Result<Vec<Record>> {
    let Some(expected) = limits(parent) else {
        return Ok(Vec::new());
    };
    let base = parent.load_argument.ok_or_else(invalid)?;
    let mut lists = BTreeMap::<usize, List>::new();
    let mut draws = Vec::new();
    let mut calls = 0;
    let words: Vec<_> = data
        .as_chunks::<4>()
        .0
        .iter()
        .copied()
        .map(u32::from_le_bytes)
        .collect();
    for (i, &word) in words.iter().enumerate() {
        if word >> 26 != 3 {
            continue;
        }
        let target = 0x80000000 | (word & 0x03ffffff) << 2;
        let pc = base + 4 * i as u32;
        if !matches!(target, 0x801af270 | 0x801af2a0 | 0x801af390)
            || matches!(pc, 0x801af2cc | 0x801af454)
        {
            continue;
        }
        let setup = words.get(i.saturating_sub(19)..i + 2).ok_or_else(invalid)?;
        match target {
            0x801af270 => {
                if pc != 0x801e6860 || immediate(setup, 4)? != 44 || immediate(setup, 5)? != 1 {
                    return Err(invalid());
                }
                draws.push((i * 4, 44, 1, 0x784c));
            }
            0x801af2a0 => {
                let selector = immediate(setup, 6)?;
                let flags = immediate(setup, 7)?;
                if flags > 1 || selector >= table(flags).1 {
                    return Err(invalid());
                }
                draws.push((i * 4, selector, flags, clut(flags)));
            }
            _ => {
                calls += 1;
                let flags = if setup
                    .windows(4)
                    .any(|w| w == [0x10400003, 0x3821, 0x0012102b, 0x23840])
                {
                    vec![0, 2]
                } else {
                    vec![immediate(setup, 7)?]
                };
                let destinations = pointers(&words, i)?;
                for (branch, &addr) in destinations.iter().enumerate() {
                    let condition = if destinations.len() == 1 {
                        Condition::Always
                    } else {
                        condition(setup, branch == 0)?
                    };
                    let at = addr.checked_sub(base).ok_or_else(invalid)? as usize;
                    let list = lists.entry(at).or_insert(List {
                        flags: flags.clone(),
                        calls: Vec::new(),
                        pieces: pieces(data, at, flags[0])?,
                    });
                    if list.flags != flags || list.pieces.is_empty() || flags[0] > 1 {
                        return Err(invalid());
                    }
                    list.calls.push(Call {
                        site: pc,
                        condition,
                    });
                }
            }
        }
    }
    let actual = (
        draws.len(),
        calls,
        lists.len(),
        lists.values().map(|l| l.pieces.len()).sum::<usize>(),
    );
    if actual != expected {
        return Err(Error::Invalid(format!(
            "{}: US direct, list calls, lists, pieces {actual:?}, expected {expected:?}",
            parent.id
        )));
    }
    if parent.sha256 == crate::casino::GAMES {
        lists.clear();
    }
    let game = parent.sha256 == GAME_SHA;
    if game {
        validate(parent, data)?;
        for (start, count) in TABLES {
            for i in 0..usize::from(count) {
                rectangle_fields(&mut parent.graphics, start + 4 * i);
            }
        }
    }
    for (&start, list) in &lists {
        list_fields(
            &mut parent.graphics,
            start,
            list.pieces.len(),
            list.flags[0],
        );
    }
    tag(&mut parent.categories, "interface");
    parent.evidence.push("GAME 0x801AF270/2A0/390 selects a four-byte rectangle on page 0x1e or 0x1d. Calls fix the table. List entries supply signed offsets and a selector up to the first 255.".into());
    let mut b = Builder::new(parent, data, CoordinateSpace::EntryPayload);
    if game {
        for flags in 0..=1 {
            let (start, count) = table(flags);
            for selector in 0..count {
                let at = start + 4 * usize::from(selector);
                let a = bytes(data, at, 4)?;
                let id = b.add(
                    "menu-rectangle",
                    at,
                    4,
                    format!("0x801AF270/table-{flags}/sprite-{selector}"),
                )?;
                b.record_mut(&id).binding = Some(Box::new(Binding::MenuRectangle {
                    table: flags,
                    selector,
                    uv: [a[0], a[1]],
                    size: [a[2], a[3]],
                }));
            }
        }
    }
    for (at, list) in lists {
        let id = b.add(
            "menu-list",
            at,
            3 * (list.pieces.len() + 1),
            format!("0x801AF390/list-{:08X}", base + at as u32),
        )?;
        b.record_mut(&id).binding = Some(Box::new(Binding::MenuList {
            flags: list.flags,
            calls: list.calls,
            pieces: list.pieces,
        }));
    }
    for (at, selector, flags, clut) in draws {
        let id = b.add(
            "menu-draw",
            at,
            4,
            format!("0x{:08X}/table-{flags}/sprite-{selector}", base + at as u32),
        )?;
        let r = b.record_mut(&id);
        r.binding = Some(Box::new(Binding::MenuDraw {
            site: base + at as u32,
            selector,
            flags,
            clut,
        }));
        r.pack = "fixed-menu-call-verified".into();
    }
    Ok(b.finish())
}

pub(crate) fn rectangle_fields(layout: &mut Layout, at: usize) {
    layout.choice(at, Field::PanelU, 0..=255);
    layout.choice(at + 1, Field::PanelV, 0..=255);
    layout.choice(at + 2, Field::PanelWidth, 1..=255);
    layout.choice(at + 3, Field::PanelHeight, 1..=255);
}

const PAGE: &str = "GAME 0x801AF390 sets page 0x1e for table 0 or 0x1d for table 1. Direct 0x801AF2A0 calls inherit the draw mode. Edit the selected rectangle in GAME entry 0.";
const INK: &str = "0x801AF2A0 uses CLUT 0x784b. A nonzero panel byte +0x14 selects 0x7888 at the two-palette list calls. START and STATUS at 0x801E6860 read rectangle 44 with CLUT 0x784c.";
const TASK: &str = "COMMU04 0x801D16A4 sets task 2, state 0. When 0x80143BB0 is zero, 0x801D0C44 calls SLUS 0x80158C80. The entry at 0x80149B14 selects GAME 0x80199558 and 0x801995E0 calls 0x801999F8.";
const BATTLE: &str = "Task 8 at 0x800B2088. Battle or boss installs page 0x1d. At 0x801D6680 bit 0x10 of 0x801462E8 skips slot 8 and retains the preceding writer. Otherwise 0x801D66CC requests COMN_SE. Only a completed graphics transfer replaces the page.";
const DRAGON: &str = "0x800A4714 requests BATL_DRA. Ready at 0x800A474C precedes task 5 at 0x800A47B8. The panel table at 0x800969E4 selects the list and direct draws below 0x800B2088. Slot 3 restores X=896, leaving X=832 unchanged.";
const RETAINED: &str = "Use the last staged row 481. A base upload alone cannot select it. The 16 colors at X=176 survive transfers that do not stage this row.";
const SKIP: &str = "The installed window sheet has no page 0x1d list or direct sprite call in SISYOU. Its four lists use table 0 and retain row 481.";

struct Route {
    main: Option<usize>,
    windows: Vec<usize>,
    dragon: Option<usize>,
    low: Vec<usize>,
    high: Option<usize>,
    dormant: bool,
}

pub(crate) fn prior_rows(resources: &[Resource]) -> Result<Vec<usize>> {
    let rows: Vec<_> = resources
        .iter()
        .enumerate()
        .filter_map(|(i, r)| {
            let p = r.palette_upload.as_ref()?;
            (p.vram_y == 481 && p.vram_x_words == 0 && p.word_count == 256).then_some(i)
        })
        .collect();
    if rows.len() != 15 {
        return Err(invalid());
    }
    Ok(rows)
}

fn ordinary(resources: &[Resource], code: usize, previous: &[usize]) -> Result<Route> {
    let r = &resources[code];
    let source = match r.source.as_str() {
        GAME => facility::LABEL,
        source => source,
    };
    let mut pages = Pages::new(&[])?;
    let start = source == "BIN/ETC/START.EMI";
    let master = source == "BIN/ETC/SISYOU.EMI";
    if start {
        facility::install(&mut pages, resources, "BIN/ETC/FIRST.EMI")?;
    }
    crate::portrait::install(resources, &mut pages, source)?;
    if !master {
        pages.stage(0x7840, 256)?;
    }
    pages.stage(0x7880, 256)?;
    let window = pages.page(0x1d).ok_or_else(invalid)?;
    let low = pages.palette(0x784b, 16).ok_or_else(invalid)?;
    let high = pages.active(0x7888, 16).ok_or_else(invalid)?;
    if resources[window].source != source
        || resources[window].load_argument != Some(0x1a080200)
        || pages.active(0x784b, 32) != (!master).then_some(low)
        || !previous.contains(&low)
        || [low, high]
            .iter()
            .any(|&i| resources[i].source != if start { "BIN/ETC/FIRST.EMI" } else { source })
    {
        return Err(invalid());
    }
    let main = if source == facility::LABEL {
        None
    } else {
        let sheet = pages.page(0x1e).ok_or_else(invalid)?;
        if resources[sheet].source != source {
            return Err(invalid());
        }
        Some(sheet)
    };
    Ok(Route {
        main,
        windows: vec![window],
        dragon: None,
        low: if master { previous.to_vec() } else { vec![low] },
        high: Some(high),
        dormant: source == facility::CARDS,
    })
}

fn battle(resources: &[Resource], code: usize, previous: &[usize]) -> Result<Route> {
    let local = resources[code].source.as_str();
    let mut pages = Pages::new(&[])?;
    let mut writers = Vec::new();
    for (source, slot) in [
        (local, None),
        ("BIN/BATTLE/BATL_RET.EMI", Some(4)),
        ("BIN/BATTLE/BATL_SE.EMI", Some(5)),
        ("BIN/BATTLE/COMN_SE.EMI", Some(8)),
        ("BIN/BATTLE/BATL_DRA.EMI", Some(0)),
    ] {
        let i = resources
            .iter()
            .position(|r| r.source == source && r.load_argument == Some(0x1a080200))
            .ok_or_else(invalid)?;
        let r = &resources[i];
        if slot.is_some_and(|s| r.transfer.as_ref().is_none_or(|t| t.slot != s)) {
            return Err(invalid());
        }
        for mode in [
            Load::Bypassed,
            Load::AudioOnly,
            Load::Interrupted,
            Load::Completed,
        ] {
            let mut next = pages.clone();
            next.install(i, r, mode)?;
            let expected = match mode {
                Load::Completed => Some(i),
                Load::Interrupted => None,
                _ => pages.page(0x1d),
            };
            if next.page(0x1d) != expected {
                return Err(invalid());
            }
        }
        pages.install(i, r, Load::Completed)?;
        writers.push(i);
    }
    let dragon = writers.pop().ok_or_else(invalid)?;
    let back = entry(resources, "BIN/BATTLE/BATL_RE2.EMI", 0)?;
    pages.install(back, &resources[back], Load::Completed)?;
    if pages.page(0x1d) != Some(dragon) {
        return Err(invalid());
    }
    Ok(Route {
        main: None,
        windows: writers,
        dragon: Some(dragon),
        low: previous.to_vec(),
        high: None,
        dormant: false,
    })
}

fn link(resources: &mut [Resource], code: usize, route: &Route, game: usize) -> Result<()> {
    let master = resources[code].source == "BIN/ETC/SISYOU.EMI";
    let why = if master {
        SKIP
    } else if route.dragon.is_some() {
        BATTLE
    } else if code == game {
        TASK
    } else {
        PAGE
    };
    let mut logic = Vec::new();
    if code != game {
        logic.push(Dependency::verified(
            "interface-code",
            &resources[game].id,
            PAGE,
        ));
    }
    if code == game {
        let task = entry(resources, facility::LABEL, 6)?;
        logic.push(Dependency::verified(
            "consumer-selection",
            &resources[task].id,
            TASK,
        ));
        logic.push(Dependency::verified(
            "panel-dispatch",
            &crate::interface::executable(resources)?,
            TASK,
        ));
    }
    if route.dragon.is_some() {
        let common = resources
            .iter()
            .find(|r| {
                r.source == resources[code].source && r.sha256 == crate::battle_resident::COMMON
            })
            .ok_or_else(invalid)?;
        logic.push(Dependency::verified("archive-request", &common.id, BATTLE));
    }
    let colors = if route.low.len() == 1 { INK } else { RETAINED };
    for &row in &route.low {
        logic.push(Dependency::verified("palette", &resources[row].id, colors));
    }
    for &i in route.windows.iter().chain(&route.dragon) {
        let reason = if Some(i) == route.dragon { DRAGON } else { why };
        logic.push(Dependency::verified(
            if master {
                "installed-page"
            } else {
                "texture-source"
            },
            &resources[i].id,
            reason,
        ));
        let mut edges = vec![Dependency::verified(
            "texture-page",
            &resources[code].id,
            reason,
        )];
        for &row in &route.low {
            edges.push(Dependency::verified(
                "palette",
                &resources[row].id,
                if master { SKIP } else { colors },
            ));
        }
        let r = &mut resources[i];
        Dependency::resolve(&mut r.dependencies, edges, &r.id)?;
    }
    let r = &mut resources[code];
    Dependency::resolve(&mut r.dependencies, logic, &r.id)
}

fn resolve_draws(
    resources: &mut [Resource],
    records: &mut [Record],
    routes: &BTreeMap<String, Route>,
) -> Result<()> {
    let rectangles: BTreeMap<_, _> = records
        .iter()
        .enumerate()
        .filter_map(|(i, r)| {
            if let Some(Binding::MenuRectangle {
                table, selector, ..
            }) = r.binding.as_deref()
            {
                Some(((*table, *selector), (i, r.id.clone())))
            } else {
                None
            }
        })
        .collect();
    if rectangles.len() != 115 {
        return Err(invalid());
    }
    let mut uses = BTreeMap::<usize, Vec<String>>::new();
    for r in records.iter_mut() {
        let (flags, selectors, pc) = match r.binding.as_deref() {
            Some(Binding::ScrollCall { site, .. }) => (&[1u8][..], Vec::new(), *site),
            Some(Binding::MenuDraw {
                flags,
                selector,
                site,
                ..
            }) => (std::slice::from_ref(flags), vec![*selector], *site),
            Some(Binding::MenuList {
                flags,
                pieces,
                calls,
            }) => {
                let pc = calls.first().ok_or_else(invalid)?.site;
                if calls
                    .iter()
                    .any(|c| (c.site < 0x800b2088) != (pc < 0x800b2088))
                {
                    return Err(invalid());
                }
                (
                    flags.as_slice(),
                    pieces.iter().map(|p| p.sprite).collect(),
                    pc,
                )
            }
            Some(Binding::MenuPiece { sprite, .. }) => (&[0u8][..], vec![*sprite], 0),
            _ => continue,
        };
        let route = routes.get(&r.parent).ok_or_else(invalid)?;
        let mut edges = Vec::new();
        for selector in selectors.into_iter().collect::<BTreeSet<_>>() {
            let (i, rectangle) = rectangles
                .get(&(flags[0] & 1, selector))
                .ok_or_else(invalid)?;
            edges.push(Dependency::verified("sprite-rectangle", rectangle, PAGE));
            uses.entry(*i).or_default().push(r.id.clone());
        }
        if route.dormant {
            edges.push(Dependency::verified("inactive-copy",&r.parent,"Only slot 603 selects the frame and corner routines. The program in slot 602 never submits these sprites."));
        } else {
            let (sheets, reason) = if flags[0] & 1 == 0 {
                (route.main.as_slice(), PAGE)
            } else if route.dragon.is_some() && pc < 0x800b2088 {
                (route.dragon.as_slice(), DRAGON)
            } else {
                (
                    route.windows.as_slice(),
                    if route.dragon.is_some() {
                        BATTLE
                    } else if r.source == GAME {
                        TASK
                    } else {
                        PAGE
                    },
                )
            };
            if sheets.is_empty() {
                return Err(invalid());
            }
            for &i in sheets {
                edges.push(Dependency::verified(
                    "texture-source",
                    &resources[i].id,
                    reason,
                ));
                resources[i].uses.push(r.id.clone());
            }
            if route.low.len() == 1 {
                let row = route.low[0];
                edges.push(Dependency::verified("palette", &resources[row].id, INK));
                resources[row].uses.push(r.id.clone());
            } else {
                edges.push(Dependency::verified("palette-stage", &r.parent, RETAINED));
            }
            if flags.contains(&2) {
                let row = route.high.ok_or_else(invalid)?;
                edges.push(Dependency::verified("palette", &resources[row].id, INK));
                resources[row].uses.push(r.id.clone());
            }
        }
        Dependency::resolve(&mut r.dependencies, edges, &r.id)?;
    }
    for ((table, selector), (i, _)) in rectangles {
        let r = &mut records[i];
        let callers = uses.remove(&i).unwrap_or_default();
        if callers.is_empty() != matches!((table, selector), (0, 22) | (1, 19 | 30)) {
            return Err(Error::Invalid(format!(
                "{}: unexpected menu selector use",
                r.id
            )));
        }
        if callers.is_empty() {
            r.evidence.push("No original call selects this valid rectangle. An edited list may select it within its own table.".into());
        } else {
            r.uses.extend(callers);
        }
    }
    Ok(())
}

pub(crate) fn qualify(resources: &mut [Resource], records: &mut [Record]) -> Result<()> {
    let game = entry(resources, GAME, 0)?;
    let rows = prior_rows(resources)?;
    let mut routes = BTreeMap::new();
    for code in 0..resources.len() {
        if limits(&resources[code]).is_none() {
            continue;
        }
        let route = if resources[code].sha256 == crate::battle_resident::MENU {
            battle(resources, code, &rows)?
        } else {
            ordinary(resources, code, &rows)?
        };
        if !route.dormant {
            link(resources, code, &route, game)?;
        }
        routes.insert(resources[code].id.clone(), route);
    }
    if routes.len() != 51 {
        return Err(invalid());
    }
    resolve_draws(resources, records, &routes)
}
