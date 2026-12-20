use std::collections::{BTreeMap, BTreeSet};

use crate::{
    Error, Result,
    area::{bytes, half},
    catalog::Resource,
    record::{Binding, Builder, CoordinateSpace, Record},
    scene::{contains, link, palette_contains, tag},
};

const TITLE: &str = "4085bb55d18007389e57c8400eeb51be7026e17a10b33af1ae8a5665d5d381af";
const ATTRACT: &str = "6312b5a09f8b70a7e49a43d148782c0bb628ea5ef6101e9a10c353eadbad943c";
const OVER: &str = "e710c6385f1d0ac56278b378959b71374582f21b174c8c4e8997b785ac250af7";
const END: &str = "6dccc9fc2ed4c4ab046258098b6ccdfbb69e78e06aa3331ce661153235ea3f2f";

fn invalid() -> Error {
    Error::Invalid("unexpected US system screen selector or texture layout".into())
}

fn region(
    b: &mut Builder<'_>,
    kind: &str,
    offset: usize,
    length: usize,
    binding: Binding,
) -> Result<()> {
    let id = b.add(kind, offset, length, format!("system-screen/{kind}"))?;
    let record = b.record_mut(&id);
    record.categories = vec!["system-screen".into()];
    if kind == "ending-glyph" {
        tag(&mut record.categories, "font");
    }
    record.pack = "preservation-only".into();
    record.evidence_status = "conditional".into();
    record.binding = Some(Box::new(binding));
    Ok(())
}

fn title(b: &mut Builder<'_>, source: &[u8]) -> Result<()> {
    for (selector, page) in [
        (1, 0x2f),
        (2, 0xbb),
        (3, 0xbb),
        (4, 0xb9),
        (5, 0xb9),
        (7, 0xbd),
        (8, 0xbd),
        (9, 0xbd),
        (10, 0x9d),
        (11, 0x85),
        (12, 0x87),
        (13, 0x89),
        (14, 0x8b),
        (15, 0xd9),
        (16, 0xd9),
        (19, 0xbd),
    ] {
        let offset = 0x106c + usize::from(selector) * 10;
        let u16_at = |rel| half(source, offset + rel).map(|v| v as u16);
        region(
            b,
            if selector == 10 {
                "attract-logo"
            } else {
                "title-region"
            },
            offset,
            10,
            Binding::ScreenRegion {
                selector,
                uv: [u16_at(0)? as u8, u16_at(2)? as u8],
                size: [u16_at(4)?, u16_at(6)?],
                position: (selector == 10).then_some([192, 4]),
                page,
                cluts: vec![u16_at(8)? << 6],
                advance: None,
                consumer: 0x801d17d8,
            },
        )?;
    }
    Ok(())
}

fn game_over(b: &mut Builder<'_>) -> Result<()> {
    for (selector, site, uv, size, position) in [
        (0, 0x801ef1e4u32, [0, 96], [256, 160], [16, 60]),
        (1, 0x801ef248, [192, 0], [32, 96], [272, 60]),
        (2, 0x801ef2a8, [224, 0], [32, 64], [272, 156]),
        (3, 0x801ef410, [0, 0], [168, 24], [76, 48]),
    ] {
        region(
            b,
            "game-over-region",
            (site - 0x801eec00) as usize,
            4,
            Binding::ScreenRegion {
                selector,
                uv,
                size,
                position: Some(position),
                page: 0x9d,
                cluts: vec![0x7e80],
                advance: None,
                consumer: if selector == 3 {
                    0x801ef3b4
                } else {
                    0x801ef180
                },
            },
        )?;
    }
    Ok(())
}

fn credit_glyphs(source: &[u8]) -> Result<BTreeMap<u8, BTreeSet<u16>>> {
    let mut glyphs = BTreeMap::<u8, BTreeSet<u16>>::new();
    for offset in (0x2c1c..=0x3180).step_by(4) {
        let address = u32::from_le_bytes(bytes(source, offset, 4)?.try_into().unwrap());
        if address == u32::MAX {
            return Ok(glyphs);
        }
        if address == 0 {
            continue;
        }
        let start = address.checked_sub(0x801f6c00).ok_or_else(invalid)? as usize;
        let mut line = source
            .get(start..0xb14)
            .ok_or_else(invalid)?
            .iter()
            .copied();
        let mut clut = 0x7b80;
        loop {
            let index = match line.next().ok_or_else(invalid)? {
                0 => break,
                b' ' | b'@' => continue,
                b'!' => {
                    clut = 0x7b80
                        | u16::from(line.next().ok_or_else(invalid)?.wrapping_sub(b'0') & 63);
                    continue;
                }
                b'#' => line.next().ok_or_else(invalid)?.wrapping_add(4),
                ch @ b'A'..=b'Z' => ch - b'A',
                ch => ch.wrapping_sub(0x47),
            };
            if index >= 64 {
                return Err(invalid());
            }
            glyphs.entry(index).or_default().insert(clut);
        }
    }
    Err(invalid())
}

fn ending(b: &mut Builder<'_>, source: &[u8]) -> Result<()> {
    for (selector, cluts) in credit_glyphs(source)? {
        let offset = 0x2bdc + usize::from(selector);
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
    region(
        b,
        "ending-logo",
        0x91a0 - 0x6c00,
        4,
        Binding::ScreenRegion {
            selector: b'@',
            uv: [0, 64],
            size: [88, 18],
            position: None,
            page: 0x3f,
            cluts: vec![0x7b85],
            advance: Some(88),
            consumer: 0x801f9160,
        },
    )?;
    region(
        b,
        "ending-fin",
        0x9070 - 0x6c00,
        4,
        Binding::ScreenRegion {
            selector: 0,
            uv: [0, 0],
            size: [64, 32],
            position: None,
            page: 0xbd,
            cluts: vec![0x7b40],
            advance: None,
            consumer: 0x801f8fac,
        },
    )
}

pub(crate) fn records(parent: &mut Resource, source: &[u8]) -> Result<Vec<Record>> {
    let (hash, request) = match (parent.source.as_str(), parent.entry) {
        ("BIN/ETC/GAME.EMI", Some(1)) => (TITLE, "0x801D0C90:slot-607-DEMO"),
        ("BIN/SCENARIO/SCENA16.EMI", Some(0)) => (ATTRACT, "GAME#1@0x801D0EC0:slot-677-after-idle"),
        ("BIN/BATTLE/BATL_OVR.EMI", Some(0)) => (OVER, "BATTLE#3@0x801D6C54:slot-2-BATL_OVR"),
        ("BIN/SCENARIO/SCENA17.EMI", Some(0)) => (END, "0x801F8554:slot-608-ENDKANJI"),
        _ => return Ok(Vec::new()),
    };
    if parent.sha256 != hash {
        return Err(invalid());
    }
    tag(&mut parent.categories, "system-screen");
    parent.kind = "screen-logic".into();
    parent.storage = "screen-code-and-tables".into();
    parent.decode = "partial-screen-regions".into();
    parent.evidence.push(request.into());
    let mut builder = Builder::new(parent, source, CoordinateSpace::EntryPayload);
    match hash {
        TITLE => title(&mut builder, source)?,
        ATTRACT => (),
        OVER => game_over(&mut builder)?,
        _ => ending(&mut builder, source)?,
    }
    Ok(builder.finish())
}

fn attach(
    record: &mut Record,
    resources: &mut [Resource],
    source: &str,
    kind: &str,
    accept: impl Fn(&Resource) -> bool,
) {
    let id = resources
        .iter_mut()
        .find(|r| r.source == source && accept(r))
        .map(|r| {
            for role in &record.categories {
                tag(&mut r.categories, role);
            }
            r.uses.push(record.id.clone());
            r.id.clone()
        });
    let reason = if id.is_some() {
        "Retail page and CLUT fit the source upload. Later writes, fades and draw order can change the visible result."
    } else {
        "The selected page or palette has no matching captured upload in the requested archive."
    };
    link(record, kind, id, reason.into());
}

pub(crate) fn associate(resources: &mut [Resource], records: &mut [Record]) -> Result<()> {
    for record in records {
        let Some(Binding::ScreenRegion {
            selector,
            page,
            uv,
            size,
            cluts,
            ..
        }) = record.binding.as_deref()
        else {
            continue;
        };
        let source = match (record.kind.as_str(), *selector) {
            ("attract-logo", 10) => "BIN/WORLD00/AREA004.EMI",
            ("title-region", 1) => "BIN/ETC/FIRST.EMI",
            ("title-region", _) => "BIN/ETC/DEMO.EMI",
            ("game-over-region", _) => "BIN/BATTLE/BATL_OVR.EMI",
            _ => "BIN/SCENARIO/SCENA17.EMI",
        };
        let pixels = match (page >> 7) & 3 {
            0 => 4,
            1 => 2,
            _ => return Err(invalid()),
        };
        let [u, v] = uv.map(usize::from);
        let [w, h] = size.map(usize::from);
        if w == 0 || h == 0 || u + w > 256 || v + h > 256 {
            return Err(invalid());
        }
        let x = usize::from(page & 15) * 64;
        let y = usize::from(page & 16) * 16 + v;
        let palettes = cluts.clone();
        if record.kind == "attract-logo" {
            attach(
                record,
                resources,
                "BIN/SCENARIO/SCENA16.EMI",
                "scenario",
                |r| r.sha256 == ATTRACT,
            );
        }
        attach(record, resources, source, "texture-source", |r| {
            contains(r, x + u / pixels, y) && contains(r, x + (u + w - 1) / pixels, y + h - 1)
        });
        attach(record, resources, source, "palette", |r| {
            palettes.iter().all(|&clut| {
                palette_contains(r, clut) && (pixels == 4 || palette_contains(r, clut + 15))
            })
        });
    }
    Ok(())
}
