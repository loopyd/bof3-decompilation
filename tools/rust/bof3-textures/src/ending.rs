use crate::{
    Error, Result,
    area::{bytes, half},
    catalog::{Dependency, Resource},
    facility::{Tile, install},
    graphics::Field,
    interface::{entry, executable},
    record::{Binding, Builder, Record},
    residency::Load,
    screen::{END, region},
    vram::{Pages, Vram},
};
use std::collections::{BTreeMap, BTreeSet};

const FILE: &str = "BIN/SCENARIO/SCENA17.EMI";
const RESTORE: &str = "BIN/ETC/ENDKANJI.EMI";
const AREA: &str = "BIN/WORLD04/AREA199.EMI";
const ADVANCE: usize = 0x2bdc;
const POINTERS: usize = 0x2c1c;
const STOP: usize = 345;
const WINDOW: usize = 16;

const COPY: &str = "SCENA17#0 0x801F77B4 waits for AREA199. At 0x801F7850 SetDrawMove copies (0,240 * display buffer,320,240) to (704,0). 0x801F88CC draws the saved framebuffer on direct pages 0x12B and 0x12F at 256 + 64 pixels. The later fade modulates both sprites.";
const ROLL: &str = "0x801F938C submits 16 lines starting at X 16, 22 pixels apart. Zero and -1 skip individual lines. Only a leading -1 ends scrolling. Layer 1 covers Y 0..29 and 210..239 with black tiles. The last logo is on row 350.";
const TAIL: &str = "With row 345 at the top, 0x801F93C8 also reads row 360 at 0x801F9DBC. It points to the next dispatch routine, 0x801F9504. Its 13 nonzero bytes yield offscreen glyphs at Y 330. Preserve the code and all pointer bytes used as advances.";
const FIN: &str = "0x801F8FAC skips when 0x8014832E is zero. The four callers draw FIN with additive blending. The first increases shade to 128. 0x801F8554 requests slot 608 at shade 128. Completion replaces both font pages without writing the FIN region or either CLUT.";

fn invalid() -> Error {
    Error::Invalid("invalid US ending glyph, roll pointer or screen extent".into())
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Draw {
    pub tile: Tile,
    pub at: [i16; 2],
    pub selector: u8,
    pub advance: u8,
}

pub fn capture(vram: &mut Vram, area: u16, buffer: u8) -> Result<bool> {
    if area != 199 {
        return Ok(false);
    }
    if buffer > 1 {
        return Err(invalid());
    }
    vram.copy([0, 240 * usize::from(buffer)], [704, 0], [320, 240])?;
    Ok(true)
}

pub fn backdrop() -> [Tile; 2] {
    [0x12b, 0x12f].map(|page| Tile {
        page,
        clut: None,
        uv: [0, 0],
        size: [if page == 0x12b { 256 } else { 64 }, 240],
        consumer: 0x801f88cc,
    })
}

fn logo(data: &[u8]) -> Result<Tile> {
    let clut = half(data, 0x25a0)? as u16;
    if !(0x7b80..=0x7b8f).contains(&clut) {
        return Err(invalid());
    }
    Tile {
        page: 0x3f,
        clut: Some(clut),
        uv: [0, half(data, 0x25a8)?.try_into().map_err(|_| invalid())?],
        size: [half(data, 0x25b0)? as u16, half(data, 0x25b8)? as u16],
        consumer: 0x801f9160,
    }
    .bounded()
}

pub fn fin(data: &[u8], enabled: bool) -> Result<Option<Draw>> {
    if !enabled {
        return Ok(None);
    }
    let x = half(data, 0x1920)?;
    let y = half(data, 0x196c)?;
    let w = half(data, 0x2460)?;
    let h = half(data, 0x2468)?;
    if x + w > 320 || y + h > 240 {
        return Err(invalid());
    }
    Ok(Some(Draw {
        tile: Tile {
            page: 0xbd,
            clut: Some(0x7b40),
            uv: [0, 0],
            size: [w as u16, h as u16],
            consumer: 0x801f8fac,
        }
        .bounded()?,
        at: [x as i16, y as i16],
        selector: 0,
        advance: 0,
    }))
}

fn mirrors(data: &[u8]) -> Result<[(usize, u16); 9]> {
    let [x, y] = fin(data, true)?.ok_or_else(invalid)?.at.map(|v| v as u16);
    let width = logo(data)?.size[0];
    Ok([
        (0x195c, x),
        (0x1960, y),
        (0x1a40, x),
        (0x1a44, y),
        (0x1aec, x),
        (0x1af0, y),
        (0x1ba8, x),
        (0x1bac, y),
        (0x2700, width),
    ])
}

pub(crate) fn synchronize(r: &Resource, data: &mut [u8]) -> Result<()> {
    if r.sha256 == END {
        for (at, value) in mirrors(data)? {
            data.get_mut(at..at + 2)
                .ok_or_else(invalid)?
                .copy_from_slice(&value.to_le_bytes());
        }
    }
    Ok(())
}

fn line(data: &[u8], row: usize, y: i16, output: &mut Vec<Draw>) -> Result<()> {
    let address = u32::from_le_bytes(bytes(data, POINTERS + 4 * row, 4)?.try_into().unwrap());
    if (row == STOP) != (address == u32::MAX) {
        return Err(invalid());
    }
    if address == 0 || address == u32::MAX {
        return Ok(());
    }
    let start = address.checked_sub(0x801f6c00).ok_or_else(invalid)? as usize;
    let tail = row == STOP + WINDOW - 1;
    let end = if tail {
        if start != 0x2904 {
            return Err(invalid());
        }
        0x2912
    } else {
        0xb14
    };
    let mut chars = data.get(start..end).ok_or_else(invalid)?.iter().copied();
    let mut next = || chars.next().ok_or_else(invalid);
    let mut clut = 0x7b80;
    let mut x = 16usize;
    loop {
        let selector = match next()? {
            0 => return Ok(()),
            b' ' => {
                x += 12;
                continue;
            }
            b'!' => {
                clut = 0x7b80 | u16::from(next()?.wrapping_sub(b'0') & 63);
                continue;
            }
            b'#' => next()?.wrapping_add(4),
            b'@' => {
                let tile = logo(data)?;
                if x + usize::from(tile.size[0]) > 320 {
                    return Err(invalid());
                }
                let advance = tile.size[0] as u8;
                output.push(Draw {
                    tile,
                    at: [x as i16, y],
                    selector: b'@',
                    advance,
                });
                x += usize::from(advance);
                continue;
            }
            ch @ b'A'..=b'Z' => ch - b'A',
            ch => ch.wrapping_sub(0x47),
        };
        if !tail && (selector >= 64 || x + 16 > 320 || clut > 0x7b8f) {
            return Err(invalid());
        }
        let advance = *data
            .get(ADVANCE + usize::from(selector))
            .ok_or_else(invalid)?;
        output.push(Draw {
            tile: Tile {
                page: 0x3f,
                clut: Some(clut),
                uv: [selector << 4, selector & 0xf0],
                size: [16, 16],
                consumer: 0x801f90bc,
            },
            at: [x as i16, y],
            selector,
            advance,
        });
        x += usize::from(advance);
    }
}

#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Roll {
    pub draws: Vec<Draw>,
    pub complete: bool,
}

pub fn roll(data: &[u8], step: usize) -> Result<Roll> {
    let step = step.min(STOP * 22);
    let first = step / 22;
    let mut draws = vec![];
    for i in 0..WINDOW {
        line(
            data,
            first + i,
            (i * 22) as i16 - (step % 22) as i16,
            &mut draws,
        )?;
    }
    Ok(Roll {
        draws,
        complete: first == STOP,
    })
}
struct Atlas {
    glyphs: BTreeMap<u8, BTreeSet<u16>>,
    tail: Vec<Draw>,
}

fn scan(data: &[u8]) -> Result<Atlas> {
    for (at, value) in mirrors(data)? {
        if half(data, at)? != usize::from(value) {
            return Err(invalid());
        }
    }
    let mut glyphs = BTreeMap::<u8, BTreeSet<u16>>::new();
    let mut logo_rows = Vec::new();
    let mut draws = Vec::new();
    for row in 0..STOP + WINDOW - 1 {
        draws.clear();
        line(data, row, 0, &mut draws)?;
        for d in &draws {
            if d.selector == b'@' {
                logo_rows.push(row);
            } else {
                glyphs
                    .entry(d.selector)
                    .or_default()
                    .insert(d.tile.clut.ok_or_else(invalid)?);
            }
        }
    }
    let mut tail = Vec::new();
    line(data, STOP + WINDOW - 1, 330, &mut tail)?;
    if logo_rows != [350] || glyphs.len() != 56 || tail.len() != 13 {
        return Err(invalid());
    }
    Ok(Atlas { glyphs, tail })
}

pub(crate) fn validate(r: &Resource, data: &[u8]) -> Result<()> {
    if r.sha256 == END {
        scan(data)?;
    }
    Ok(())
}

pub(crate) fn configure(r: &mut Resource, data: &[u8]) -> Result<()> {
    let atlas = scan(data)?;
    r.decode = "ending-display-verified".into();
    r.pack = "ending-screen-operands-verified".into();
    r.findings = vec![COPY.into(), ROLL.into(), TAIL.into(), FIN.into()];
    for i in atlas.glyphs.keys() {
        r.graphics
            .choice(ADVANCE + usize::from(*i), Field::EndingAdvance, 0..=255);
    }
    r.graphics.choice(0x1920, Field::ScreenX, 0..320);
    r.graphics.choice(0x196c, Field::ScreenY, 0..240);
    r.graphics.choice(0x2460, Field::ScreenWidth, 1..=256);
    r.graphics.choice(0x2468, Field::ScreenHeight, 1..=240);
    r.graphics
        .choice(0x25a0, Field::EndingClut, 0x7b80..=0x7b8f);
    r.graphics.choice(0x25a8, Field::PanelV, 0..=255);
    r.graphics.choice(0x25b0, Field::ScreenWidth, 1..=255);
    r.graphics.choice(0x25b8, Field::ScreenHeight, 1..=256);
    Ok(())
}

pub(crate) fn records(b: &mut Builder<'_>, source: &[u8]) -> Result<()> {
    let atlas = scan(source)?;
    for (selector, cluts) in atlas.glyphs {
        let offset = ADVANCE + usize::from(selector);
        region(
            b,
            "ending-glyph",
            offset,
            1,
            Binding::ScreenRegion {
                selector,
                uv: [selector << 4, selector & 0xf0],
                size: [16, 16],
                position: None,
                page: 0x3f,
                cluts: cluts.into_iter().collect(),
                advance: Some(source[offset]),
                consumer: 0x801f90bc,
            },
        )?;
    }
    let mark = logo(source)?;
    let fin = fin(source, true)?.ok_or_else(invalid)?;
    for (kind, at, t, selector, position, advance) in [
        (
            "ending-logo",
            0x25a0,
            mark,
            b'@',
            None,
            Some(mark.size[0] as u8),
        ),
        ("ending-fin", 0x2470, fin.tile, 0, Some(fin.at), None),
    ] {
        region(
            b,
            kind,
            at,
            4,
            Binding::ScreenRegion {
                selector,
                uv: t.uv,
                size: t.size,
                position,
                page: t.page,
                cluts: vec![t.clut.ok_or_else(invalid)?],
                advance,
                consumer: t.consumer,
            },
        )?;
    }
    region(
        b,
        "ending-lookahead",
        0x31bc,
        4,
        Binding::EndingLookahead {
            address: 0x801f9504,
            selectors: atlas.tail.iter().map(|d| d.selector).collect(),
            advances: atlas.tail.iter().map(|d| d.advance).collect(),
            y: 330,
        },
    )?;
    Ok(())
}
pub(crate) fn qualify(resources: &mut [Resource], records: &mut [Record]) -> Result<()> {
    let code = entry(resources, FILE, 0)?;
    let consumer = resources[code].id.clone();
    let slus = executable(resources)?;
    let mut pages = Pages::new(&[])?;
    install(&mut pages, resources, FILE)?;
    install(&mut pages, resources, AREA)?;
    let mut links = vec![
        Dependency::verified("framebuffer-copy", &slus, COPY),
        Dependency::verified(
            "area-surface",
            &resources[entry(resources, AREA, 12)?].id,
            COPY,
        ),
    ];
    let mut pairs = Vec::new();
    for (sheet, bank, page, clut, reason) in [(1, 3, 0xbd, 0x7b40, FIN), (2, 4, 0x3f, 0x7b80, ROLL)]
    {
        let image = entry(resources, FILE, sheet)?;
        let colors = entry(resources, FILE, bank)?;
        if [code, image, colors]
            .iter()
            .any(|&i| resources[i].transfer.as_ref().is_none_or(|t| t.slot != 678))
            || pages.page(page) != Some(image)
            || pages.active(clut, 256) != Some(colors)
        {
            return Err(invalid());
        }
        let palette = resources[colors].id.clone();
        let surface = vec![
            Dependency::verified("texture-source", &resources[image].id, reason),
            Dependency::verified("palette", &palette, reason),
        ];
        links.extend(surface.iter().cloned());
        pairs.push(surface);
        let r = &mut resources[image];
        Dependency::resolve(
            &mut r.dependencies,
            vec![
                Dependency::verified("texture-page", &consumer, reason),
                Dependency::verified("palette", &palette, reason),
            ],
            &r.id,
        )?;
        Dependency::resolve(
            &mut resources[colors].dependencies,
            vec![
                Dependency::verified("consumer-selection", &consumer, reason),
                Dependency::verified(
                    "palette-stage",
                    &consumer,
                    "0x801F7758 calls SLUS 0x8014E284 before requesting AREA199.",
                ),
            ],
            &palette,
        )?;
    }
    let mut seen = [0; 4];
    for r in records.iter_mut().filter(|r| r.source == FILE) {
        let k = match r.kind.as_str() {
            "ending-fin" => 0,
            "ending-glyph" => 1,
            "ending-logo" => 2,
            "ending-lookahead" => 3,
            _ => continue,
        };
        seen[k] += 1;
        let mut uses = pairs[usize::from(k != 0)].clone();
        if k == 3 {
            r.evidence.push(TAIL.into());
            uses.push(Dependency::verified("advance-source", &consumer, TAIL));
            r.pack = "fixed-offscreen-code-and-pointers-verified".into();
        }
        Dependency::resolve(&mut r.dependencies, uses, &r.id)?;
    }
    if seen != [1, 56, 1, 1] {
        return Err(invalid());
    }
    for (n, page) in [(0, 0x0f), (1, 0x3f)] {
        let i = entry(resources, RESTORE, n)?;
        let r = &resources[i];
        let first = entry(resources, "BIN/ETC/FIRST.EMI", 3 + 2 * n)?;
        if r.transfer.as_ref().is_none_or(|t| t.slot != 608) || r.sha256 != resources[first].sha256
        {
            return Err(invalid());
        }
        links.push(Dependency::verified("font-restore", &r.id, FIN));
        let before = pages.page(page);
        for mode in [
            Load::Bypassed,
            Load::AudioOnly,
            Load::Interrupted,
            Load::Completed,
        ] {
            pages.install(i, r, mode)?;
            let expected = match mode {
                Load::Bypassed | Load::AudioOnly => before,
                Load::Interrupted => None,
                Load::Completed => Some(i),
            };
            if pages.page(page) != expected
                || pages.page(0xbd) != Some(entry(resources, FILE, 1)?)
                || pages.active(0x7b40, 256) != Some(entry(resources, FILE, 3)?)
                || pages.active(0x7b80, 256) != Some(entry(resources, FILE, 4)?)
            {
                return Err(invalid());
            }
        }
    }
    Dependency::resolve(&mut resources[code].dependencies, links, &consumer)
}
