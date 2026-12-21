use crate::{
    Error, Result,
    area::{bytes, half},
    catalog::{Dependency, Resource},
    controller_copy::Move,
    controller_texture::Texture,
    facility::{Tile, bind_tile, install},
    graphics::Field,
    interface::entry,
    record::{Binding, Builder, CoordinateSpace, Record},
    scene::tag,
    vram::Pages,
};

const OVERLAY: &str = "d869b1540648c3fb98fe64cb9ec62a95b4f8082a111cfd15331a102b0d7a7dd2";
const AUX: &str = "9e8a6a98911ad64ea8c22d59ee39ae551f82da004d4e1b73fca8d1ab67ea9145";
const FIRST: &str = "BIN/ETC/FIRST.EMI";
const BASE: usize = 0x801d0c00;
const PAGES: usize = 0x801e2384 - BASE;
const SPRITES: usize = 0x801e2424 - BASE;
const EDGES: usize = 0x801e218c - BASE;
const CURSOR: usize = 0x801e1d0c - BASE;

fn invalid() -> Error {
    Error::Invalid("fishing menu selector, page or palette outside the US layout".into())
}

pub fn page(data: &[u8], id: u8) -> Result<u16> {
    if id >= 10 {
        return Err(invalid());
    }
    let at = PAGES + 16 * usize::from(id);
    let word = |i: usize| -> Result<u16> { Ok(half(data, at + 4 * i)? as u16) };
    let p = ((word(0)? & 3) << 7)
        | ((word(1)? & 3) << 5)
        | ((word(2)? & 1023) >> 6)
        | ((word(3)? & 256) >> 4);
    if p != [0x99, 0x1c, 0xd, 0x95, 0xc5, 0x11d, 0xf, 0x2f, 0x1e, 0x1d][usize::from(id)] {
        return Err(invalid());
    }
    Ok(p)
}

fn mode(selector: u8) -> Result<u8> {
    match selector {
        0..=1 | 3..=5 | 0xe..=0x1c => Ok(0),
        2 => Ok(1),
        6..=12 | 0x47..=0x49 => Ok(3),
        13 => Ok(5),
        0x1d..=0x24 | 0x33..=0x38 => Ok(8),
        0x25..=0x32 | 0x39..=0x46 => Ok(9),
        _ => Err(invalid()),
    }
}

pub fn bowl_copy(progress: u16, buffer: u8) -> Result<Option<Move>> {
    if progress > 3 || buffer > 1 {
        return Err(invalid());
    }
    Ok((progress == 0).then_some(Move {
        source: [0, 80 + usize::from(buffer) * 240],
        destination: [832, 256],
        extent: [64, 120],
    }))
}

pub fn sprite(data: &[u8], id: u8) -> Result<Tile> {
    let p = page(data, mode(id)?)?;
    let at = SPRITES + 16 * usize::from(id);
    let b = bytes(data, at, 16)?;
    let clut = if p & 0x100 != 0 {
        None
    } else {
        let y = half(b, 4)?;
        let x = half(b, 0)?;
        if x > 240
            || x & 15 != 0
            || (p & 128 != 0 && (x != 0 || !(483..=492).contains(&y)))
            || (p & 128 == 0 && !matches!(y, 481 | 482 | 491 | 492))
        {
            return Err(invalid());
        }
        Some(((y << 6) | (x >> 4)) as u16)
    };
    let tile = Tile {
        page: p,
        clut,
        uv: [b[12], b[13]],
        size: [half(b, 8)? as u16, half(b, 10)? as u16],
        consumer: 0x801e0dcc,
    }
    .bounded()?;
    if (id == 2 && (tile.size[0] > 64 || tile.size[1] > 56))
        || (id == 13
            && (u16::from(tile.uv[0]) + tile.size[0] > 64
                || u16::from(tile.uv[1]) + tile.size[1] > 120))
        || (p == 0x1d && tile.uv[1] < 120)
    {
        return Err(invalid());
    }
    Ok(tile)
}

pub fn catch(data: &[u8], id: u8) -> Result<Tile> {
    let mut t = sprite(data, 2)?;
    if id != 255 {
        if id >= 24 {
            return Err(invalid());
        }
        t.uv = [(id & 3) * 64, (id >> 2) * 40];
        t.clut = Some(0x7ac0 + u16::from(id));
    }
    t.bounded()
}

pub fn strip(data: &[u8], id: u8) -> Result<Tile> {
    if id >= 5 {
        return Err(invalid());
    }
    let b = bytes(data, EDGES + 10 * usize::from(id), 10)?;
    let page = match half(b, 8)? {
        832 => 0x1d,
        896 => 0x1e,
        _ => return Err(invalid()),
    };
    let t = Tile {
        page,
        clut: Some(0x7887),
        uv: [b[0], b[2]],
        size: [half(b, 4)? as u16, u16::from(b[6])],
        consumer: 0x801d799c,
    }
    .bounded()?;
    if (page == 0x1d && t.uv[1] < 120) || (0..2).any(|i| u16::from(t.uv[i]) + t.size[i] >= 256) {
        return Err(invalid());
    }
    Ok(t)
}

pub fn cursor(data: &[u8], frame: u32) -> Result<Tile> {
    let u = bytes(data, CURSOR, 4)?[((frame >> 3) & 3) as usize];
    Tile {
        page: page(data, 0)?,
        clut: Some(0x7a40),
        uv: [u, 72],
        size: [16, 16],
        consumer: 0x801d1850,
    }
    .bounded()
}

pub fn backdrop(aux: &[u8], frame: u32) -> Result<Texture> {
    let clut = half(aux, 0xf5f6c - 0xf5000)? as u16;
    if !(483..=492).contains(&(clut >> 6)) || clut & 63 != 0 {
        return Err(invalid());
    }
    Ok(Texture {
        page: 0x95,
        clut,
        window: Some([((frame << 1) & 96) as i16, 128, 32, 32]),
    })
}

pub fn label(color: u8, text: &[u8], width: u8) -> Result<Tile> {
    let c = i32::from(*text.first().ok_or_else(invalid)?);
    let w = width & 127;
    let (page, mut u, v) = if matches!(c, 0x12 | 0x13 | 0x15) {
        let n = i32::from(*text.get(1).ok_or_else(invalid)?)
            + match c {
                0x13 => 256,
                0x15 => 91,
                _ => 0,
            };
        (
            if c == 0x15 { 0x2f } else { 0x3f },
            12 * (n % 21),
            12 * (n / 21),
        )
    } else {
        (0x2f, 8 * ((c - 48) % 31), 72 + 12 * ((c - 48) / 31))
    };
    if width & 128 != 0 {
        u += 8 - i32::from(w);
    }
    Ok(Tile {
        page,
        clut: Some(0x7800 | u16::from(color & 15)),
        uv: [u as u8, v as u8],
        size: [u16::from(w), 12],
        consumer: 0x801d9774,
    })
}

pub(crate) fn validate(resource: &Resource, data: &[u8]) -> Result<()> {
    if resource.sha256 != OVERLAY {
        return Ok(());
    }
    for i in 0..10 {
        page(data, i)?;
    }
    for i in 0..74 {
        sprite(data, i)?;
    }
    for i in 0..5 {
        strip(data, i)?;
    }
    for i in 0..4 {
        cursor(data, i * 8)?;
    }
    Ok(())
}

pub(crate) fn records(parent: &mut Resource, data: &[u8]) -> Result<Vec<Record>> {
    if !matches!(parent.entry, Some(4 | 5)) {
        return Ok(Vec::new());
    }
    parent.storage = "minigame-code-and-tables".into();
    tag(&mut parent.categories, "minigame");
    if parent.sha256 == AUX && parent.load_argument == Some(0x800f5000) {
        parent.kind = "fishing-auxiliary".into();
        parent.decode = "fishing-backdrop-verified".into();
        parent.pack = "fishing-backdrop-palette-verified".into();
        parent.graphics.choice(
            0xf5f6c - 0xf5000,
            Field::ControllerClut,
            (483..=492).map(|y| y << 6),
        );
        parent
            .evidence
            .push("0x801D89A0,0x801E0C28:0x800F7094-and-0x800F500C".into());
        parent.findings=vec!["0x800F5E44 slides a 32 by 32 window under two 160 by 240 FT4s and resets the window at 0x800F602C.".into()];
        return Ok(Vec::new());
    }
    if parent.sha256 != OVERLAY || parent.load_argument != Some(0x801d0c00) {
        return Err(invalid());
    }
    parent.kind = "minigame-logic".into();
    parent.decode = "fishing-sprites-verified".into();
    parent.pack = "fishing-sprites-verified".into();
    parent.findings=vec!["Ten page records, 74 sprite records, five stretched strips and four cursor phases. The catch slot overrides the fallback UV and CLUT for an identified fish.".into()];
    validate(parent, data)?;
    let layout = &mut parent.graphics;
    for i in 0..74 {
        let at = SPRITES + 16 * usize::from(i);
        match mode(i)? {
            0 | 3 => layout.choice(at + 4, Field::FishingRow, 483..=492),
            1 | 8 | 9 => {
                layout.choice(at, Field::PanelPalette, 0..=15);
                if i == 2 {
                    layout.choice(at + 4, Field::FishingRow, 491..=492);
                } else {
                    layout.choice(at + 4, Field::FishingRow, 481..=482);
                }
            }
            _ => {}
        }
        layout.choice(
            at + 8,
            Field::FishingWidth,
            1..=if matches!(i, 2 | 13) { 64 } else { 256 },
        );
        layout.choice(
            at + 10,
            Field::FishingHeight,
            1..=match i {
                2 => 56,
                13 => 120,
                _ => 256,
            },
        );
        layout.choice(at + 12, Field::PanelU, 0..=if i == 13 { 63 } else { 255 });
        layout.choice(
            at + 13,
            Field::PanelV,
            match mode(i)? {
                5 => 0..=119,
                9 => 120..=255,
                _ => 0..=255,
            },
        );
    }
    for i in 0..5 {
        let at = EDGES + 10 * i;
        layout.choice(at, Field::PanelU, 0..=254);
        layout.choice(at + 2, Field::PanelV, 0..=254);
        layout.choice(at + 4, Field::FishingWidth, 1..=255);
        layout.choice(at + 6, Field::PanelHeight, 1..=255);
        layout.choice(at + 8, Field::FishingPage, [832, 896]);
    }
    for i in 0..4 {
        layout.choice(CURSOR + i, Field::PanelU, 0..=240);
    }
    let mut b = Builder::new(parent, data, CoordinateSpace::EntryPayload);
    for i in 0..74 {
        sprite(data, i)?.add(
            &mut b,
            "fishing-sprite",
            i,
            SPRITES + 16 * usize::from(i),
            16,
        )?;
    }
    for i in 0..5 {
        strip(data, i)?.add(&mut b, "fishing-strip", i, EDGES + 10 * usize::from(i), 10)?;
    }
    for i in 0..4 {
        cursor(data, u32::from(i) * 8)?.add(
            &mut b,
            "fishing-cursor",
            i,
            CURSOR + usize::from(i),
            1,
        )?;
    }
    Ok(b.finish())
}

pub fn fixed(site: u32) -> Result<Tile> {
    let (page, clut, uv, size) = match site {
        0x801d18f8 => (0x99, 0x7a40, [184, 72], [8, 8]),
        0x801d2c68 => (0x99, 0x7a40, [40, 88], [16, 8]),
        0x801d8274 => (0x1d, 0x7887, [88, 154], [8, 4]),
        _ => return Err(invalid()),
    };
    Ok(Tile {
        page,
        clut: Some(clut),
        uv,
        size,
        consumer: site,
    })
}

const BOWL: &str = "GAME#0 state 11 progress 0 calls 0x8017ABDC at 0x80198564. Layer 5 copies 64 by 120 words at (0,80+240*buffer) over (832,256). 0x801D15C0 selects page 0x11d for sprite 13 on layer 3. Later frames keep the copy. Without submission, retain the previous VRAM words.";
const READS: &str = "0x801E0C80 indexes ten 16-byte page records. 0x801E0DCC reads a sprite at 0x801E2424 + id*16. Render only when the caller submits the row. Unselected rows stay dormant.";
const STRIP: &str = "0x801D799C uses one of five 10-byte rows, stretching V by the caller height. Main calls use 0,1,4 and the auxiliary uses 0..3.";
const CURSOR_RULE: &str = "0x801D1840 selects page 0x99. (0x80143E6C >> 3) & 3 selects U at 0x801E1D0C. The 8 by 8 marker at 0x801D18F8 uses (184,72).";
const FISH: &str = "0x801E0F4C uses row 2 as stored for 0xFF. For a fish, U = 64*(id & 3), V = 40*(id >> 2), CLUT = 0x7AC0 + id. Page 0x1c.";
const WINDOW: &str = "0x800F5EF4 selects page 0x95 and window ((frame*2)&96,128,32,32). 0x800F5F10 draws two adjacent 160 by 240 quads, then 0x800F602C restores an unrestricted window.";
pub(crate) const TEXT: &str = "0x801D9774 uses upper page 0x2f for normal and escape 0x15, lower page 0x3f for 0x12/0x13, row 480 plus color & 15. Width bit 7 aligns the right edge.";
const PANEL: &str = "GAME#0 0x801AE3F0 draws frames with row 481 and the page 0x0f window. #4 and #5 submit window pieces on 0x1d and 0x1e with row 482.";
const CONTROL: &str = "GAME#0 0x801C7C70 contains the seven fishing handlers. The selected controller can submit only the recorded calls after the AREA has loaded. Failed guards draw nothing.";

const HANDLERS: [(u8, u32); 7] = [
    (2, 0x801d0c98),
    (3, 0x801d1b10),
    (5, 0x801d20c8),
    (12, 0x801d2bf0),
    (13, 0x801d3358),
    (15, 0x801d35cc),
    (26, 0x801d42a0),
];

fn controller(resources: &[Resource], r: &mut Record, main: usize, aux: usize) -> Result<()> {
    let Some(Binding::AreaController {
        selector,
        handler,
        calls: Some(calls),
        ..
    }) = r.binding.as_deref()
    else {
        return Err(invalid());
    };
    if !HANDLERS.contains(&(*selector, *handler)) {
        return Err(invalid());
    }
    let mut links = Vec::new();
    let mut mask = 0u8;
    for c in &calls.external {
        let (bit, rule, indices): (_, _, &[usize]) = match c.site {
            0x801d1850 => (1, CURSOR_RULE, &[13, 14]),
            0x801d18f8 => (2, CURSOR_RULE, &[13, 14]),
            0x801d2c68 => (
                4,
                "0x801D2C68 uses 0x99/0x7A40 at (40,88)..(56,96). A nonzero facing byte reverses U.",
                &[13, 14],
            ),
            0x801d79d0 => (8, STRIP, &[19, 22]),
            0x801d8274 => (
                16,
                "0x801D8274 stretches (88,154)..(96,158) on 0x1d with CLUT 0x7887.",
                &[19, 22],
            ),
            0x801d9774 => (32, TEXT, &[]),
            0x801e0e00 => (64, READS, &[]),
            _ => continue,
        };
        mask |= bit;
        links.push(Dependency::verified(
            "controller-sampling",
            &resources[main].id,
            rule,
        ));
        for &i in indices {
            let j = entry(resources, &r.source, i)?;
            links.push(Dependency::verified(
                if resources[j].upload.is_some() {
                    "texture-source"
                } else {
                    "palette"
                },
                &resources[j].id,
                rule,
            ));
        }
        if bit == 32 {
            let returned = entry(resources, "BIN/BATTLE/BATL_RET.EMI", 6)?;
            links.push(Dependency::verified(
                "texture-source",
                &resources[returned].id,
                crate::font::RETURN,
            ));
            for i in [3, 5, 8] {
                let j = entry(resources, FIRST, i)?;
                links.push(Dependency::verified(
                    if i == 8 { "palette" } else { "texture-source" },
                    &resources[j].id,
                    TEXT,
                ));
            }
        }
    }
    let expected = match selector {
        2 => 67,
        3 => 64,
        5 | 13 => 0,
        12 => 68,
        15 => 32,
        26 => 95,
        _ => return Err(invalid()),
    };
    if mask != expected {
        return Err(invalid());
    }
    if *selector == 26 {
        if calls
            .external
            .iter()
            .filter(|c| c.target == 0x800f7094)
            .count()
            != 8
        {
            return Err(invalid());
        }
        links.push(Dependency::verified("fishing-auxiliary",&resources[aux].id,"0x801D89A0..0x801D8C78 reach 0x800F7094. The auxiliary uses the AREA's own page table."));
    }
    if !links.is_empty() {
        Dependency::resolve(&mut r.dependencies, links, &r.id)?;
    }
    Ok(())
}

pub(crate) fn qualify(resources: &mut [Resource], records: &mut [Record]) -> Result<()> {
    let game = entry(resources, "BIN/ETC/GAME.EMI", 0)?;
    for source in [
        "BIN/WORLD00/AREA030.EMI",
        "BIN/WORLD02/AREA089.EMI",
        "BIN/WORLD03/AREA129.EMI",
    ] {
        let mut pages = Pages::new(&[])?;
        install(&mut pages, resources, FIRST)?;
        install(&mut pages, resources, source)?;
        let at = |i| entry(resources, source, i);
        let main = at(4)?;
        let aux = at(5)?;
        let field = at(13)?;
        let bank = at(14)?;
        let window = at(19)?;
        let panel = at(20)?;
        let accent = at(21)?;
        let edges = at(22)?;
        if resources[main].sha256 != OVERLAY
            || resources[aux].sha256 != AUX
            || pages.page(0x95) != Some(field)
            || pages.page(0x99) != Some(field)
            || pages.page(0x1c) != Some(field)
            || pages.page(0x1d) != Some(window)
            || pages.page(0x1e) != Some(panel)
            || pages.active(0x7840, 256) != Some(accent)
            || pages.active(0x7880, 256) != Some(edges)
            || (483..=492).any(|y| pages.active(y << 6, 256) != Some(bank))
        {
            return Err(invalid());
        }
        let mut count = 0;
        for r in records.iter_mut().filter(|r| r.source == source) {
            match r.binding.as_deref() {
                Some(Binding::MenuTile { selector, tile }) => {
                    let why = match r.kind.as_str() {
                        "fishing-sprite" if *selector == 2 => FISH,
                        "fishing-sprite" if *selector == 13 => {
                            if tile.page != 0x11d || tile.clut.is_some() {
                                return Err(invalid());
                            }
                            let links = vec![
                                Dependency::verified("texture-source", &resources[game].id, BOWL),
                                Dependency::verified("copy-order", &resources[window].id, BOWL),
                            ];
                            Dependency::resolve(&mut r.dependencies, links, &r.id)?;
                            resources[game].uses.push(r.id.clone());
                            resources[window].uses.push(r.id.clone());
                            count += 1;
                            continue;
                        }
                        "fishing-sprite" => READS,
                        "fishing-strip" => STRIP,
                        "fishing-cursor" => CURSOR_RULE,
                        _ => return Err(invalid()),
                    };
                    bind_tile(resources, &pages, r, *tile, why)?;
                    count += 1;
                }
                Some(Binding::AreaController { .. }) => {
                    controller(resources, r, main, aux)?;
                    count += 1;
                }
                _ => {}
            }
        }
        if count != 74 + 5 + 4 + 7 {
            return Err(invalid());
        }
        let mut reads = vec![Dependency::verified(
            "framebuffer",
            &resources[game].id,
            BOWL,
        )];
        for (owner, peer, rule) in [
            (field, bank, FISH),
            (window, edges, STRIP),
            (panel, edges, PANEL),
        ] {
            let mut links = vec![
                Dependency::verified("texture-page", &resources[main].id, rule),
                Dependency::verified("palette", &resources[peer].id, rule),
            ];
            if owner == window {
                links.push(Dependency::verified(
                    "copy-order",
                    &resources[game].id,
                    BOWL,
                ));
            }
            if owner == field {
                links.push(Dependency::verified(
                    "texture-page",
                    &resources[aux].id,
                    WINDOW,
                ));
            }
            reads.push(Dependency::verified(
                "texture-source",
                &resources[owner].id,
                rule,
            ));
            let r = &mut resources[owner];
            Dependency::resolve(&mut r.dependencies, links, &r.id)?;
        }
        for (i, why) in [(bank, READS), (accent, PANEL), (edges, STRIP)] {
            let mut links = vec![
                Dependency::verified("consumer-selection", &resources[main].id, why),
                Dependency::verified("palette-stage", &resources[game].id, CONTROL),
            ];
            if i != accent {
                links.push(Dependency::verified(
                    "consumer-selection",
                    &resources[aux].id,
                    if i == bank { WINDOW } else { STRIP },
                ));
            }
            reads.push(Dependency::verified("palette", &resources[i].id, why));
            let r = &mut resources[i];
            Dependency::resolve(&mut r.dependencies, links, &r.id)?;
        }
        reads.push(Dependency::verified(
            "fishing-auxiliary",
            &resources[aux].id,
            "0x801E0C28 calls 0x800F500C. Controller 26 also reaches 0x800F7094.",
        ));
        reads.push(Dependency::verified(
            "area-controller",
            &resources[game].id,
            CONTROL,
        ));
        let code = &mut resources[main];
        Dependency::resolve(&mut code.dependencies, reads, &code.id)?;
        let mut links = vec![Dependency::verified(
            "fishing-dispatch",
            &resources[main].id,
            STRIP,
        )];
        for (i, rule) in [
            (field, WINDOW),
            (bank, WINDOW),
            (window, STRIP),
            (panel, STRIP),
            (edges, STRIP),
            (accent, PANEL),
        ] {
            links.push(Dependency::verified(
                if resources[i].upload.is_some() {
                    "texture-source"
                } else {
                    "palette"
                },
                &resources[i].id,
                rule,
            ));
        }
        let code = &mut resources[aux];
        Dependency::resolve(&mut code.dependencies, links, &code.id)?;
    }
    Ok(())
}
