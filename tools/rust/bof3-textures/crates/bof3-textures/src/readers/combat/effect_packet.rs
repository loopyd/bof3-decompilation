use crate::{
    Error, Result,
    catalog::Resource,
    catalog::record::PrimitiveSource,
    readers::combat::{effects, graphics::Field},
};

const WHEEL: usize = 0x801f0ad4 - 0x801eec00;
const SECOND: usize = 0x801ef5c8 - 0x801eec00;
const WHEEL_X: [u8; 4] = [32, 16, 96, 80];

fn invalid() -> Error {
    Error::Invalid("invalid effect page, palette selector or packet".into())
}

pub(crate) fn inspect(r: &mut Resource, b: &[u8]) -> Result<()> {
    if r.load_argument != Some(0x801eec00) {
        return Ok(());
    }
    match effects::spell(&r.source) {
        Some(n @ (64 | 109)) => return crate::readers::exploration::generated::inspect(r, b, n),
        Some(n @ (60 | 80 | 112)) => {
            for table in glyph_tables(n) {
                for i in 0..table.count {
                    let pos = table.offset(i);
                    table.uv(b, i)?;
                    r.graphics.choice(pos, Field::TileU, (0..=240).step_by(12));
                    r.graphics
                        .choice(pos + 2, Field::TileV, (0..=240).step_by(12));
                }
            }
            r.pack = "effect-glyph-table-verified".into();
            return Ok(());
        }
        Some(3) => {
            if b.get(WHEEL..WHEEL + 4) != Some(&WHEEL_X) {
                return Err(invalid());
            }
            for i in 0..4 {
                r.graphics
                    .choice(WHEEL + i, Field::EffectPaletteX, WHEEL_X.map(u16::from));
            }
        }
        Some(223) => {
            if b.get(SECOND..SECOND + 4) != Some(&0x24020010u32.to_le_bytes()) {
                return Err(invalid());
            }
            r.graphics.choice(SECOND, Field::EffectPaletteX, [0, 16]);
        }
        _ => return Ok(()),
    }
    r.pack = "effect-palette-selectors-verified".into();
    Ok(())
}

struct GlyphTable {
    start: usize,
    count: u8,
    site: u32,
    page: u16,
    rule: &'static str,
}

impl GlyphTable {
    fn offset(&self, i: u8) -> usize {
        self.start - 0x801eec00 + 4 * usize::from(i)
    }

    fn uv(&self, code: &[u8], i: u8) -> Result<[u8; 2]> {
        let &[u, 0, v, 0] = crate::readers::exploration::area::bytes(code, self.offset(i), 4)?
        else {
            return Err(invalid());
        };
        if [u, v].iter().any(|&x| x > 240 || x % 12 != 0) {
            return Err(invalid());
        }
        Ok([u, v])
    }
}

fn glyph_tables(n: u8) -> &'static [GlyphTable] {
    match n {
        60 => &[GlyphTable {
            start: 0x801f0b98,
            count: 6,
            site: 0x801efd54,
            page: 0x3f,
            rule: "0x801EFCE8 walks X/Y halfwords up to 0x801F0BB0. No direct call or table pointer to this routine in MAGIC060. The table is editable without asserting a draw.",
        }],
        80 | 112 => &[
            GlyphTable {
                start: 0x801ef124,
                count: 6,
                site: 0x801eedbc,
                page: 0x3f,
                rule: "When the handler runs, 0x801EECA4 stores random & 63. Zero calls 0x801EED94 for six lower-page glyphs. A nonzero result omits this row.",
            },
            GlyphTable {
                start: 0x801ef13c,
                count: 7,
                site: 0x801eef84,
                page: 0x2f,
                rule: "0x801EED14 calls 0x801EEF5C for seven upper-page glyphs only when work byte +11 is nonzero. MAGIC112 shares these bytes without a direct command-table request.",
            },
        ],
        _ => &[],
    }
}

pub(crate) fn glyphs(
    b: &mut crate::catalog::record::Builder<'_>,
    code: &[u8],
    spell: u8,
) -> Result<()> {
    for table in glyph_tables(spell) {
        let packet = b.id("effect-primitive", (table.site - 0x801eec00) as usize);
        for selector in 0..table.count {
            let offset = table.offset(selector);
            let uv = table.uv(code, selector)?;
            let key = b.add(
                "effect-glyph",
                offset,
                4,
                format!("0x{:08X}/slot-{selector}", table.site),
            )?;
            let r = b.record_mut(&key);
            r.categories = vec!["font".into(), "textured-effect".into()];
            r.binding = Some(Box::new(crate::catalog::record::Binding::EffectGlyph {
                site: table.site,
                selector,
                uv,
                page: table.page,
            }));
            r.dependencies.push(crate::catalog::Dependency::verified(
                "packet", &packet, table.rule,
            ));
        }
    }
    Ok(())
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Indexed {
    pub origin: [usize; 2],
    pub extent: [usize; 2],
    pub bits: u8,
    pub clut: u16,
}

pub fn indexed(n: u8, site: u32, s: &PrimitiveSource, selected: Option<u8>) -> Result<Indexed> {
    let (position, bits, row, x) = match s {
        PrimitiveSource::SpellPage {
            position,
            bits,
            palette_row,
            palette_x,
            ..
        } => (*position, *bits, *palette_row, *palette_x),
        PrimitiveSource::Resident {
            position,
            bits,
            palette_row,
        } => (
            *position,
            *bits,
            *palette_row,
            if n == 3 && site == 0x801f0474 {
                None
            } else {
                Some(0)
            },
        ),
        _ => return Err(invalid()),
    };
    let x = match (x, selected, n) {
        (Some(x), None, _) => x,
        (None, Some(x), 3) if WHEEL_X.contains(&x) => u16::from(x),
        (None, Some(x @ (0 | 16)), 223) => u16::from(x),
        _ => return Err(invalid()),
    };
    let (v, height) = match (n, site) {
        (53 | 110 | 220..=222 | 226 | 227, _) => (128, 33),
        (66, 0x801ef25c) => (112, 129),
        (66, 0x801efd44) => (0, 33),
        (67, _) => (63, 193),
        (114, _) => (64, 192),
        (126 | 159, _) => (0, 224),
        (131 | 218, _) => (0, 192),
        (223, _) => (8, 129),
        _ => (0, 256),
    };
    let clut = (row << 6) | (x >> 4);
    if crate::codecs::palette::Clut::from_address(clut, bits)?.origin
        != [usize::from(x), usize::from(row)]
    {
        return Err(invalid());
    }
    Ok(Indexed {
        origin: [usize::from(position[0]), usize::from(position[1]) + v],
        extent: [16 * usize::from(bits), height],
        bits,
        clut,
    })
}

pub fn feature_kind(site: u32) -> Result<u8> {
    match site {
        0x801f001c => Ok(0),
        0x801f0634 => Ok(0x22),
        0x801f08e8 => Ok(0x27),
        _ => Err(invalid()),
    }
}

const BADGES: usize = 0x800b6c04 - 0x80096800;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Badge {
    pub uv: [u8; 2],
    pub extent: [u8; 2],
    pub page: u16,
    pub clut: u16,
}

pub fn badge(logic: &[u8], index: u8, tick: u8) -> Result<Option<Badge>> {
    if index >= 9 {
        return Err(invalid());
    }
    let [u, 0, v, 0] =
        crate::readers::exploration::area::bytes(logic, BADGES + 4 * usize::from(index), 4)?
    else {
        return Err(invalid());
    };
    if !matches!((*u, *v), (0 | 64, 0 | 8 | 16 | 24) | (128, 0)) {
        return Err(invalid());
    }
    Ok((1..28).contains(&tick).then_some(Badge {
        uv: [*u, *v],
        extent: [48, tick.min(8)],
        page: 0x1e,
        clut: 0x7e81,
    }))
}

pub(crate) fn badges(parent: &mut Resource, bytes: &[u8]) -> Result<()> {
    if parent.kind != "battle-logic" {
        return Ok(());
    }
    for i in 0..9 {
        badge(bytes, i, 1)?;
        let at = BADGES + usize::from(i) * 4;
        parent.graphics.choice(at, Field::BadgeU, [0, 64, 128]);
        parent
            .graphics
            .choice(at + 2, Field::BadgeV, [0, 8, 16, 24]);
    }
    parent.pack = "battle-effect-coordinates-verified".into();
    parent.evidence.push("0x800AE4D0 and 0x800AE788 call 0x800AE9C4 after delay. 0x800AEA2C and 0x800AEBC8 use both UV halfwords at 0x800B6C04+4*index with page 30, CLUT 0x7E81 and height 1..8 until tick 28.".into());
    Ok(())
}

pub(crate) fn badge_records(
    builder: &mut crate::catalog::record::Builder<'_>,
    bytes: &[u8],
) -> Result<()> {
    for i in 0..9 {
        let b = badge(bytes, i, 8)?.ok_or_else(invalid)?;
        let id = builder.add(
            "effect-badge",
            BADGES + usize::from(i) * 4,
            4,
            format!("status-{i}"),
        )?;
        let r = builder.record_mut(&id);
        r.binding = Some(Box::new(crate::catalog::record::Binding::EffectBadge {
            index: i,
            uv: b.uv,
        }));
    }
    Ok(())
}

pub fn badge_inputs(spell: u8) -> &'static [u8] {
    match spell {
        8 => &[7, 8],
        13 => &[4],
        38 => &[2, 8],
        40 => &[3, 8],
        43 | 83 => &[0, 8],
        62 => &[0, 1, 2, 3],
        67 => &[5, 8],
        82 => &[0, 1, 2, 3, 8],
        88 => &[4, 5, 6, 7, 8],
        225 => &[4, 5, 6, 8],
        _ => &[],
    }
}

pub(crate) fn check_dispatch(bytes: &[u8]) -> Result<()> {
    let code = crate::readers::exploration::dispatch::Code::new(0x801d0c00, bytes)?;
    for (i, handler) in [(2, 0x800ae788), (0x48, 0x800ae4d0)] {
        if code.word(0x801d0d1c + 4 * i)? != handler {
            return Err(invalid());
        }
    }
    Ok(())
}
