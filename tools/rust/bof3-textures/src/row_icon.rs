use crate::{
    Error, Result,
    area::bytes,
    atlas::Sprite,
    catalog::{Dependency, Resource},
    facility::Tile,
    graphics::Field,
    interface::entry,
    record::{Binding, Builder, CoordinateSpace, Record},
    scene::tag,
    vram::Pages,
};
use serde::{Deserialize, Serialize};
use std::collections::BTreeMap;

const GAME: &str = "BIN/ETC/GAME.EMI";
const FIRST: &str = "BIN/ETC/FIRST.EMI";
const BASE: usize = 0x80195800;
pub(crate) const ITEMS: [(usize, usize, u8, usize); 4] = [
    (0x801c8964, 18, 92, 13),
    (0x801c90dc, 24, 83, 14),
    (0x801c98a4, 22, 68, 14),
    (0x801c9e7c, 20, 52, 14),
];
const ABILITIES: usize = 0x801ca70c - BASE;
const ABILITY_COUNT: u8 = 228;
const CONSUMER: u32 = 0x801aea80;

fn invalid() -> Error {
    Error::Invalid("invalid item, ability or equipment icon selection".into())
}

#[derive(Clone, Copy, Debug, Deserialize, Serialize, PartialEq, Eq, PartialOrd, Ord)]
#[serde(rename_all = "kebab-case")]
pub enum Table {
    Equipment,
    Item,
    Ability,
}

impl Table {
    fn original(self) -> &'static [u8] {
        match self {
            Self::Equipment => &[8, 10, 9, 11, 12, 12],
            Self::Item => &[6, 8, 10, 9, 11, 12, 6, 6, 6, 6, 20, 21, 22],
            Self::Ability => &[6, 0, 1, 2, 4, 3, 5, 15, 16, 14],
        }
    }
}

#[derive(Clone, Copy, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(rename_all = "kebab-case", deny_unknown_fields)]
pub enum Request {
    Equipment(u8),
    Item { kind: u8, id: u8 },
    Ability(u8),
}

impl Request {
    fn input(self) -> Result<(Table, usize, usize)> {
        match self {
            Self::Equipment(slot) if slot < 6 => Ok((Table::Equipment, 0, 0)),
            Self::Item { kind, id } => {
                let (start, stride, count, field) =
                    *ITEMS.get(usize::from(kind)).ok_or_else(invalid)?;
                if id >= count {
                    return Err(invalid());
                }
                Ok((
                    Table::Item,
                    start - BASE + usize::from(id) * stride + field,
                    1,
                ))
            }
            Self::Ability(id) if id < ABILITY_COUNT => {
                Ok((Table::Ability, ABILITIES + usize::from(id) * 20 + 16, 2))
            }
            _ => Err(invalid()),
        }
    }

    pub fn slot(self, game: &[u8]) -> Result<u8> {
        let (table, at, width) = self.input()?;
        let field = bytes(game, at, width)?;
        let slot = match self {
            Self::Equipment(slot) => slot,
            Self::Item { .. } => field[0] & 15,
            Self::Ability(_) => {
                let bits = u16::from_le_bytes([field[0], field[1]]) & 0x1ff;
                if bits == 0 {
                    0
                } else {
                    bits.trailing_zeros() as u8 + 1
                }
            }
        };
        if usize::from(slot) >= table.original().len() {
            return Err(invalid());
        }
        Ok(slot)
    }

    pub fn draw(self, game: &[u8], code: &[u8], offset: usize) -> Result<Tile> {
        let slot = usize::from(self.slot(game)?);
        let (table, _, _) = self.input()?;
        let rows = bytes(code, offset, table.original().len())?;
        tile(rows[slot])
    }
}

pub fn tile(selector: u8) -> Result<Tile> {
    if selector > 22 {
        return Err(invalid());
    }
    Ok(Tile {
        page: 0x0f,
        clut: Some(if matches!(selector, 1 | 3 | 15) {
            0x780e
        } else {
            0x780c
        }),
        uv: [56 + 8 * selector, 248],
        size: [8, 8],
        consumer: CONSUMER,
    })
}

pub fn shade(mode: u8) -> u8 {
    if mode == 0 { 128 } else { 64 }
}

fn icons(parent: &Resource, data: &[u8]) -> Result<Vec<Record>> {
    let mut b = Builder::new(parent, data, CoordinateSpace::EntryPayload);
    for selector in 0..=22 {
        let t = tile(selector)?;
        Sprite {
            kind: "row-icon",
            selector: Some(selector),
            uv: t.uv,
            size: [8, 8],
            page: t.page,
            clut: t.clut.ok_or_else(invalid)?,
            consumer: CONSUMER,
        }
        .add(&mut b, None)?;
    }
    Ok(b.finish())
}

fn inputs(b: &mut Builder<'_>, game: &[u8]) -> Result<()> {
    let items = ITEMS.iter().enumerate().flat_map(|(kind, &(_, _, n, _))| {
        (0..n).map(move |id| Request::Item {
            kind: kind as u8,
            id,
        })
    });
    for request in items.chain((0..ABILITY_COUNT).map(Request::Ability)) {
        let (_, at, width) = request.input()?;
        let slot = request.slot(game)?;
        let id = b.add(
            "row-icon-input",
            at,
            width,
            format!("{request:?}/slot-{slot}"),
        )?;
        let r = b.record_mut(&id);
        r.pack = "fixed-gameplay-attribute-verified".into();
        r.binding = Some(Box::new(Binding::IconInput { request, slot }));
    }
    Ok(())
}

enum Source {
    Row(usize),
    Direct(u8),
}

fn selection(data: &[u8], at: usize, base: u32) -> Result<Source> {
    for distance in 1..=5 {
        let before = at.checked_sub(4 * distance).ok_or_else(invalid)?;
        let word = |pos| -> Result<u32> {
            Ok(u32::from_le_bytes(
                bytes(data, pos, 4)?.try_into().map_err(|_| invalid())?,
            ))
        };
        let load = word(before)?;
        if load >> 16 == 0x2406 {
            return Ok(Source::Direct(
                u8::try_from(load as u16).map_err(|_| invalid())?,
            ));
        }
        if load >> 16 == 0x9026 {
            let hi = word(before.checked_sub(8).ok_or_else(invalid)?)?;
            if hi >> 16 != 0x3c01 || word(before - 4)? & 0xffe0ffff != 0x00200821 {
                return Err(invalid());
            }
            let addr = (hi << 16).wrapping_add_signed(load as i16 as i32);
            return Ok(Source::Row(
                addr.checked_sub(base).ok_or_else(invalid)? as usize
            ));
        }
    }
    Err(invalid())
}

pub(crate) fn records(parent: &mut Resource, data: &[u8]) -> Result<Vec<Record>> {
    if parent.source == FIRST && parent.entry == Some(3) {
        return icons(parent, data);
    }
    let game = parent.sha256 == crate::menu::GAME_SHA;
    let expected = if game || parent.sha256 == crate::battle_resident::MENU {
        2
    } else if matches!(parent.kind.as_str(), "battle-results" | "fishing-auxiliary") {
        1
    } else if parent.kind == "interface-logic" {
        match parent.source.as_str() {
            "BIN/ETC/BATE.EMI" => 13,
            "BIN/ETC/SHISU.EMI" => 12,
            "BIN/ETC/STATUS.EMI" | "BIN/ETC/START.EMI" => 14,
            "BIN/ETC/SHOP.EMI" => 18,
            _ => return Ok(Vec::new()),
        }
    } else {
        return Ok(Vec::new());
    };
    let base = parent.load_argument.ok_or_else(invalid)?;
    let mut tables = BTreeMap::<usize, Vec<u32>>::new();
    let mut fixed = Vec::new();
    let mut sites = 0;
    for (i, &word) in data.as_chunks::<4>().0.iter().enumerate() {
        if u32::from_le_bytes(word) != 0x0c000000 | ((CONSUMER >> 2) & 0x03ffffff) {
            continue;
        }
        let at = i * 4;
        let site = base + at as u32;
        match selection(data, at, base)? {
            Source::Row(offset) => tables.entry(offset).or_default().push(site),
            Source::Direct(selector) => fixed.push((at, site, selector)),
        }
        sites += 1;
    }
    if sites != expected {
        return Err(invalid());
    }
    let mut rows = Vec::new();
    for (at, calls) in tables {
        let table = [Table::Item, Table::Equipment, Table::Ability]
            .into_iter()
            .find(|t| data.get(at..).is_some_and(|s| s.starts_with(t.original())))
            .ok_or_else(invalid)?;
        for (slot, &selector) in table.original().iter().enumerate() {
            parent.graphics.choice(at + slot, Field::RowIcon, 0..=22);
            rows.push((at + slot, table, slot as u8, selector, calls.clone()));
        }
    }
    tag(&mut parent.categories, "interface");
    parent.evidence.push("0x801AEA80: eight-pixel icon at (56 + 8*id,248) on FIRST page 0x0f. Nonzero mode halves the shade.".into());
    let mut b = Builder::new(parent, data, CoordinateSpace::EntryPayload);
    if game {
        inputs(&mut b, data)?;
    }
    for (at, table, slot, selector, calls) in rows {
        let id = b.add("row-icon-slot", at, 1, format!("{table:?}/slot-{slot}"))?;
        b.record_mut(&id).binding = Some(Box::new(Binding::RowIcon {
            table: Some(table),
            selector,
            slot: Some(slot),
            calls,
        }));
    }
    for (at, site, selector) in fixed {
        tile(selector)?;
        let id = b.add(
            "row-icon-call",
            at,
            4,
            format!("0x{site:08X}/icon-{selector}"),
        )?;
        let r = b.record_mut(&id);
        r.pack = "fixed-row-icon-call-verified".into();
        r.binding = Some(Box::new(Binding::RowIcon {
            selector,
            table: None,
            slot: None,
            calls: vec![site],
        }));
    }
    Ok(b.finish())
}

const PIXELS: &str = "GAME 0x801AEA80 selects page 0x0f and row 480. Icons 1, 3 and 15 use X=224. The rest use X=192.";
const ITEM: &str = "SLUS 0x80165E04 returns the low nibble in the item, weapon, armor or accessory record. The 13-byte visual lookup is local to the selected overlay. Preserve the gameplay class.";
const MAGIC: &str = "SLUS 0x801660DC reads the low nine bits at 0x801CA71C + 20*id. No bits selects zero. Otherwise the first set bit selects 1..9. Preserve the full attribute word.";
const EQUIP: &str = "An equipment slot selects one of six bytes. A direct icon call instead uses its own immediate.";

pub(crate) fn qualify(resources: &mut [Resource], records: &mut [Record]) -> Result<()> {
    let game = entry(resources, GAME, 0)?;
    let slus = crate::interface::executable(resources)?;
    let sheet = entry(resources, FIRST, 3)?;
    let bank = entry(resources, FIRST, 8)?;
    let mut pages = Pages::new(&[])?;
    crate::facility::install(&mut pages, resources, FIRST)?;
    if pages.page(15) != Some(sheet)
        || pages.active(0x780c, 16) != Some(bank)
        || pages.active(0x780e, 16) != Some(bank)
    {
        return Err(invalid());
    }
    let mut icons = BTreeMap::new();
    let mut readers = BTreeMap::new();
    let mut sources = BTreeMap::new();
    let mut counts = [0; 3];
    for (pos, r) in records.iter_mut().enumerate() {
        if let Some(Binding::IconInput { request, slot }) = r.binding.as_deref() {
            let (table, _, _) = request.input()?;
            sources
                .entry((table, *slot))
                .or_insert_with(Vec::new)
                .push(r.id.clone());
        }
        if r.kind == "row-icon" {
            let Some(Binding::InterfaceSprite {
                selector: Some(i),
                clut,
                ..
            }) = r.binding.as_deref()
            else {
                return Err(invalid());
            };
            if tile(*i)?.clut != Some(*clut) {
                return Err(invalid());
            }
            icons.insert(*i, (pos, r.id.clone()));
            Dependency::resolve(
                &mut r.dependencies,
                vec![
                    Dependency::verified("texture-source", &resources[sheet].id, PIXELS),
                    Dependency::verified("palette", &resources[bank].id, PIXELS),
                    Dependency::verified("consumer-selection", &resources[game].id, PIXELS),
                ],
                &r.id,
            )?;
            r.evidence_status = "consumer-qualified".into();
        }
    }
    for r in records.iter_mut() {
        let mut links = Vec::new();
        match r.binding.as_deref() {
            Some(Binding::IconInput { request, .. }) => {
                let (table, _, _) = request.input()?;
                let reason = if table == Table::Item { ITEM } else { MAGIC };
                links.push(Dependency::verified("consumer-selection", &slus, reason));
                counts[0] += 1;
            }
            Some(Binding::RowIcon {
                selector,
                table,
                slot,
                ..
            }) => {
                let &(i, ref icon) = icons.get(selector).ok_or_else(invalid)?;
                links.push(Dependency::verified("icon", icon, PIXELS));
                readers.entry(i).or_insert_with(Vec::new).push(r.id.clone());
                let why = match table {
                    Some(Table::Item) => ITEM,
                    Some(Table::Ability) => MAGIC,
                    _ => EQUIP,
                };
                links.push(Dependency::verified(
                    "consumer-selection",
                    &resources[game].id,
                    why,
                ));
                if let Some(n) = slot {
                    counts[1] += 1;
                    if let Some(t @ (Table::Item | Table::Ability)) = table {
                        links.push(Dependency::verified("attribute-reader", &slus, why));
                        if let Some(inputs) = sources.get(&(*t, *n)) {
                            for input in inputs {
                                links.push(Dependency::verified("selection-input", input, why));
                            }
                        } else {
                            r.evidence.push(
                                "No original gameplay input selects this stored icon slot.".into(),
                            );
                        }
                    }
                } else {
                    counts[2] += 1;
                }
            }
            _ => continue,
        }
        r.evidence_status = "consumer-qualified".into();
        Dependency::resolve(&mut r.dependencies, links, &r.id)?;
    }
    if icons.len() != 23 || counts != [523, 432, 36] {
        return Err(Error::Invalid(format!(
            "US icon inputs, table entries and direct calls {counts:?}"
        )));
    }
    for (pos, uses) in readers {
        records[pos].uses.extend(uses);
    }
    let results = entry(resources, "BIN/BATTLE/BATL_END.EMI", 0)?;
    resources[results].pack = "results-icon-table-verified".into();
    resources[results].findings.push("The final thirteen bytes select resident item icons. The upload and colors are shared with FIRST.".into());
    Ok(())
}
