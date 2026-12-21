use crate::{
    Error, Result,
    area::bytes,
    battle_resident::COMMON,
    catalog::{Dependency, Resource},
    graphics::Field,
    interface::entry,
    record::{Binding, Builder, CoordinateSpace, Record},
    residency::Load,
    scene::tag,
    sources::RELEASE,
    vram::Pages,
};
use std::collections::BTreeMap;

const FIRST: &str = "BIN/ETC/FIRST.EMI";
const PALETTES: usize = 0x80149c78 - 0x80096000;
const TILES: usize = 0x801d0c64 - 0x801d0c00;
const POSITIONS: usize = 0x801eae94 - 0x801d0c00;
const ORDER: usize = 0x801ec354 - 0x801d0c00;
const START: &str = "BIN/ETC/START.EMI";
const STATUS: &str = "BIN/ETC/STATUS.EMI";
const MENU_CALLERS: [(&str, usize, usize); 5] = [
    ("BIN/ETC/BATE.EMI", 0, 1),
    ("BIN/ETC/SHISU.EMI", 0, 1),
    ("BIN/ETC/SHOP.EMI", 0, 1),
    (START, 8, 3),
    (STATUS, 0, 1),
];

fn invalid() -> Error {
    Error::Invalid("invalid command icon, slot or active page".into())
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Icon {
    pub selector: u8,
    pub page: u16,
    pub clut: u16,
    pub uv: [u8; 2],
    pub uv_end: [u8; 2],
    pub size: u8,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Draw {
    pub icon: Icon,
    pub position: [i16; 2],
    pub side: u8,
    pub shade: u8,
}

fn palette(source: &[u8], pos: usize) -> Result<u16> {
    let bank = source.get(pos).ok_or_else(invalid)? & 0x3f;
    if bank >= 16 {
        return Err(invalid());
    }
    Ok(0x7800 | u16::from(bank))
}

pub fn resident(file: &[u8], selector: u8) -> Result<Icon> {
    let (page, u, v, span) = match selector {
        0..=11 => (0x0f, 56 + selector * 16, 232, 16),
        12..=19 => (0x1e, 120 + (selector - 12) * 16, 208, 16),
        20 => (0x1e, 168, 240, 15),
        _ => return Err(invalid()),
    };
    Ok(Icon {
        selector,
        page,
        clut: palette(file, PALETTES + usize::from(selector))?,
        uv: [u, v],
        uv_end: [u + span, v + span],
        size: 16,
    })
}

pub fn tile(battle: &[u8], selector: u8) -> Result<Icon> {
    if selector >= 7 {
        return Err(invalid());
    }
    let u = selector * 24;
    Ok(Icon {
        selector,
        page: 0x14,
        clut: palette(battle, TILES + usize::from(selector))?,
        uv: [u, 224],
        uv_end: [u + 24, 248],
        size: 24,
    })
}

fn placed(icon: Icon, anchor: [i16; 2], offset: [u8; 2], ticks: u8, shade: u8) -> Draw {
    let mut position = anchor;
    for (p, delta) in position.iter_mut().zip(offset) {
        *p = p
            .wrapping_add(i16::from(delta))
            .wrapping_sub(i16::from(ticks >> 1));
    }
    Draw {
        icon,
        position,
        side: 16u8.wrapping_add(ticks),
        shade,
    }
}

pub fn countdown(
    file: &[u8],
    battle: &[u8],
    anchor: [i16; 2],
    selected: u8,
    ticks: [u8; 7],
    flags: u32,
) -> Result<Vec<Draw>> {
    if selected >= 7 {
        return Err(invalid());
    }
    let mut draws = Vec::new();
    for (n, extra) in (0..5)
        .filter(|&i| i != selected)
        .chain([selected])
        .map(|n| (n, false))
        .chain([(5, true), (6, true)])
    {
        let count = ticks[usize::from(n)];
        if extra && count == 0 {
            continue;
        }
        let icon = if (extra || n == selected) && count != 0 {
            tile(battle, n)?
        } else {
            resident(file, n)?
        };
        let offset = bytes(battle, POSITIONS + 2 * usize::from(n), 2)?
            .try_into()
            .unwrap();
        let shade = if (n == 2 || n == 3) && flags & 2 != 0 {
            64
        } else {
            128
        };
        draws.push(placed(icon, anchor, offset, count, shade));
    }
    Ok(draws)
}

pub fn menu(
    file: &[u8],
    code: &[u8],
    anchor: [i16; 2],
    selected: u8,
    phase: u8,
    enabled: bool,
) -> Result<Vec<Draw>> {
    if selected >= 7 || phase > 3 {
        return Err(invalid());
    }
    let order = bytes(code, ORDER, 7)?;
    (0..7)
        .filter(|&i| i != selected)
        .chain([selected])
        .map(|n| {
            let icon = resident(file, order[usize::from(n)])?;
            Ok(placed(
                icon,
                anchor,
                [n * 16, 0],
                if n == selected { phase * 2 } else { 0 },
                if n == 6 && !enabled { 64 } else { 128 },
            ))
        })
        .collect()
}

pub(crate) fn records(parent: &mut Resource, data: &[u8]) -> Result<Vec<Record>> {
    let resident_icons = parent.source == RELEASE;
    let battle = parent.sha256 == COMMON;
    let slots = matches!(parent.source.as_str(), START | STATUS)
        && parent.load_argument == Some(0x801d0c00);
    if !resident_icons && !battle && !slots {
        return Ok(Vec::new());
    }
    tag(&mut parent.categories, "interface");
    let (base, count, kind, space) = if resident_icons {
        (PALETTES, 21, "command-icon", CoordinateSpace::File)
    } else {
        (
            TILES,
            if battle { 7 } else { 0 },
            "countdown-icon",
            CoordinateSpace::EntryPayload,
        )
    };
    for i in 0..count {
        parent
            .graphics
            .choice(base + usize::from(i), Field::IconPalette, 0..=15);
    }
    for i in 0..7 {
        if battle {
            parent
                .graphics
                .choice(POSITIONS + 2 * i, Field::MenuX, 0..=255);
            parent
                .graphics
                .choice(POSITIONS + 2 * i + 1, Field::MenuY, 0..=255);
        } else if slots {
            parent
                .graphics
                .choice(ORDER + i, Field::CommandIcon, 0..=20);
        }
    }
    let mut b = Builder::new(parent, data, space);
    for i in 0..count {
        let icon = if battle {
            tile(data, i)?
        } else {
            resident(data, i)?
        };
        let id = b.add(
            kind,
            base + usize::from(i),
            1,
            format!("{kind}/selector-{i}"),
        )?;
        let r = b.record_mut(&id);
        r.categories = vec!["interface".into()];
        r.binding = Some(Box::new(Binding::CommandIcon {
            selector: i,
            uv: icon.uv,
            size: icon.size,
            page: icon.page,
            clut: icon.clut,
        }));
    }
    if slots || battle {
        for slot in 0..7u8 {
            let i = usize::from(slot);
            let (kind, pos, size, selector, position) = if battle {
                let pos = POSITIONS + 2 * i;
                (
                    "countdown-slot",
                    pos,
                    2,
                    slot,
                    Some(bytes(data, pos, 2)?.try_into().unwrap()),
                )
            } else {
                (
                    "command-slot",
                    ORDER + i,
                    1,
                    bytes(data, ORDER + i, 1)?[0],
                    None,
                )
            };
            if selector > 20 {
                return Err(invalid());
            }
            let id = b.add(kind, pos, size, format!("{kind}/slot-{slot}"))?;
            let r = b.record_mut(&id);
            r.categories = vec!["interface".into()];
            r.binding = Some(Box::new(Binding::CommandSlot {
                slot,
                selector,
                position,
            }));
        }
    }
    Ok(b.finish())
}

const COLOR: &str = "0x80164788 and 0x801D7D10 use the low six bits as a CLUT column at row 480. FIRST#8 supplies columns 0..15. Preserve the high two bits.";
const LARGE: &str = "0x801D7C28 submits the selected growing tile when its count is nonzero. 0x801D7C88/7CE0 also submit 5 and 6 for nonzero counts. Only FIRST#6 chunks 0 and 1 reach (256,480).";
const SMALL: &str = "0x801D2448 draws 0..6. 0x801D7B10 draws unselected 0..4. 0x801D7BD8 draws the selection at zero. 0x801E92FC shrinks 0..4. Flag 2 dims 2 and 3 in the countdown.";
const ORDERED: &str = "0x801E940C draws the six unselected slots then 0x801E94A0 expands the selection by twice phase 0..3. A disabled slot 6 draws at half brightness.";
const LOADED: &str = "Only after a completed menu load. Selectors 0..11 retain the upper page from FIRST. Selectors 12..20 use this menu's page 0x1e. 20 ends at (183,255).";

fn menu_pages(resources: &[Resource], boot: &Pages, colors: usize) -> Result<Vec<(usize, usize)>> {
    let mut menus = Vec::new();
    for (source, code, page) in MENU_CALLERS {
        let mut active = boot.clone();
        let sheet = entry(resources, source, page)?;
        for (i, r) in resources
            .iter()
            .enumerate()
            .filter(|(_, r)| r.source == source)
        {
            active.install(i, r, Load::Completed)?;
        }
        if active.page(0x1e) != Some(sheet)
            || active.page(15) != boot.page(15)
            || active.active(0x7800, 256) != Some(colors)
        {
            return Err(invalid());
        }
        menus.push((entry(resources, source, code)?, sheet));
    }
    Ok(menus)
}

pub(crate) fn qualify(resources: &mut [Resource], records: &mut [Record]) -> Result<()> {
    let upper = entry(resources, FIRST, 3)?;
    let large = entry(resources, FIRST, 6)?;
    let colors = entry(resources, FIRST, 8)?;
    let mut boot = Pages::new(&[])?;
    for (i, r) in resources
        .iter()
        .enumerate()
        .filter(|(_, r)| r.source == FIRST)
    {
        boot.install(i, r, Load::Completed)?;
    }
    boot.stage(0x7800, 256)?;
    if boot.page(15) != Some(upper)
        || boot.rectangle([256, 480], [64, 32]) != Some(large)
        || boot.active(0x7800, 256) != Some(colors)
    {
        return Err(invalid());
    }
    let menus = menu_pages(resources, &boot, colors)?;
    let mut small = BTreeMap::new();
    let mut tiles = BTreeMap::new();
    let mut reverse = vec![Dependency::verified(
        "palette",
        &resources[colors].id,
        COLOR,
    )];
    for r in &mut *records {
        let Some(Binding::CommandIcon {
            selector,
            page,
            clut,
            ..
        }) = r.binding.as_deref()
        else {
            continue;
        };
        if boot.active(*clut, 16) != Some(colors) {
            return Err(invalid());
        }
        let mut links = vec![Dependency::verified(
            "palette",
            &resources[colors].id,
            COLOR,
        )];
        resources[colors].uses.push(r.id.clone());
        let mut source = |i: usize, why: &str| {
            resources[i].uses.push(r.id.clone());
            links.push(Dependency::verified(
                "texture-source",
                &resources[i].id,
                why,
            ));
        };
        if r.kind == "countdown-icon" {
            if *page != 0x14
                || tiles
                    .insert((r.parent.clone(), *selector), r.id.clone())
                    .is_some()
            {
                return Err(invalid());
            }
            source(large, LARGE);
            reverse.push(Dependency::verified("texture-page", &r.id, LARGE));
            links.push(Dependency::verified("draw-selection", &r.parent, LARGE));
        } else {
            if small.insert(*selector, r.id.clone()).is_some() {
                return Err(invalid());
            }
            if *page == 15 {
                source(upper, LOADED);
            } else if *page == 0x1e {
                for (&(_, sheet), (name, ..)) in menus.iter().zip(MENU_CALLERS) {
                    if *selector == 20 || matches!(name, START | STATUS) {
                        source(sheet, LOADED);
                    }
                }
            } else {
                return Err(invalid());
            }
            for &(code, _) in &menus {
                if matches!(selector, 0 | 20)
                    || matches!(resources[code].source.as_str(), START | STATUS)
                {
                    links.push(Dependency::verified(
                        "menu-call",
                        &resources[code].id,
                        LOADED,
                    ));
                }
            }
            if *selector <= 6 {
                for caller in resources.iter().filter(|r| r.sha256 == COMMON) {
                    links.push(Dependency::verified("battle-call", &caller.id, SMALL));
                }
            }
        }
        Dependency::resolve(&mut r.dependencies, links, &r.id)?;
        r.evidence_status = "consumer-qualified".into();
    }
    if small.len() != 21 || tiles.len() != 42 * 7 {
        return Err(invalid());
    }
    let mut slots = 0;
    for r in records {
        let Some(Binding::CommandSlot {
            slot,
            selector,
            position,
        }) = r.binding.as_deref()
        else {
            continue;
        };
        let resident = small.get(selector).ok_or_else(invalid)?;
        let mut links = Vec::new();
        if position.is_some() {
            let tile = tiles
                .remove(&(r.parent.clone(), *slot))
                .ok_or_else(invalid)?;
            links.push(Dependency::verified("ordinary", resident, SMALL));
            links.push(Dependency::verified("growing", &tile, LARGE));
        } else {
            slots += 1;
            for (n, id) in &small {
                links.push(Dependency::verified(
                    if n == selector {
                        "selected-icon"
                    } else {
                        "editable-icon"
                    },
                    id,
                    ORDERED,
                ));
            }
        }
        Dependency::resolve(&mut r.dependencies, links, &r.id)?;
        r.evidence_status = "consumer-qualified".into();
    }
    if slots != 14 || !tiles.is_empty() {
        return Err(invalid());
    }
    let r = &mut resources[large];
    r.findings = vec![LARGE.into()];
    Dependency::resolve(&mut r.dependencies, reverse, &r.id)
}
