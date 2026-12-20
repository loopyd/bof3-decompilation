use std::collections::BTreeMap;

use crate::{
    Error, Result,
    area::bytes,
    catalog::Resource,
    digest::sha256_hex,
    record::{Binding, Builder, CoordinateSpace, Record},
    scene::{contains, link, palette_contains, tag},
};

const PORTRAITS: &str = "94bea994666c810281b744a8a85178e1d23c33e4d647145faf80bed79a49ba6a";
const GLYPHS: &str = "d72c7f620b52d93f75a979fb9ae9892aa91d687a4f71eac7605b00795c58493d";

fn invalid() -> Error {
    Error::Invalid("unqualified US interface atlas or selection layout".into())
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
    if sha256_hex(bytes(source, offset, 48)?) != PORTRAITS {
        return Err(invalid());
    }
    Ok(offset)
}

fn portraits(parent: &mut Resource, source: &[u8], consumer: u32) -> Result<Vec<Record>> {
    let master = parent.source == "BIN/ETC/SISYOU.EMI";
    let offset = table(source, (consumer - 0x801d0c00) as usize, master)?;
    let jal = (0x0c000000 | ((consumer >> 2) & 0x03ffffff)).to_le_bytes();
    let calls: Vec<_> = source
        .as_chunks::<4>()
        .0
        .iter()
        .enumerate()
        .filter_map(|(i, v)| (*v == jal).then_some(0x801d0c00 + 4 * i as u32))
        .collect();
    if calls.is_empty() {
        return Err(invalid());
    }
    for role in ["portrait", "interface"] {
        tag(&mut parent.categories, role);
    }
    parent.kind = "interface-logic".into();
    parent.storage = "interface-code-and-tables".into();
    parent.decode = "partial-portrait-selection".into();
    parent.evidence.push(format!(
        "0x{consumer:08X}:forty-by-forty-eight-portrait-rectangle"
    ));
    let mut b = Builder::new(parent, source, CoordinateSpace::EntryPayload);
    for selector in 0u8..12 {
        let pos = offset + 4 * usize::from(selector);
        let [u, v, x, y] = source[pos..pos + 4].try_into().unwrap();
        let clut = ((480 + u16::from(y)) << 6) | u16::from(x >> 4);
        let id = b.add(
            "portrait-selection",
            pos,
            4,
            format!("0x{consumer:08X}/portrait-{selector}"),
        )?;
        let r = b.record_mut(&id);
        r.pack = "preservation-only".into();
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
            uv: [u, v],
            size: [40, 48],
            page: 0x1e,
            clut,
            consumer,
            calls: calls.clone(),
        }));
    }
    Ok(b.finish())
}

fn glyph_uv(kind: &str, code: u8) -> Option<[u8; 2]> {
    let c = i16::from(code);
    let (u, v) = match kind {
        "glyph-8x8" if !matches!(code, 0 | 10 | 32) => (8 * ((c - 32) % 32), 8 * ((c - 32) / 32)),
        "glyph-8x12" if !matches!(code, 0 | 1 | 5 | 6 | 7 | 0x15 | 255) => {
            (8 * ((c - 48) % 31), 72 + 12 * ((c - 48) / 31))
        }
        "glyph-extended" => (12 * ((c + 91) % 21), 12 * ((c + 91) / 21)),
        _ => return None,
    };
    Some([u as u8, v as u8])
}

fn glyphs(parent: &Resource, source: &[u8]) -> Result<Vec<Record>> {
    let mut b = Builder::new(parent, source, CoordinateSpace::EntryPayload);
    for kind in ["glyph-8x8", "glyph-8x12", "glyph-extended"] {
        let height = if kind == "glyph-8x8" { 8 } else { 12 };
        let mut selectors = BTreeMap::new();
        for code in 0..=255 {
            if let Some(uv) = glyph_uv(kind, code) {
                selectors.entry(uv).or_insert_with(Vec::new).push(code);
            }
        }
        for (uv, codes) in selectors {
            let word = usize::from(uv[0]) / 4;
            let mut row_offsets = Vec::new();
            for y in 0..height {
                let row = usize::from(uv[1] + y);
                let offset =
                    2048 * ((row / 32) * 2 + word / 32) + 64 * (row % 32) + 2 * (word % 32);
                bytes(source, offset, 4)?;
                row_offsets.push(offset);
            }
            let id = b.add(
                kind,
                row_offsets[0],
                4,
                format!("{kind}/uv-{}-{}", uv[0], uv[1]),
            )?;
            let r = b.record_mut(&id);
            r.categories = vec!["font".into(), "interface".into()];
            r.evidence_status = "conditional".into();
            r.uses
                .extend(codes.iter().map(|c| format!("{kind}/byte-0x{c:02X}")));
            r.evidence
                .push("4bpp-first-row-locator:uncropped-row-offsets-in-entry-payload".into());
            r.binding = Some(Box::new(Binding::Glyph {
                codes,
                uv,
                size: [8, height],
                page: 0x2f,
                row_offsets,
            }));
        }
    }
    Ok(b.finish())
}

fn hud(parent: &mut Resource, source: &[u8]) -> Result<Vec<Record>> {
    tag(&mut parent.categories, "interface");
    if parent.kind == "unresolved-entry" {
        parent.kind = "battle-interface".into();
        parent.decode = "partial-hud-consumers".into();
    }
    parent.storage = "battle-code-and-tables".into();
    parent
        .evidence
        .push("0x801D9554,0x801D96DC,0x801D9830:GetTPage-4bpp-960-0".into());
    parent.findings = vec!["Digit and label consumers use the resident FIRST page. Other draw paths and live selector values require separate evidence.".into()];
    let mut builder = Builder::new(parent, source, CoordinateSpace::EntryPayload);
    for (kind, start, end, uv, size, selectors, advance, usage) in [
        (
            "hud-digit-small",
            0x801d94d4u32,
            0x801d9684,
            [176, 216],
            [6, 5],
            11,
            5,
            "Decimal digits and selector 10 for the 0xffff sentinel",
        ),
        (
            "hud-digit-large",
            0x801d9684,
            0x801d9804,
            [176, 208],
            [8, 8],
            10,
            8,
            "Decimal digits for floating values",
        ),
        (
            "hud-label",
            0x801d9804,
            0x801d9900,
            [104, 208],
            [24, 8],
            3,
            0,
            "Battle result labels selected at 0x801e5dd4, 0x801e5df4 and 0x801e5e10",
        ),
    ] {
        let id = builder.add(
            kind,
            (start - 0x801d0c00) as usize,
            (end - start) as usize,
            usage.into(),
        )?;
        let record = builder.record_mut(&id);
        record.categories = vec!["interface".into()];
        if kind != "hud-label" {
            tag(&mut record.categories, "font");
        }
        record.pack = "preservation-only".into();
        record.evidence_status = "conditional".into();
        record.binding = Some(Box::new(Binding::HudStrip {
            uv,
            size,
            selectors,
            advance,
            page: 0x0f,
            palette_row: 480,
        }));
    }
    Ok(builder.finish())
}

pub(crate) struct Sprite {
    pub(crate) kind: &'static str,
    pub(crate) selector: Option<u8>,
    pub(crate) uv: [u8; 2],
    pub(crate) size: [u8; 2],
    pub(crate) page: u16,
    pub(crate) clut: u16,
    pub(crate) consumer: u32,
}

impl Sprite {
    pub(crate) fn add(self, b: &mut Builder<'_>, table: Option<(usize, usize)>) -> Result<()> {
        let [u, v] = self.uv.map(usize::from);
        let word = u / 4;
        let (offset, length) = table.unwrap_or_else(|| {
            (
                2048 * (v / 32 * 2 + word / 32) + 64 * (v % 32) + 2 * (word % 32),
                2,
            )
        });
        let id = b.add(
            self.kind,
            offset,
            length,
            format!("{}/uv-{u}-{v}", self.kind),
        )?;
        let r = b.record_mut(&id);
        r.categories = vec!["interface".into()];
        if self.kind.starts_with("casino-") {
            tag(&mut r.categories, "minigame");
        }
        if self.kind == "dragon-icon" {
            tag(&mut r.categories, "dragon");
        }
        if self.kind == "start-label" {
            tag(&mut r.categories, "system-screen");
        }
        r.evidence_status = "conditional".into();
        if table.is_some() {
            r.pack = "preservation-only".into();
        } else {
            r.evidence
                .push("first-word-locator:4bpp-upload-rectangle".into());
        }
        r.binding = Some(Box::new(Binding::InterfaceSprite {
            selector: self.selector,
            uv: self.uv,
            size: self.size,
            page: self.page,
            clut: self.clut,
            consumer: self.consumer,
        }));
        Ok(())
    }
}

fn labels(parent: &Resource, source: &[u8]) -> Result<Vec<Record>> {
    let mut b = Builder::new(parent, source, CoordinateSpace::EntryPayload);
    for (selector, width) in [(0, 128), (1, 144)] {
        Sprite {
            kind: "start-label",
            selector: Some(selector),
            uv: [0, 16 * selector],
            size: [width, 16],
            page: 0x2e,
            clut: 0x78c2,
            consumer: 0x801e6e18,
        }
        .add(&mut b, None)?;
    }
    Ok(b.finish())
}

fn dragon_icons(parent: &mut Resource, source: &[u8]) -> Result<Vec<Record>> {
    tag(&mut parent.categories, "interface");
    let mut b = Builder::new(parent, source, CoordinateSpace::EntryPayload);
    for selector in 0..25u8 {
        let pos = 0x800b6d68 - 0x80096800 + usize::from(selector);
        let index = bytes(source, pos, 1)?[0];
        if index >= 14 {
            return Err(invalid());
        }
        Sprite {
            kind: "dragon-icon",
            selector: Some(selector),
            uv: [40 * (index % 6), 24 * (index / 6)],
            size: [40, 24],
            page: 0x3d,
            clut: 0x7e80 | u16::from(index),
            consumer: 0x800b1dac,
        }
        .add(&mut b, Some((pos, 1)))?;
    }
    Ok(b.finish())
}

fn sprites(parent: &mut Resource, source: &[u8]) -> Result<Vec<Record>> {
    if parent.source == "BIN/ETC/FIRST.EMI" && parent.entry == Some(3) {
        let mut b = Builder::new(parent, source, CoordinateSpace::EntryPayload);
        Sprite {
            kind: "hand-cursor",
            selector: None,
            uv: [204, 156],
            size: [24, 12],
            page: 0x2f,
            clut: 0x7802,
            consumer: 0x80164838,
        }
        .add(&mut b, None)?;
        Sprite {
            kind: "dialog-marker",
            selector: None,
            uv: [208, 248],
            size: [8, 8],
            page: 0x2f,
            clut: 0x780c,
            consumer: 0x801526f4,
        }
        .add(&mut b, None)?;
        return Ok(b.finish());
    }
    if parent.source == "BIN/ETC/START.EMI" && parent.entry == Some(5) {
        return labels(parent, source);
    }
    if parent.sha256 == "77d963c56e3ba6b1619323e3007c25d70300e855ac9f4b088ddce2604f92e140" {
        return dragon_icons(parent, source);
    }
    Ok(Vec::new())
}

fn bind_sprites(resources: &mut [Resource], records: &mut [Record]) -> Result<()> {
    for r in records {
        let Some(Binding::InterfaceSprite {
            clut,
            page,
            uv,
            size,
            ..
        }) = r.binding.as_deref()
        else {
            continue;
        };
        let source = match r.kind.as_str() {
            "dragon-icon" => "BIN/BATTLE/BATL_DRA.EMI",
            _ => &r.source,
        };
        let [width, height] = size.map(usize::from);
        let [u, v] = uv.map(usize::from);
        if width == 0 || height == 0 || u + width > 256 || v + height > 256 {
            return Err(invalid());
        }
        let x = usize::from(page & 15) * 64 + usize::from(uv[0]) / 4;
        let y = usize::from(page & 16) * 16 + usize::from(uv[1]);
        let atlas = resources.iter().position(|a| {
            a.source == source
                && contains(a, x, y)
                && contains(a, x + ((u % 4 + width - 1) / 4), y + height - 1)
        });
        let palette = resources
            .iter()
            .position(|a| a.source == source && palette_contains(a, *clut));
        for (edge, index) in [("texture-source", atlas), ("palette", palette)] {
            let id = index.map(|i| {
                let a = &mut resources[i];
                for role in &r.categories {
                    tag(&mut a.categories, role);
                }
                a.uses.push(r.id.clone());
                a.id.clone()
            });
            link(
                r,
                edge,
                id,
                "Retail upload footprint before later writes. Rendering requires the corresponding page and CLUT to remain active.".into(),
            );
        }
    }
    Ok(())
}

pub(crate) fn records(parent: &mut Resource, source: &[u8]) -> Result<Vec<Record>> {
    if parent.sha256 == "b3d55e7516e18f7269c8ceace1b98381f61e815e2930cc756ceb1fc60a0bffe3"
        && parent.source == "BIN/BATTLE/BATL_END.EMI"
    {
        tag(&mut parent.categories, "interface");
        parent.kind = "battle-results".into();
        parent.storage = "battle-code-and-tables".into();
        parent.decode = "partial-results-renderer".into();
        parent.evidence.extend([
            "BATTLE#3@0x801D6C3C:slot-1".into(),
            "0x801F02CC,0x801F035C:text-0x801501E4".into(),
            "0x801F041C:TILE,0x801F052C,0x801F054C:0x801D9AB4".into(),
        ]);
        parent.findings = vec!["The victory overlay draws results using resident text and primitives. This entry supplies code, without a separate image upload.".into()];
        parent.dependencies.push(crate::catalog::Dependency {
            kind: "resident-glyphs".into(),
            status: "unresolved".into(),
            target: None,
            reason: "The result strings depend on the active text renderer, page and CLUT.".into(),
        });
    }
    if parent.sha256 == GLYPHS && parent.load_argument == Some(0x1e000200) {
        let mut records = glyphs(parent, source)?;
        records.extend(sprites(parent, source)?);
        return Ok(records);
    }
    if parent.load_argument != Some(0x801d0c00) {
        return sprites(parent, source);
    }
    if parent.sha256 == "f25ef137618bc024a6aec98c2c4d9a571c6f23884762fb4567406e6552b383c1" {
        return hud(parent, source);
    }
    let consumer = match parent.source.as_str() {
        "BIN/ETC/BATE.EMI" => 0x801d3518,
        "BIN/ETC/SHISU.EMI" => 0x801d44c0,
        "BIN/ETC/SHOP.EMI" => 0x801d8fc0,
        "BIN/ETC/SISYOU.EMI" => 0x801d23a0,
        "BIN/ETC/START.EMI" | "BIN/ETC/STATUS.EMI" => 0x801dc4b8,
        _ => return Ok(Vec::new()),
    };
    portraits(parent, source, consumer)
}

fn target(
    record: &mut Record,
    resource: Option<&mut Resource>,
    role: &str,
    edge: &str,
    reason: &str,
) {
    let id = resource.map(|r| {
        tag(&mut r.categories, role);
        r.uses.push(record.id.clone());
        r.id.clone()
    });
    link(record, edge, id, reason.into());
}

pub(crate) fn associate(resources: &mut [Resource], records: &mut [Record]) -> Result<()> {
    bind_sprites(resources, records)?;
    let executable = resources
        .iter()
        .find(|r| r.source == "SLUS_004.22")
        .map(|r| r.id.clone());
    for r in records {
        match r.binding.as_deref() {
            Some(Binding::Portrait { clut, .. }) => {
                let clut = *clut;
                let source = &r.source;
                let texture = resources
                    .iter()
                    .position(|a| a.source == *source && a.load_argument == Some(0x1c080200))
                    .ok_or_else(invalid)?;
                if !resources[texture]
                    .categories
                    .iter()
                    .any(|role| role == "portrait")
                {
                    return Err(invalid());
                }
                let palette_source = if source == "BIN/ETC/START.EMI" {
                    "BIN/ETC/FIRST.EMI"
                } else {
                    source
                };
                let palette = resources
                    .iter_mut()
                    .find(|a| a.source == palette_source && palette_contains(a, clut));
                target(
                    r,
                    palette,
                    "portrait",
                    "palette",
                    "Physical 16-word subpalette if the selected row remains resident. START relies on earlier FIRST rows.",
                );
                target(
                    r,
                    resources.get_mut(texture),
                    "portrait",
                    "texture-source",
                    "Retail page 0x1e at (896,256). Other identical uploads keep separate identities.",
                );
                link(
                    r,
                    "portrait-state",
                    None,
                    "Stored rectangles and call sites do not bound the live selector or the last VRAM writer.".into(),
                );
            }
            Some(Binding::HudStrip { .. }) => {
                for (slot, edge, reason) in [
                    (
                        3,
                        "texture",
                        "The four-bit strip advances by its width in UV space. Spaces skip the draw.",
                    ),
                    (
                        8,
                        "palette",
                        "CLUT row 480, X = (argument 2 & 255) * 16. Only the first 16 subpalettes lie in this upload.",
                    ),
                ] {
                    target(
                        r,
                        resources
                            .iter_mut()
                            .find(|a| a.source == "BIN/ETC/FIRST.EMI" && a.entry == Some(slot)),
                        "interface",
                        edge,
                        reason,
                    );
                }
            }
            Some(Binding::Glyph { .. }) => {
                target(
                    r,
                    resources
                        .iter_mut()
                        .find(|a| a.source == "BIN/ETC/FIRST.EMI" && a.entry == Some(8)),
                    "font",
                    "palette",
                    "CLUTs 0x7800..0x780f. Higher 8x8 selectors, crop flags and later loads require caller state.",
                );
                link(
                    r,
                    "glyph-consumer",
                    executable.clone(),
                    "UV and row spans assume the retail page and uncropped cell. A stored byte is not proof of an active glyph.".into(),
                );
            }
            _ => {}
        }
    }
    Ok(())
}
