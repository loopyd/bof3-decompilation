use crate::{
    Error, Result,
    area::bytes,
    atlas::Sprite,
    catalog::{Dependency, Resource},
    facility::{ALTERNATE, CARDS, MANAGER, Tile, bind_tile, install},
    graphics::{Field, Layout},
    interface::entry,
    record::{Binding, Builder, CoordinateSpace, Record},
    scene::tag,
    vram::Pages,
};

pub(crate) const GAMES: &str = "c3b427f7db75b5cef294fd5f3e9adca9e1a6cb4657a440a4c6730c8be2a9070c";
const ATLAS: &str = "cfc35ac81e1eb971553dfa0e92b1df520ab3bbfe9909403067b19a1f0748f4a2";
const FIRST: &str = "BIN/ETC/FIRST.EMI";
const BASE: usize = 0x801d0c00;
const PANEL: usize = 0x801dac60 - BASE;
const WINDOW: usize = 0x801dae88 - BASE;
const ICON: usize = 0x801daedc - BASE;
const TABLES: [(usize, u8); 2] = [(0x801daf00 - BASE, 53), (0x801dafa4 - BASE, 34)];

fn invalid() -> Error {
    Error::Invalid("invalid casino submode, graphic or page binding".into())
}

pub fn sheet_sample(selector: u8) -> Result<Tile> {
    let back = selector == 255;
    let i = if back { 0 } else { selector };
    if !matches!(i, 0..=9 | 11) {
        return Err(invalid());
    }
    Ok(Tile {
        page: 0x1e,
        clut: Some(if back { 0x7bc8 } else { 0x7bc9 }),
        uv: [32 * (i & 7), 40 * (i >> 3)],
        size: [32, 40],
        consumer: 0x801d2cf8,
    })
}

pub fn card(submode: u8, selector: u8) -> Result<Option<Tile>> {
    match submode {
        0 | 1 if matches!(selector, 1..=9 | 255) => Ok(Some(sheet_sample(selector)?)),
        2 | 3 => Ok(None),
        _ => Err(invalid()),
    }
}

pub fn panel(data: &[u8], submode: u8, selector: u8) -> Result<Option<Tile>> {
    let used = match (submode, selector) {
        (0 | 1, 0..=8) | (0, 9..=10) | (1, 11..=17) => true,
        (0..=3, 0..=17) => false,
        _ => return Err(invalid()),
    };
    if !used {
        return Ok(None);
    }
    Ok(Some(panel_tile(data, selector)?))
}

fn panel_tile(data: &[u8], selector: u8) -> Result<Tile> {
    let a = bytes(data, PANEL + 4 * usize::from(selector), 4)?;
    Tile {
        page: 0x1d,
        clut: Some(0x7887),
        uv: [a[0], a[1]],
        size: [u16::from(a[2]), u16::from(a[3])],
        consumer: 0x801d2edc,
    }
    .bounded()
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Alternate {
    Window,
    Icon,
}

impl Alternate {
    fn info(self) -> (&'static str, usize, u8, usize, u32) {
        match self {
            Self::Window => ("casino-window", WINDOW, 14, 6, 0x801d875c),
            Self::Icon => ("casino-icon", ICON, 9, 4, 0x801d8f8c),
        }
    }
    pub fn tile(self, data: &[u8], selector: u8) -> Result<Tile> {
        let (_, offset, count, stride, consumer) = self.info();
        if selector >= count {
            return Err(invalid());
        }
        let a = bytes(data, offset + stride * usize::from(selector), stride)?;
        let x = a[stride - 2];
        let y = a[stride - 1];
        if x & 15 != 0 || !(1..=2).contains(&y) {
            return Err(invalid());
        }
        let size = match self {
            Self::Window => [u16::from(a[2]), u16::from(a[3])],
            Self::Icon => [40, 48],
        };
        Tile {
            page: 0x1e,
            clut: Some(((480 + u16::from(y)) << 6) | u16::from(x >> 4)),
            uv: [a[0], a[1]],
            size,
            consumer,
        }
        .bounded()
    }
    pub fn draw(self, data: &[u8], submode: u8, selector: u8) -> Result<Option<Tile>> {
        if submode > 3 || selector >= self.info().2 {
            return Err(invalid());
        }
        if submode != 3 || self == Self::Window && !matches!(selector, 1 | 6..=13) {
            return Ok(None);
        }
        Ok(Some(self.tile(data, selector)?))
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Piece {
    pub offset: [i16; 2],
    pub sprite: u8,
}

pub fn frame(data: &[u8], table: u8) -> Result<Vec<Piece>> {
    let &(start, n) = TABLES.get(usize::from(table)).ok_or_else(invalid)?;
    let b = bytes(data, start, 3 * (usize::from(n) + 1))?;
    if b[b.len() - 1] != 255 {
        return Err(invalid());
    }
    b[..b.len() - 3]
        .as_chunks::<3>()
        .0
        .iter()
        .map(|row| {
            if row[2] >= 62 {
                return Err(invalid());
            }
            Ok(Piece {
                offset: [row[0], row[1]].map(|v| i16::from(v as i8) * 8),
                sprite: row[2],
            })
        })
        .collect()
}

pub fn frame_sprite(game: &[u8], sprite: u8, flags: u8) -> Result<Tile> {
    let (offset, count, page) = if flags & 1 == 0 {
        (0x801cce84, 62, 0x1e)
    } else {
        (0x801ccf7c, 53, 0x1d)
    };
    if sprite >= count {
        return Err(invalid());
    }
    let a = bytes(game, offset - 0x80195800 + 4 * usize::from(sprite), 4)?;
    Tile {
        page,
        clut: Some(if flags & 2 == 0 { 0x784b } else { 0x7888 }),
        uv: [a[0], a[1]],
        size: [u16::from(a[2]), u16::from(a[3])],
        consumer: 0x801af2a0,
    }
    .bounded()
}

fn size_choices(layout: &mut Layout, at: usize) {
    layout.choice(at, Field::PanelU, 0..=255);
    layout.choice(at + 1, Field::PanelV, 0..=255);
    layout.choice(at + 2, Field::PanelWidth, 1..=255);
    layout.choice(at + 3, Field::PanelHeight, 1..=255);
}

pub(crate) fn validate(resource: &Resource, data: &[u8]) -> Result<()> {
    if resource.sha256 != GAMES {
        return Ok(());
    }
    for i in 0..18 {
        panel_tile(data, i)?;
    }
    for group in [Alternate::Window, Alternate::Icon] {
        for i in 0..group.info().2 {
            group.tile(data, i)?;
        }
    }
    for table in 0..2 {
        frame(data, table)?;
    }
    Ok(())
}

fn logic(parent: &mut Resource, data: &[u8]) -> Result<Vec<Record>> {
    if !matches!(
        (parent.source.as_str(), parent.entry),
        (CARDS, Some(8)) | (ALTERNATE, Some(7))
    ) || parent.load_argument != Some(0x801d0c00)
    {
        return Err(invalid());
    }
    for (start, n, low, high) in [
        (0x801dabcc, 26, 0x801d0c50u32, 0x801d3568u32),
        (0x801dacb8, 18, 0x801d3568, 0x801d5034),
        (0x801dad68, 10, 0x801d5034, 0x801d5d5c),
        (0x801dadec, 39, 0x801d5d5c, 0x801dabcc),
    ] {
        for target in bytes(data, start - BASE, n * 4)?.as_chunks::<4>().0 {
            let pc = u32::from_le_bytes(*target);
            if pc & 3 != 0 || !(low..high).contains(&pc) {
                return Err(invalid());
            }
        }
    }
    parent.kind = "casino-logic".into();
    parent.storage = "interface-code-and-tables".into();
    parent.decode = "casino-selection-verified".into();
    parent.pack = "casino-tables-verified".into();
    parent
        .evidence
        .push("0x801DABCC,0x801DACB8,0x801DAD68,0x801DADEC:four-progress-dispatchers".into());
    parent.findings = vec![
        if parent.source == CARDS {
            FACES
        } else {
            REPLACE
        }
        .into(),
    ];
    tag(&mut parent.categories, "interface");
    tag(&mut parent.categories, "minigame");
    validate(parent, data)?;
    let fields = &mut parent.graphics;
    for i in 0..18 {
        size_choices(fields, PANEL + 4 * i);
    }
    for group in [Alternate::Window, Alternate::Icon] {
        let (_, start, count, stride, _) = group.info();
        for i in 0..usize::from(count) {
            let at = start + stride * i;
            if group == Alternate::Window {
                size_choices(fields, at);
            } else {
                fields.choice(at, Field::PanelU, 0..=216);
                fields.choice(at + 1, Field::PanelV, 0..=208);
            }
            fields.choice(at + stride - 2, Field::PanelPalette, 0..=15);
            fields.choice(at + stride - 1, Field::PanelRow, 1..=2);
        }
    }
    for (start, count) in TABLES {
        for i in 0..usize::from(count) {
            let at = start + 3 * i;
            fields.choice(at, Field::MenuX, 0..=255);
            fields.choice(at + 1, Field::MenuY, 0..=255);
            fields.choice(at + 2, Field::MenuSprite, 0..=61);
        }
    }
    let mut b = Builder::new(parent, data, CoordinateSpace::EntryPayload);
    for i in 0..18u8 {
        panel_tile(data, i)?.add(&mut b, "casino-panel", i, PANEL + 4 * usize::from(i), 4)?;
    }
    for group in [Alternate::Window, Alternate::Icon] {
        let (kind, start, count, stride, _) = group.info();
        for i in 0..count {
            group
                .tile(data, i)?
                .add(&mut b, kind, i, start + stride * usize::from(i), stride)?;
        }
    }
    for (table, (start, _)) in TABLES.into_iter().enumerate() {
        let table = table as u8;
        for (i, piece) in frame(data, table)?.into_iter().enumerate() {
            let id = b.add(
                "casino-frame",
                start + 3 * i,
                3,
                format!("0x801AF390/table-{table}/piece-{i}"),
            )?;
            let r = b.record_mut(&id);
            r.binding = Some(Box::new(Binding::MenuPiece {
                table,
                offset: piece.offset,
                sprite: piece.sprite,
            }));
        }
    }
    Ok(b.finish())
}

pub(crate) fn records(parent: &mut Resource, data: &[u8]) -> Result<Vec<Record>> {
    if parent.sha256 == GAMES {
        return logic(parent, data);
    }
    if parent.source != CARDS || parent.entry != Some(0) {
        return Ok(Vec::new());
    }
    if parent.sha256 != ATLAS {
        return Err(invalid());
    }
    let mut b = Builder::new(parent, data, CoordinateSpace::EntryPayload);
    for selector in (0..=9).chain([11u8, 255]) {
        let tile = sheet_sample(selector)?;
        Sprite {
            kind: match selector {
                255 => "casino-back",
                11 => "casino-blank",
                _ => "casino-card",
            },
            selector: Some(selector),
            uv: tile.uv,
            size: [32, 40],
            page: tile.page,
            clut: tile.clut.ok_or_else(invalid)?,
            consumer: tile.consumer,
        }
        .add(&mut b, None)?;
    }
    Ok(b.finish())
}

const FACES: &str = "Modes 0 and 1 at 0x801D0C50 and 0x801D3568. 0x801D2750 rejects zero and values above nine. 0x801D2CF8 uses CLUT 0x7bc9 for the nine digits and 0x7bc8 at (0,0) for 255. Mode 2 at 0x801D5034 has no card or panel reads.";
const SPARE: &str = "Page 0x1e on slot 602. The patterned face at (0,0) and blank border at (96,40) use the face palette for inspection only. Neither is dealt. Back 255 shares the first indices with a separate palette.";
const PANELS: &str = "0x801D2EDC reads four bytes at 0x801DAC60 + 4*id on page 0x1d with CLUT 0x7887. Cash and pot use 0..8 in modes 0 and 1. Mode 0 uses labels 9,10. Mode 1 frames the board with 11..17.";
const REPLACE: &str = "Mode 3 at 0x801D5D5C enters the table at 0x801DADEC. Slot 603 replaces page 0x1e with its own interface sheet. It never reaches 0x801D2CF8 or uses CLUTs 0x7bc8 and 0x7bc9, even if they survive an earlier slot 602.";
const ALT: &str = "0x801D875C reads 6-byte window pieces 1 and 6..13 at 0x801DAE88. 0x801D9170 passes the record byte at 0x8014496D + 164*record to 0x801D8F8C for a 40 by 48 portrait at 0x801DAEDC + 4*id. Both read page 0x1e.";
const FRAME: &str = "0x801D91DC and 0x801D9A9C pass 0x801DAF00 or 0x801DAFA4 to GAME 0x801AF390. Signed offsets count eight pixels. Stop on 255. Flags 0 select the table at 0x801CCE84, page 0x1e and CLUT 0x784b.";
const EDGE: &str = "0x801D9B80 applies five 8 by 8 windows on page 0x1d with CLUT 0x784b. It resets the window, then draws corners 35,38,39,41 with flags 1 via GAME 0x801AF2A0 and 0x801CCF7C.";
const BASE_UI: &str = "0x801AE3F0 uses the FIRST panel window with row 481. Text uses resident glyphs. Mode 3 also draws six cells at 0x801D9984..0x801D9A7C on page 0x2f with row 480.";
const DORMANT: &str = "The code is identical in slots 602 and 603. The selected progress tables cannot submit this row in this archive. A local edit preserves the other copy.";

pub(crate) fn qualify(resources: &mut [Resource], records: &mut [Record]) -> Result<()> {
    let game = entry(resources, "BIN/ETC/GAME.EMI", 0)?;
    let manager = entry(resources, MANAGER, 0)?;
    let font = entry(resources, FIRST, 3)?;
    let ink = entry(resources, FIRST, 8)?;
    for (source, window_id) in [(CARDS, 2), (ALTERNATE, 1)] {
        let mut pages = Pages::new(&[])?;
        install(&mut pages, resources, FIRST)?;
        install(&mut pages, resources, source)?;
        let alternate = source == ALTERNATE;
        let code = entry(resources, source, window_id + 6)?;
        let sheet = entry(resources, source, 0)?;
        let window = entry(resources, source, window_id)?;
        let row1 = entry(resources, source, window_id + 1)?;
        let row2 = entry(resources, source, window_id + 2)?;
        if resources[code].sha256 != GAMES
            || pages.page(0x1e) != Some(sheet)
            || pages.page(0x1d) != Some(window)
            || pages.page(0xf) != Some(font)
            || pages.active(0x7800, 256) != Some(ink)
            || pages.active(0x7840, 256) != Some(row1)
            || pages.active(0x7880, 256) != Some(row2)
        {
            return Err(invalid());
        }
        let route = if alternate { REPLACE } else { FACES };
        let mut links = vec![
            Dependency::verified("card-branch", &resources[manager].id, route),
            Dependency::verified("texture-source", &resources[font].id, BASE_UI),
            Dependency::verified("palette", &resources[ink].id, BASE_UI),
            Dependency::verified("interface", &resources[game].id, BASE_UI),
        ];
        let mut banks = vec![
            (row1, BASE_UI),
            (row2, if alternate { ALT } else { PANELS }),
        ];
        let mut surfaces = vec![(
            window,
            if alternate { EDGE } else { PANELS },
            vec![if alternate { row1 } else { row2 }],
        )];
        if alternate {
            surfaces.push((sheet, ALT, vec![row1, row2]));
            links.push(Dependency::verified(
                "interface",
                &resources[game].id,
                FRAME,
            ));
            links.push(Dependency::verified("interface", &resources[game].id, EDGE));
        } else {
            let faces = entry(resources, source, 1)?;
            if pages.active(0x7bc8, 32) != Some(faces) {
                return Err(invalid());
            }
            banks.push((faces, FACES));
            surfaces.push((sheet, FACES, vec![faces]));
        }
        let code_id = resources[code].id.clone();
        for (i, rule, palettes) in surfaces {
            let mut consumers = vec![Dependency::verified("texture-page", &code_id, rule)];
            for bank in palettes {
                consumers.push(Dependency::verified("palette", &resources[bank].id, rule));
            }
            links.push(Dependency::verified(
                "texture-source",
                &resources[i].id,
                rule,
            ));
            let r = &mut resources[i];
            Dependency::resolve(&mut r.dependencies, consumers, &r.id)?;
        }
        for (i, rule) in banks {
            let consumers = vec![
                Dependency::verified("consumer-selection", &code_id, rule),
                Dependency::verified("palette-stage", &resources[game].id, route),
            ];
            links.push(Dependency::verified("palette", &resources[i].id, rule));
            let r = &mut resources[i];
            Dependency::resolve(&mut r.dependencies, consumers, &r.id)?;
        }
        let logic = &mut resources[code];
        Dependency::resolve(&mut logic.dependencies, links, &logic.id)?;
        let mut count = 0;
        for r in records
            .iter_mut()
            .filter(|r| r.source == source && r.kind.starts_with("casino-"))
        {
            count += 1;
            let mut selected = Vec::new();
            let reason = match r.binding.as_deref() {
                Some(Binding::InterfaceSprite {
                    selector: Some(i), ..
                }) if !alternate => {
                    let why = if matches!(i, 0 | 11) { SPARE } else { FACES };
                    selected.push(Dependency::verified(
                        "texture-source",
                        &resources[sheet].id,
                        why,
                    ));
                    selected.push(Dependency::verified(
                        "palette",
                        &resources[entry(resources, source, 1)?].id,
                        why,
                    ));
                    why
                }
                Some(Binding::MenuTile { tile, selector }) => {
                    let why = match (r.kind.as_str(), alternate, *selector) {
                        ("casino-panel", false, _) => PANELS,
                        ("casino-window", true, 1 | 6..=13) | ("casino-icon", true, _) => ALT,
                        _ => DORMANT,
                    };
                    if why != DORMANT {
                        bind_tile(resources, &pages, r, *tile, why)?;
                    }
                    why
                }
                Some(Binding::MenuPiece { .. }) if alternate => {
                    for (kind, i) in [
                        ("interface", game),
                        ("texture-source", sheet),
                        ("palette", row1),
                    ] {
                        selected.push(Dependency::verified(kind, &resources[i].id, FRAME));
                        resources[i].uses.push(r.id.clone());
                    }
                    FRAME
                }
                Some(Binding::MenuPiece { .. }) => DORMANT,
                _ => return Err(invalid()),
            };
            selected.push(Dependency::verified("card-branch", &code_id, reason));
            Dependency::resolve(&mut r.dependencies, selected, &r.id)?;
        }
        if count != if alternate { 128 } else { 140 } {
            return Err(invalid());
        }
    }
    Ok(())
}
