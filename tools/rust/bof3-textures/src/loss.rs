use crate::{
    Error, Result,
    area::{bytes, half},
    catalog::{Dependency, Resource},
    facility::{Tile, install},
    graphics::Field,
    interface::{entry, executable},
    record::{Binding, Builder, Record},
    screen::{OVER, region},
    vram::Pages,
};

const FILE: &str = "BIN/BATTLE/BATL_OVR.EMI";
const REQUEST: &str = "BATTLE#3 0x801D6C2C requests slot 2 for result 2. The dispatcher at 0x801D6DE4 waits at 0x801D6EB4 before entering 0x801EEC04.";
const DRAW: &str = "BATL_OVR#0 restores row 506 at 0x801EEC50. State 2 submits the black tile and three sprites. States 3 and 4 add the lettering. Only state 3 submits the subtractive wipe at 0x801EF47C.";
const POSE: &str = "On fade completion 0x801EEC7C sets party slots 0..count to action 28 + facing, screen coordinates at +0x2E/30 and flag 0x80. SLUS 0x8014D8D4 keeps an equal action. Otherwise +0x24 bit 1 can reinstall the actor before bit 0 selects its sprite bank or resident group.";
const MONO: &str = "With input at 0x801EEF60 the two loops average the five-bit channels of all 256 active colors in rows 506 and 495. They preserve STP, set 0x80145988 and start fade 13. No input leaves both rows alone.";

fn invalid() -> Error {
    Error::Invalid("invalid US game-over rectangle, reveal or party position".into())
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Region {
    pub at: [u16; 2],
    pub tile: Tile,
}

const SITES: [usize; 4] = [0x5e4, 0x648, 0x6a8, 0x810];

pub fn regions(data: &[u8]) -> Result<[Region; 4]> {
    let get = |at| half(data, at).map(|v| v as u16);
    let draw = |x, y, u, v, w, h, consumer| {
        let at = [get(x)?, get(y)?];
        let size = [get(w)?, get(h)?];
        if at[0].saturating_add(size[0]) > 320 || at[1].saturating_add(size[1]) > 240 {
            return Err(invalid());
        }
        let tile = Tile {
            page: 0x9d,
            clut: Some(0x7e80),
            uv: [u, v],
            size,
            consumer,
        }
        .bounded()?;
        Ok(Region { at, tile })
    };
    let texture = |at| u8::try_from(get(at)?).map_err(|_| invalid());
    Ok([
        draw(0x5f8, 0x5ec, 0, texture(0x600)?, 0x608, 0x610, 0x801ef180)?,
        draw(0x650, 0x5ec, texture(0x65c)?, 0, 0x664, 0x66c, 0x801ef180)?,
        draw(0x650, 0x6b8, texture(0x6c0)?, 0, 0x664, 0x6c8, 0x801ef180)?,
        draw(0x820, 0x828, 0, 0, 0x830, 0x838, 0x801ef3b4)?,
    ])
}

fn mask(data: &[u8]) -> Result<[(usize, u16); 6]> {
    let label = regions(data)?[3];
    let [x, y] = label.at;
    let [w, h] = label.tile.size;
    Ok([
        (0x2e0, x.checked_sub(32).ok_or_else(invalid)?),
        (0x340, x + w),
        (0x8ec, y),
        (0x8f4, w),
        (0x8fc, h),
        (0x998, y + h),
    ])
}

pub(crate) fn synchronize(r: &Resource, data: &mut [u8]) -> Result<()> {
    if r.sha256 == OVER {
        for (at, value) in mask(data)? {
            data.get_mut(at..at + 2)
                .ok_or_else(invalid)?
                .copy_from_slice(&value.to_le_bytes());
        }
    }
    Ok(())
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Reveal {
    pub black_tile: [u16; 4],
    pub subtractive_ramp: [u16; 4],
}

pub fn reveal(data: &[u8], step: u16) -> Result<Reveal> {
    let [(_, start), (_, limit), (_, y), (_, w), (_, h), ..] = mask(data)?;
    let x = start + step.min((limit - start).div_ceil(4)) * 4;
    Ok(Reveal {
        black_tile: [x + 32, y, w, h],
        subtractive_ramp: [x, y, 34, h],
    })
}

fn offset(count: u8, index: u8) -> Result<usize> {
    if index >= count || count > 3 {
        return Err(invalid());
    }
    Ok(0xa0c + 24 * usize::from(count - 1) + 8 * usize::from(index))
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Pose {
    pub at: [u16; 2],
    pub selector: u8,
    pub restart: bool,
}

pub fn pose(data: &[u8], count: u8, index: u8, facing: u8, current: u8) -> Result<Pose> {
    let p = offset(count, index)?;
    let at = [half(data, p)? as u16, half(data, p + 4)? as u16];
    if facing > 3 || at[0] >= 320 || at[1] >= 240 {
        return Err(invalid());
    }
    let selector = 28 + facing;
    Ok(Pose {
        at,
        selector,
        restart: selector != current,
    })
}

pub(crate) fn validate(r: &Resource, data: &[u8]) -> Result<()> {
    if r.sha256 == OVER {
        for (at, value) in mask(data)? {
            if half(data, at)? != usize::from(value) {
                return Err(invalid());
            }
        }
        for n in 1..=3 {
            for slot in 0..n {
                pose(data, n, slot, 0, 0)?;
            }
        }
    }
    Ok(())
}
pub(crate) fn configure(r: &mut Resource, data: &[u8]) -> Result<()> {
    for (i, pc) in [
        0x801eec40u32,
        0x801eec7c,
        0x801eeeb8,
        0x801eef10,
        0x801ef0a8,
    ]
    .iter()
    .enumerate()
    {
        if bytes(data, 0x9f8 + i * 4, 4)? != pc.to_le_bytes() {
            return Err(invalid());
        }
    }
    validate(r, data)?;
    r.decode = "game-over-display-verified".into();
    r.pack = "game-over-operands-verified".into();
    r.findings = vec![REQUEST.into(), DRAW.into(), POSE.into(), MONO.into()];
    for at in [0x5f8, 0x650] {
        r.graphics.choice(at, Field::ScreenX, 0..320)
    }
    r.graphics.choice(0x820, Field::ScreenX, 32..320);
    for at in [0x5ec, 0x6b8, 0x828] {
        r.graphics.choice(at, Field::ScreenY, 0..240)
    }
    for at in [0x65c, 0x6c0] {
        r.graphics.choice(at, Field::PanelU, 0..256)
    }
    r.graphics.choice(0x600, Field::PanelV, 0..256);
    for at in [0x608, 0x664, 0x830] {
        r.graphics.choice(at, Field::ScreenWidth, 1..=256)
    }
    for at in [0x610, 0x66c, 0x6c8, 0x838] {
        r.graphics.choice(at, Field::ScreenHeight, 1..=240)
    }
    for n in 1..=3 {
        for i in 0..n {
            let p = offset(n, i)?;
            r.graphics.choice(p, Field::ScreenX, 0..320);
            r.graphics.choice(p + 4, Field::ScreenY, 0..240);
        }
    }
    Ok(())
}

pub(crate) fn records(b: &mut Builder<'_>, data: &[u8]) -> Result<()> {
    for (index, (site, draw)) in SITES.into_iter().zip(regions(data)?).enumerate() {
        let t = draw.tile;
        region(
            b,
            "game-over-region",
            site,
            4,
            Binding::ScreenRegion {
                selector: index as u8,
                uv: t.uv,
                size: t.size,
                position: Some(draw.at.map(|v| v as i16)),
                page: t.page,
                cluts: vec![t.clut.ok_or_else(invalid)?],
                advance: None,
                consumer: t.consumer,
            },
        )?;
    }
    for count in 1..=3 {
        for slot in 0..count {
            let position = pose(data, count, slot, 0, 0)?.at;
            region(
                b,
                "game-over-pose",
                offset(count, slot)?,
                8,
                Binding::GameOverPose {
                    count,
                    slot,
                    position,
                    selectors: [28, 29, 30, 31],
                },
            )?;
        }
    }
    Ok(())
}

pub(crate) fn qualify(resources: &mut [Resource], records: &mut [Record]) -> Result<()> {
    let code = entry(resources, FILE, 0)?;
    let sheet = entry(resources, FILE, 1)?;
    let colors = entry(resources, FILE, 2)?;
    let consumer = resources[code].id.clone();
    let palette = resources[colors].id.clone();
    let slus = executable(resources)?;
    let mut pages = Pages::new(&[])?;
    install(&mut pages, resources, FILE)?;
    if [code, sheet, colors]
        .iter()
        .any(|&i| resources[i].transfer.as_ref().is_none_or(|t| t.slot != 2))
        || pages.page(0x9d) != Some(sheet)
        || pages.active(0x7e80, 256) != Some(colors)
    {
        return Err(invalid());
    }
    let surface = vec![
        Dependency::verified("texture-source", &resources[sheet].id, DRAW),
        Dependency::verified("palette", &palette, DRAW),
    ];
    let mut links = surface.clone();
    for file in ["BIN/BATTLE/BATTLE.EMI", "BIN/BATTLE/BATTLE2.EMI"] {
        let battle = entry(resources, file, 3)?;
        links.push(Dependency::verified(
            "archive-request",
            &resources[battle].id,
            REQUEST,
        ));
    }
    links.push(Dependency::verified("action-selector", &slus, POSE));
    for file in [
        "BIN/BATTLE/BATTLE.EMI",
        "BIN/BATTLE/BATTLE2.EMI",
        "BIN/BATTLE/BATL_RET.EMI",
    ] {
        let bank = entry(
            resources,
            file,
            if file.ends_with("RET.EMI") { 5 } else { 10 },
        )?;
        let r = &resources[bank];
        if r.load_argument != Some(0x800357e0) {
            return Err(invalid());
        }
        links.push(Dependency::verified("active-palette", &r.id, MONO));
    }
    let mut slots = std::collections::BTreeSet::new();
    let mut actions = std::collections::BTreeSet::new();
    for r in resources.iter() {
        if let Some(req) = &r.battle_request {
            for root in 0..req.roots.len() {
                for selector in 28..=31 {
                    actions.insert((r.id.as_str(), root, selector));
                }
            }
            if !slots.insert(req.slot) {
                return Err(invalid());
            }
            links.push(Dependency::verified("installed-party-bank", &r.id, POSE));
        }
    }
    for r in records.iter_mut() {
        if let Some(Binding::BattleSelection {
            root,
            selector: s @ 28..=31,
            ..
        }) = r.binding.as_deref()
        {
            if !actions.remove(&(r.parent.as_str(), *root, *s)) {
                return Err(invalid());
            }
            r.dependencies
                .push(Dependency::verified("game-over-consumer", &consumer, POSE));
        }
    }
    if slots.into_iter().ne(475..=595) || !actions.is_empty() {
        return Err(invalid());
    }
    let mut seen = [0; 2];
    for r in records.iter_mut().filter(|r| r.source == FILE) {
        let uses = match r.kind.as_str() {
            "game-over-region" => {
                seen[0] += 1;
                surface.clone()
            }
            "game-over-pose" => {
                seen[1] += 1;
                vec![Dependency::verified("installed-party", &consumer, POSE)]
            }
            _ => continue,
        };
        r.pack = "game-over-operands-verified".into();
        Dependency::resolve(&mut r.dependencies, uses, &r.id)?;
    }
    if seen != [4, 6] {
        return Err(invalid());
    }
    let image = &mut resources[sheet];
    Dependency::resolve(
        &mut image.dependencies,
        vec![
            Dependency::verified("texture-page", &consumer, DRAW),
            Dependency::verified("palette", &palette, DRAW),
        ],
        &image.id,
    )?;
    Dependency::resolve(
        &mut resources[colors].dependencies,
        vec![
            Dependency::verified("consumer-selection", &consumer, MONO),
            Dependency::verified("palette-stage", &slus, DRAW),
        ],
        &palette,
    )?;
    Dependency::resolve(&mut resources[code].dependencies, links, &consumer)
}
