use crate::{
    Error, Result,
    area::bytes,
    catalog::{Dependency, Resource},
    digest::sha256_hex,
    graphics::Field,
    interface::entry,
    palette::Stage,
    record::{Binding, Builder, CoordinateSpace, Record},
    residency::Load,
    scene::tag,
    vram::Pages,
};

const PORTRAITS: &str = "94bea994666c810281b744a8a85178e1d23c33e4d647145faf80bed79a49ba6a";
const BASE: u32 = 0x801d0c00;
const FIRST: &str = "BIN/ETC/FIRST.EMI";
const GAME: &str = "BIN/ETC/GAME.EMI";
const START: &str = "BIN/ETC/START.EMI";
const SISYOU: &str = "BIN/ETC/SISYOU.EMI";

fn invalid() -> Error {
    Error::Invalid("invalid US portrait selection or page and palette transfer".into())
}

struct Menu {
    source: &'static str,
    consumer: u32,
    request: &'static str,
}

const MENUS: &[Menu] = &[
    Menu {
        source: "BIN/ETC/BATE.EMI",
        consumer: 0x801d3518,
        request: "GAME#0 0x801987D8 slot 0x257. Ready restores rows 1,2 at 0x80198800/08.",
    },
    Menu {
        source: "BIN/ETC/SHISU.EMI",
        consumer: 0x801d44c0,
        request: "GAME#0 0x80198998 slot 0x265. Ready restores rows 1,2 at 0x801989C0/C8.",
    },
    Menu {
        source: "BIN/ETC/SHOP.EMI",
        consumer: 0x801d8fc0,
        request: "GAME#0 0x80198358 slot 0x266. Ready restores rows 1,2 at 0x80198388/90.",
    },
    Menu {
        source: "BIN/ETC/STATUS.EMI",
        consumer: 0x801dc4b8,
        request: "GAME#0 0x80197628 slot 0x269. Ready restores rows 1,2 at 0x80197650/58.",
    },
    Menu {
        source: SISYOU,
        consumer: 0x801d23a0,
        request: "GAME#0 0x801A7D3C slot 0x267. Ready restores only row 2 at 0x801A7D5C. Row 1 remains active from the previous stage.",
    },
    Menu {
        source: START,
        consumer: 0x801dc4b8,
        request: "GAME#1 0x801D102C callback to GAME#0 0x80196F78. 0x80197004 loads slot 0x268. Ready stages the block at 0x8019702C, including FIRST rows 1,2.",
    },
];

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Selection {
    Party {
        selector: u8,
        scenario: i8,
        flags: u16,
        disabled: bool,
    },
    Comparison {
        selector: u8,
        scenario: i8,
        available: bool,
    },
    Master {
        selector: u8,
        state: u8,
        flags: u16,
    },
    Save(u8),
    FixedZero,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Draw {
    pub selector: u8,
    pub uv: [u8; 2],
    pub size: [u8; 2],
    pub clut: u16,
    pub page: u16,
    pub rgb: [u8; 3],
}

impl Selection {
    fn resolve(self, menu: &Menu) -> Result<Option<(u8, u8)>> {
        let substitute = |selector, scenario| {
            if selector == 4 && scenario >= 8 {
                11
            } else {
                selector
            }
        };
        let pair = match self {
            Self::Master {
                selector,
                state,
                flags,
            } if menu.source == SISYOU => (
                if selector == 4 && !matches!(state & 127, 5 | 12) {
                    11
                } else {
                    selector
                },
                ((flags >> 6) & 2) as u8,
            ),
            _ if menu.source == SISYOU => return Err(invalid()),
            Self::Save(255) => return Ok(None),
            Self::Save(id) => (id, 0),
            Self::FixedZero if menu.consumer == 0x801dc4b8 => (0, 0),
            Self::Party {
                selector,
                scenario,
                flags,
                disabled,
            } => (
                substitute(selector, scenario),
                if disabled {
                    1
                } else {
                    ((flags >> 6) & 2) as u8
                },
            ),
            Self::Comparison {
                selector,
                scenario,
                available,
            } => (substitute(selector, scenario), u8::from(!available)),
            _ => return Err(invalid()),
        };
        if pair.0 >= 12 {
            return Err(invalid());
        }
        Ok(Some(pair))
    }
}

pub fn stage(source: &str, palette: &mut Stage) -> Result<()> {
    let menu = MENUS
        .iter()
        .find(|m| m.source == source)
        .ok_or_else(invalid)?;
    if menu.source == START {
        palette.stage_all();
        palette.request_upload();
        return Ok(());
    }
    if menu.source != SISYOU {
        palette.restore_row(1)?;
    }
    palette.restore_row(2)
}

pub fn draw(source: &str, code: &[u8], selection: Selection) -> Result<Option<Draw>> {
    let menu = MENUS
        .iter()
        .find(|m| m.source == source)
        .ok_or_else(invalid)?;
    let Some((selector, mode)) = selection.resolve(menu)? else {
        return Ok(None);
    };
    let at = table(code, (menu.consumer - BASE) as usize, menu.source == SISYOU)?;
    Ok(Some(decode(code, at, selector, mode)?))
}

fn decode(code: &[u8], at: usize, selector: u8, mode: u8) -> Result<Draw> {
    let [u, v, x, y] = bytes(code, at + 4 * usize::from(selector), 4)?
        .try_into()
        .unwrap();
    if u > 216 || v > 208 || !matches!(y, 1 | 2) {
        return Err(invalid());
    }
    Ok(Draw {
        selector,
        uv: [u, v],
        size: [40, 48],
        page: 0x1e,
        clut: ((480 + u16::from(y)) << 6) | u16::from(x >> 4),
        rgb: match mode {
            0 => [128; 3],
            1 => [48; 3],
            _ => [64, 64, 128],
        },
    })
}

fn table(source: &[u8], consumer: usize, master: bool) -> Result<usize> {
    let (address_register, location) = if master {
        if sha256_hex(bytes(source, consumer, 0x180)?)
            != "99f1e775b3114eccd426c37d645e95823b9dc7e8c07eb26d53eb23100e8aadf8"
        {
            return Err(invalid());
        }
        (0x801d0000, consumer + 0x68)
    } else {
        let mut code = bytes(source, consumer, 0x14c)?.to_vec();
        let base = u32::from(u16::from_le_bytes([code[0x24], code[0x25]])) << 16;
        for i in [0x24, 0x28, 0xa4, 0xc0] {
            code[i..i + 4].fill(0);
        }
        if sha256_hex(&code) != "f1f0809a53b93205273b42b833844854d626252d46805321bb8461bd401cbe1e" {
            return Err(invalid());
        }
        (base, consumer + 0x28)
    };
    let lo = i16::from_le_bytes([source[location], source[location + 1]]);
    let addr = address_register.wrapping_add_signed(i32::from(lo));
    let offset = addr.checked_sub(0x801d0c00).ok_or_else(invalid)? as usize;
    bytes(source, offset, 48)?;
    Ok(offset)
}

fn callers(source: &[u8], consumer: u32) -> Vec<u32> {
    let jal = (0x0c000000 | ((consumer >> 2) & 0x03ffffff)).to_le_bytes();
    source
        .as_chunks::<4>()
        .0
        .iter()
        .enumerate()
        .filter_map(|(i, v)| (*v == jal).then_some(0x801d0c00 + 4 * i as u32))
        .collect()
}

pub(crate) fn records(parent: &mut Resource, source: &[u8]) -> Result<Vec<Record>> {
    let Some(menu) = MENUS.iter().find(|m| m.source == parent.source) else {
        return Ok(Vec::new());
    };
    let master = menu.source == SISYOU;
    let consumer = menu.consumer;
    let offset = table(source, (consumer - BASE) as usize, master)?;
    let calls = callers(source, consumer);
    let wrapped_calls = if master {
        Vec::new()
    } else {
        callers(source, consumer + 0x14c)
    };
    if sha256_hex(bytes(source, offset, 48)?) != PORTRAITS
        || (master && calls != [0x801d1824])
        || (!master && (!calls.contains(&(consumer + 0x188)) || wrapped_calls.len() < 2))
    {
        return Err(invalid());
    }
    for pos in (offset..offset + 48).step_by(4) {
        parent.graphics.choice(pos, Field::PortraitU, 0..=216);
        parent.graphics.choice(pos + 1, Field::PortraitV, 0..=208);
        parent
            .graphics
            .choice(pos + 2, Field::PortraitPalette, 0..=15);
        parent.graphics.choice(pos + 3, Field::PortraitRow, 1..=2);
    }
    for role in ["portrait", "interface"] {
        tag(&mut parent.categories, role);
    }
    parent.kind = "interface-logic".into();
    parent.storage = "interface-code-and-tables".into();
    parent.decode = "portrait-selection-verified".into();
    parent.pack = "portrait-selection-verified".into();
    parent.findings = vec!["Twelve four-byte entries. Preserve the low nibble of the palette byte and the fixed sprite size.".into()];
    parent.evidence.push(format!(
        "0x{consumer:08X}:forty-by-forty-eight-portrait-rectangle"
    ));
    let mut b = Builder::new(parent, source, CoordinateSpace::EntryPayload);
    for selector in 0u8..12 {
        let pos = offset + 4 * usize::from(selector);
        let d = decode(source, offset, selector, 0)?;
        let id = b.add(
            "portrait-selection",
            pos,
            4,
            format!("0x{consumer:08X}/portrait-{selector}"),
        )?;
        let r = b.record_mut(&id);
        r.evidence_status = "conditional".into();
        r.categories = vec!["interface".into(), "portrait".into()];
        if master && matches!(selector, 4 | 11) {
            r.evidence.push(
                "0x801D23BC:selector-4-changes-to-11-unless-0x80145024-low-seven-bits-are-5-or-12"
                    .into(),
            );
        }
        if selector == 0 && calls.contains(&0x801e63e0) {
            r.evidence
                .push("0x801E63DC,0x801E63E0:constant-selector-zero".into());
        }
        r.binding = Some(Box::new(Binding::Portrait {
            selector,
            uv: d.uv,
            size: d.size,
            page: d.page,
            clut: d.clut,
            consumer,
            calls: calls.clone(),
            wrapped_calls: wrapped_calls.clone(),
        }));
    }
    Ok(b.finish())
}

const REQUEST: &str = "SLUS 0x80161FDC requests the archive. Only a ready poll (0x80162D00 returns 3) reaches the menu. Skipped or incomplete transfers do not select its sprites.";
const STAGE: &str = "SLUS 0x8014E284 copies the block. 0x8014E3A0 restores individual rows and signals 0x80145988 for 0x8014E22C.";
const PAGE: &str = "The completed archive supplies all 64 by 256 words of retail page 0x1e. The layer-1 SPRT uses an unmasked 40 by 48 rectangle.";
const COLOR: &str = "Row 480 + byte 3. The upper nibble of byte 2 selects one of sixteen CLUTs. Zero mode is neutral, one uses RGB 48, other modes use (64,64,128).";
const PREVIOUS: &str = "SISYOU leaves active row 481 unchanged. Only the last bank actually staged before the call supplies these colors. Loading #3 alone changes base RAM.";
const PARTY: &str = "Character +5 (stride 0xA4) through the wrapper substitutes 11 for 4 at signed 0x80146870 >= 8. Disabled or ineligible uses mode 1. Enabled party uses (flags >> 6) & 2. Save slots +5..7 bypass substitution in mode 0 and skip 0xFF.";
const MASTER: &str = "0x801D1824 reads character +5, (flags >> 6) & 2. Selector 4 becomes 11 except when (0x80145024 & 127) is 5 or 12.";

fn install(resources: &[Resource], pages: &mut Pages, source: &str) -> Result<()> {
    for (i, r) in resources
        .iter()
        .enumerate()
        .filter(|(_, r)| r.source == source)
    {
        pages.install(i, r, Load::Completed)?;
    }
    Ok(())
}

fn link(resources: &mut [Resource], index: usize, edges: Vec<Dependency>) -> Result<()> {
    let r = &mut resources[index];
    Dependency::resolve(&mut r.dependencies, edges, &r.id)
}

pub(crate) fn qualify(resources: &mut [Resource], records: &mut [Record]) -> Result<()> {
    let slus = crate::interface::executable(resources)?;
    let game = resources[entry(resources, GAME, 0)?].id.clone();
    let first = entry(resources, FIRST, 4)?;
    let title = entry(resources, FIRST, 12)?;
    let low = entry(resources, FIRST, 9)?;
    let high = entry(resources, FIRST, 10)?;
    let mut boot = Pages::new(&[])?;
    install(resources, &mut boot, FIRST)?;
    boot.stage(0x7840, 256)?;
    boot.stage(0x7880, 256)?;
    if boot.page(0x1e) != Some(title)
        || boot.active(0x7840, 256) != Some(low)
        || boot.active(0x7880, 256) != Some(high)
    {
        return Err(invalid());
    }
    let replaced = "SLUS 0x8014EAB4 requests FIRST (slot 0x261). #12 overwrites all of #4 before ready. #9 and #10 survive staging at 0x8014EC20, but no portrait reads #4.";
    let initial = vec![
        Dependency::verified("texture-page", &resources[title].id, replaced),
        Dependency::verified("palette", &resources[low].id, replaced),
        Dependency::verified("palette", &resources[high].id, replaced),
        Dependency::verified("archive-request", &slus, replaced),
    ];
    link(resources, first, initial)?;
    let previous: Vec<usize> = resources
        .iter()
        .enumerate()
        .filter(|(_, r)| {
            r.palette_upload
                .as_ref()
                .is_some_and(|p| p.vram_y == 481 && p.vram_x_words == 0 && p.word_count == 256)
        })
        .map(|(i, _)| i)
        .collect();
    for menu in MENUS {
        let start = menu.source == START;
        let master = menu.source == SISYOU;
        let mut pages = boot.clone();
        if start {
            install(resources, &mut pages, "BIN/ETC/DEMO.EMI")?;
        }
        install(resources, &mut pages, menu.source)?;
        let code = entry(resources, menu.source, if start { 8 } else { 0 })?;
        let texture = entry(resources, menu.source, if start { 3 } else { 1 })?;
        let one = if start {
            low
        } else {
            entry(resources, menu.source, 3)?
        };
        let two = if start {
            high
        } else {
            entry(resources, menu.source, 4)?
        };
        if !master {
            pages.stage(0x7840, 256)?;
        }
        pages.stage(0x7880, 256)?;
        if pages.page(0x1e) != Some(texture)
            || pages.palette(0x7840, 256) != Some(one)
            || pages.active(0x7840, 256) != Some(if master { low } else { one })
            || pages.active(0x7880, 256) != Some(two)
        {
            return Err(invalid());
        }
        let consumer = resources[code].id.clone();
        let sheet = resources[texture].id.clone();
        let mut reads = vec![
            Dependency::verified("texture-page", &consumer, PAGE),
            Dependency::verified("archive-request", &game, menu.request),
            Dependency::verified("palette", &resources[two].id, COLOR),
        ];
        let colors = |i: usize| if master && i == one { PREVIOUS } else { COLOR };
        let active: &[usize] = if master {
            &previous
        } else {
            std::slice::from_ref(&one)
        };
        for &bank in active {
            reads.push(Dependency::verified(
                "palette",
                &resources[bank].id,
                colors(one),
            ));
        }
        link(resources, texture, reads)?;
        for bank in [one, two] {
            let mut links = vec![
                Dependency::verified("consumer-selection", &consumer, colors(bank)),
                Dependency::verified(
                    "archive-request",
                    if start { &slus } else { &game },
                    if start { replaced } else { menu.request },
                ),
                Dependency::verified(
                    "palette-stage",
                    &slus,
                    if master && bank == one {
                        PREVIOUS
                    } else {
                        STAGE
                    },
                ),
            ];
            if start {
                links.push(Dependency::verified("palette-stage", &game, menu.request));
            }
            link(resources, bank, links)?;
        }
        let mut sources = vec![
            Dependency::verified("archive-request", &game, menu.request),
            Dependency::verified("transfer", &slus, REQUEST),
        ];
        if start {
            sources.push(Dependency::verified(
                "archive-request",
                &resources[entry(resources, GAME, 1)?].id,
                menu.request,
            ));
        }
        link(resources, code, sources)?;
        let mut seen = [false; 12];
        for r in records
            .iter_mut()
            .filter(|r| r.parent == consumer && r.kind == "portrait-selection")
        {
            let Some(Binding::Portrait {
                selector,
                clut,
                consumer: pc,
                ..
            }) = r.binding.as_deref()
            else {
                return Err(invalid());
            };
            if *pc != menu.consumer
                || std::mem::replace(
                    seen.get_mut(usize::from(*selector)).ok_or_else(invalid)?,
                    true,
                )
            {
                return Err(invalid());
            }
            let mut links = vec![
                Dependency::verified("texture-source", &sheet, PAGE),
                Dependency::verified(
                    "portrait-state",
                    &consumer,
                    if master { MASTER } else { PARTY },
                ),
            ];
            let banks = match *clut >> 6 {
                481 => active,
                482 => std::slice::from_ref(&two),
                _ => return Err(invalid()),
            };
            for &i in banks {
                let bank = &mut resources[i];
                tag(&mut bank.categories, "portrait");
                links.push(Dependency::verified(
                    "palette",
                    &bank.id,
                    if master && *clut >> 6 == 481 {
                        PREVIOUS
                    } else {
                        COLOR
                    },
                ));
                if !bank.uses.contains(&r.id) {
                    bank.uses.push(r.id.clone());
                }
            }
            Dependency::resolve(&mut r.dependencies, links, &r.id)?;
        }
        if !seen.iter().all(|s| *s) {
            return Err(invalid());
        }
    }
    Ok(())
}
