use crate::{
    Error, Result,
    catalog::Resource,
    catalog::record::{Binding, Builder, CoordinateSpace, Record},
    readers::combat::scene::{contains, link, palette_contains, tag},
};

fn invalid() -> Error {
    Error::Invalid("unqualified US interface atlas or selection layout".into())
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
    for draw in crate::readers::display::title::start_labels([0; 2], false, [128; 2])? {
        let t = draw.tile;
        Sprite {
            kind: "start-label",
            selector: Some(draw.selector),
            uv: t.uv,
            size: t.size.map(|n| n as u8),
            page: t.page,
            clut: t.clut.ok_or_else(invalid)?,
            consumer: t.consumer,
        }
        .add(&mut b, None)?;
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
            page: 0x0f,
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
    if parent.sha256 == crate::readers::combat::battle_resident::COMMON
        || parent.sha256 == crate::readers::combat::battle_resident::MENU
    {
        let mut records = crate::readers::display::hud::records(parent, source)?;
        records.extend(crate::readers::display::command_icon::records(
            parent, source,
        )?);
        return Ok(records);
    }
    if parent.load_argument != Some(0x801d0c00) {
        let mut records = crate::readers::display::font::glyphs(parent, source)?;
        records.extend(sprites(parent, source)?);
        return Ok(records);
    }
    let mut records = crate::readers::display::portrait::records(parent, source)?;
    records.extend(crate::readers::display::command_icon::records(
        parent, source,
    )?);
    Ok(records)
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
                let mut palette = resources
                    .iter_mut()
                    .find(|a| a.source == palette_source && palette_contains(a, clut));
                if source == "BIN/ETC/SISYOU.EMI"
                    && clut >> 6 == 481
                    && let Some(base) = palette.take()
                {
                    tag(&mut base.categories, "portrait");
                }
                target(
                    r,
                    palette,
                    "portrait",
                    "palette",
                    "START uses FIRST rows. SISYOU stages row 482 and inherits active row 481.",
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
                    "Resolving the selector and last writer requires the archive requester and staging code.".into(),
                );
            }
            Some(Binding::HudStrip { .. }) => {
                for (slot, edge, reason) in [
                    (
                        3,
                        "texture",
                        "The four-bit strip uses fixed UV pitch. Spaces skip the draw.",
                    ),
                    (
                        8,
                        "palette",
                        "CLUT row 480, X = (argument 2 & 63) * 16. Only the first 16 subpalettes lie in this upload.",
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
