use crate::{
    Error, Result,
    area::bytes,
    atlas::Sprite,
    battle_resident::{COMMON, MENU},
    catalog::{Dependency, Resource},
    graphics::Field,
    record::{Binding, Builder, CoordinateSpace, Record},
    scene::tag,
};

const BASE: usize = 0x801d0c00;
const LOGIC: usize = 0x80096800;
const ICONS: usize = 0x800b6d68 - LOGIC;
const WIDTH: usize = 0x800b1ea8 - LOGIC;
const HEIGHT: usize = 0x800b1eb0 - LOGIC;
const LABELS: [usize; 2] = [0x801e5dd4 - BASE, 0x801e5df4 - BASE];
const DRA: &str = "BIN/BATTLE/BATL_DRA.EMI";

fn invalid() -> Error {
    Error::Invalid("invalid battle HUD strip, label selector or dragon icon".into())
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Strip {
    Small,
    Large,
    Label,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Metrics {
    pub uv: [u8; 2],
    pub size: [u8; 2],
    pub advance: u8,
    pub pitch: u8,
    pub selectors: u8,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Draw {
    pub position: [i16; 2],
    pub uv: [u8; 2],
    pub size: [u8; 2],
    pub page: u16,
    pub clut: u16,
    pub selector: u8,
}

struct Operands {
    u: usize,
    v: usize,
    w: usize,
    h: usize,
    step: Option<usize>,
    pitch: u8,
    count: u8,
}

impl Strip {
    fn operands(self) -> Operands {
        match self {
            Self::Small => Operands {
                u: 0x961c,
                v: 0x95f8,
                w: 0x9600,
                h: 0x9608,
                step: Some(0x9634),
                pitch: 6,
                count: 11,
            },
            Self::Large => Operands {
                u: 0x9798,
                v: 0x9784,
                w: 0x9700,
                h: 0x9700,
                step: Some(0x97b0),
                pitch: 8,
                count: 10,
            },
            Self::Label => Operands {
                u: 0x98a8,
                v: 0x98b0,
                w: 0x98b8,
                h: 0x98c0,
                step: None,
                pitch: 24,
                count: 3,
            },
        }
    }

    pub fn metrics(self, code: &[u8]) -> Result<Metrics> {
        let a = self.operands();
        let read = |pc: usize| code.get(pc - 0xc00).copied().ok_or_else(invalid);
        let uv = [read(a.u)?, read(a.v)?];
        let size = [read(a.w)?, read(a.h)?];
        if size.contains(&0)
            || size[0] > a.pitch
            || usize::from(uv[0]) + usize::from(a.pitch * (a.count - 1)) + usize::from(size[0])
                > 256
            || usize::from(uv[1]) + usize::from(size[1]) > 256
        {
            return Err(invalid());
        }
        Ok(Metrics {
            uv,
            size,
            advance: a.step.map(read).transpose()?.unwrap_or(0),
            pitch: a.pitch,
            selectors: a.count,
        })
    }

    fn controls(self, r: &mut Resource) {
        let a = self.operands();
        let fields = &mut r.graphics;
        fields.choice(
            a.u - 0xc00,
            Field::HudU,
            0..=255 - u16::from(a.pitch * (a.count - 1)),
        );
        fields.choice(a.v - 0xc00, Field::HudV, 0..=255);
        if a.w == a.h {
            fields.choice(a.w - 0xc00, Field::HudSide, 1..=u16::from(a.pitch));
        } else {
            fields.choice(a.w - 0xc00, Field::HudWidth, 1..=u16::from(a.pitch));
            fields.choice(a.h - 0xc00, Field::HudHeight, 1..=255);
        }
        if let Some(p) = a.step {
            fields.choice(p - 0xc00, Field::HudAdvance, 0..=255);
        }
    }

    pub fn draw(
        self,
        code: &[u8],
        [mut x, y]: [i16; 2],
        color: u8,
        value: u16,
    ) -> Result<Vec<Draw>> {
        let m = self.metrics(code)?;
        let select = |x, selector| Draw {
            position: [x, y],
            uv: [m.uv[0] + selector * m.pitch, m.uv[1]],
            size: m.size,
            page: 0x0f,
            clut: 0x7800 | u16::from(color & 63),
            selector,
        };
        let text = match self {
            Self::Small if value == u16::MAX => return Ok(vec![select(x, 10)]),
            Self::Small => format!("{value:4}"),
            Self::Large => format!("{value:3}"),
            Self::Label if value < u16::from(m.selectors) => {
                return Ok(vec![select(x, value as u8)]);
            }
            Self::Label => return Err(invalid()),
        };
        let mut draws = Vec::with_capacity(text.len());
        for c in text.bytes() {
            if c != b' ' {
                draws.push(select(x, c - b'0'));
            }
            x = x.wrapping_add(i16::from(m.advance));
        }
        Ok(draws)
    }
}

fn labels(code: &[u8]) -> Result<[u8; 3]> {
    let [a, b] = LABELS.map(|p| code.get(p).copied().unwrap_or(255));
    if a > 2 || b > 2 || bytes(code, 0x801e5e10 - BASE, 4)? != 0x3821u32.to_le_bytes() {
        return Err(invalid());
    }
    Ok([a, b, 0])
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Slot {
    pub position: [i16; 2],
    pub state: u8,
    pub phase: u8,
    pub color: u8,
    pub value: u16,
    pub counter: i16,
    pub last_digit: i8,
}

impl Slot {
    pub fn draw(&mut self, code: &[u8], flags: u8) -> Result<Vec<Draw>> {
        if flags & 1 == 0 || self.state > 3 {
            return Ok(Vec::new());
        }
        let [x, y] = self.position;
        if self.state != 0 {
            let selector = labels(code)?[usize::from(self.state - 1)];
            return Strip::Label.draw(code, self.position, self.color, u16::from(selector));
        }
        let left = x.wrapping_sub(12);
        if self.phase >= 3 {
            return Strip::Large.draw(code, [left, y], self.color, self.value);
        }
        self.counter = self.counter.wrapping_add(1) % 10;
        let mut out = Vec::new();
        for i in (0..=i16::from(self.last_digit)).rev() {
            let value = ((self.counter + i) % 10) as u16;
            out.extend(Strip::Large.draw(
                code,
                [left.wrapping_sub(i * 8), y],
                self.color,
                value,
            )?);
        }
        Ok(out)
    }
}

pub fn icon(code: &[u8], position: [i16; 2], packed: u8) -> Result<Option<Draw>> {
    if packed == 255 {
        return Ok(None);
    }
    let selector = packed & 31;
    if selector >= 25 {
        return Err(invalid());
    }
    let index = bytes(code, ICONS + usize::from(selector), 1)?[0];
    let size = [bytes(code, WIDTH, 1)?[0], bytes(code, HEIGHT, 1)?[0]];
    if index >= 14 || size.contains(&0) || size[0] > 40 || size[1] > 24 {
        return Err(invalid());
    }
    Ok(Some(Draw {
        selector,
        position,
        uv: [40 * (index % 6), 24 * (index / 6)],
        size,
        page: 0x3d,
        clut: 0x7e80 | u16::from(index),
    }))
}

pub fn list(code: &[u8], rows: &[[u8; 4]], top: usize, [x, y]: [i16; 2]) -> Result<Vec<Draw>> {
    if !matches!(rows.len(), 6 | 12) || top > rows.len() - 3 {
        return Err(invalid());
    }
    let mut out = Vec::new();
    for (i, row) in rows[top..top + 3].iter().enumerate() {
        if let Some(d) = icon(
            code,
            [x.wrapping_add(16), y.wrapping_add(24 + 32 * i as i16)],
            row[3],
        )? {
            out.push(d)
        }
    }
    Ok(out)
}
pub(crate) fn validate(resource: &Resource, code: &[u8]) -> Result<()> {
    if resource.sha256 == COMMON {
        for strip in [Strip::Small, Strip::Large, Strip::Label] {
            strip.metrics(code)?;
        }
        labels(code)?;
    } else if resource.sha256 == MENU {
        for selector in 0..25 {
            icon(code, [0, 0], selector)?;
        }
    }
    Ok(())
}

pub(crate) fn records(parent: &mut Resource, code: &[u8]) -> Result<Vec<Record>> {
    if parent.sha256 == MENU {
        tag(&mut parent.categories, "interface");
        tag(&mut parent.categories, "dragon");
        parent.graphics.choice(WIDTH, Field::DragonWidth, 1..=40);
        parent.graphics.choice(HEIGHT, Field::DragonHeight, 1..=24);
        for p in ICONS..ICONS + 25 {
            parent.graphics.choice(p, Field::DragonIcon, 0..=13);
        }
        let mut b = Builder::new(parent, code, CoordinateSpace::EntryPayload);
        for selector in 0..25u8 {
            let d = icon(code, [0, 0], selector)?.ok_or_else(invalid)?;
            Sprite {
                kind: "dragon-icon",
                selector: Some(selector),
                uv: d.uv,
                size: d.size,
                page: d.page,
                clut: d.clut,
                consumer: 0x800b1dac,
            }
            .add(&mut b, Some((ICONS + usize::from(selector), 1)))?;
        }
        return Ok(b.finish());
    }
    if parent.sha256 != COMMON {
        return Ok(Vec::new());
    }
    if bytes(code, 0x70, 12)? != b":\0\0\0%4d\0%3d\0" {
        return Err(invalid());
    }
    tag(&mut parent.categories, "interface");
    if parent.kind == "unresolved-entry" {
        parent.kind = "battle-interface".into();
    }
    parent.storage = "battle-code-and-tables".into();
    parent.decode = "battle-hud-verified".into();
    parent.pack = "battle-hud-verified".into();
    parent
        .evidence
        .push("0x801D0C70,0x801D0C74,0x801D0C78:sentinel-and-decimal-formats".into());
    parent.findings=vec!["Digit and label operands refer to the resident FIRST page. Each physical battle code copy has its own graphics selections.".into()];
    for strip in [Strip::Small, Strip::Large, Strip::Label] {
        strip.controls(parent)
    }
    for p in LABELS {
        parent.graphics.choice(p, Field::HudLabel, 0..=2);
    }
    let mut b = Builder::new(parent, code, CoordinateSpace::EntryPayload);
    for (kind, strip, start, end, usage) in [
        (
            "hud-digit-small",
            Strip::Small,
            0x801d94d4,
            0x801d9684,
            "Minimum four columns. Format byte 0x3a draws selector 10 (question mark) for 0xffff. Spaces advance without a draw.",
        ),
        (
            "hud-digit-large",
            Strip::Large,
            0x801d9684,
            0x801d9804,
            "Minimum three columns for rolling and settled values, including 65535.",
        ),
        (
            "hud-label",
            Strip::Label,
            0x801d9804,
            0x801d9900,
            "States 1..3 select Guts!, Max! and Miss!. 0x801E5E10 fixes the third selector at zero.",
        ),
    ] {
        let m = strip.metrics(code)?;
        let id = b.add(kind, start - BASE, end - start, usage.into())?;
        let r = b.record_mut(&id);
        r.categories = vec!["interface".into()];
        if strip != Strip::Label {
            tag(&mut r.categories, "font");
        }
        r.evidence_status = "conditional".into();
        r.binding = Some(Box::new(Binding::HudStrip {
            uv: m.uv,
            size: m.size,
            selectors: m.selectors,
            advance: m.advance,
            pitch: m.pitch,
            label_order: if strip == Strip::Label {
                labels(code)?.to_vec()
            } else {
                Vec::new()
            },
            page: 0x0f,
            palette_row: 480,
        }));
    }
    Ok(b.finish())
}

const STONES: &str = "0x800B02B8 tests the 18 unlocked bits. 0x800AD310 installs group 2 at (896,256). 0x800AD8E0 selects program 18 and 0x800AD8FC changes it to 19 for 0xff. History 0xff omits the stone.";
const ICON: &str = "0x800B11DC and 0x800B1908 read three rows of six or twelve. Skip 0xff before masking to five bits. 0x800B1DAC maps 0x800B6D68[form] to page 0x3d and row 506, X=16*index.";
const REQ: &str = "0x800A470C skips this request when 0x80148573 is nonzero. 0x800A4714 requests slot zero. 0x800A474C waits for completion, then 0x800A475C and 0x800A4764 stage rows 26 and 27. A skipped menu leaves the previous writers.";
const FIRST: &str = "0x801D9558, 0x801D96E0 and 0x801D9838 select retail 4-bit page 0x0f, clear the window and queue layer-1 sprites. FIRST#3 covers the strip.";
const COLOR: &str = "0x8017A6F0 uses row 480 plus (selector & 63). The small HUD selects 0, 2 or 4. Queued values use slot byte +0x27 set by 0x800AADA0..B06C and the countdown writers (0, 1, 2, 6).";
const QUEUE: &str = "0x801E5CA4 dispatches state +1, then checks scratch flags bit 0. State +7 zero rolls digits until phase 3. States 1..3 draw labels. Other states skip the pass.";

pub(crate) fn qualify(resources: &mut [Resource], records: &mut [Record]) -> Result<()> {
    use crate::{interface::entry, residency::Load, vram::Pages};
    let first = entry(resources, "BIN/ETC/FIRST.EMI", 3)?;
    let palette = entry(resources, "BIN/ETC/FIRST.EMI", 8)?;
    let [stones, stone_colors, icons, colors] = [0, 1, 2, 3].map(|i| entry(resources, DRA, i));
    let (stones, stone_colors, icons, colors) = (stones?, stone_colors?, icons?, colors?);
    let mut pages = Pages::new(&[])?;
    for i in [first, palette, stones, stone_colors, icons, colors] {
        pages.install(i, &resources[i], Load::Completed)?;
    }
    for clut in [0x7800, 0x7e80, 0x7ec0] {
        pages.stage(clut, 256)?;
    }
    if pages.page(15) != Some(first)
        || pages.active(0x7800, 256) != Some(palette)
        || pages.page(0x3d) != Some(icons)
        || pages.active(0x7e80, 256) != Some(colors)
        || pages.rectangle([896, 256], [64, 256]) != Some(stones)
        || pages.active(0x7ec0, 256) != Some(stone_colors)
    {
        return Err(invalid());
    }
    let mut readers = Vec::new();
    for r in resources.iter().filter(|r| r.sha256 == COMMON) {
        let m = resources
            .iter()
            .find(|m| m.source == r.source && m.sha256 == MENU)
            .ok_or_else(invalid)?;
        readers.push(m.id.clone());
    }
    if readers.len() != 42 || readers.len() != resources.iter().filter(|r| r.sha256 == MENU).count()
    {
        return Err(invalid());
    }
    for (sheet, bank, rule) in [(stones, stone_colors, STONES), (icons, colors, ICON)] {
        let mut reads = Vec::new();
        let mut writes = Vec::new();
        for id in &readers {
            reads.push(Dependency::verified("texture-page", id, rule));
            reads.push(Dependency::verified("archive-request", id, REQ));
            writes.push(Dependency::verified("consumer-selection", id, rule));
            writes.push(Dependency::verified("palette-stage", id, REQ));
        }
        reads.push(Dependency::verified("palette", &resources[bank].id, rule));
        for (i, links) in [(sheet, reads), (bank, writes)] {
            let r = &mut resources[i];
            Dependency::resolve(&mut r.dependencies, links, &r.id)?;
            r.findings = vec![rule.into()];
        }
    }
    for r in records {
        let links = match r.binding.as_deref() {
            Some(Binding::HudStrip { .. }) => vec![
                Dependency::verified("texture", &resources[first].id, FIRST),
                Dependency::verified("palette", &resources[palette].id, COLOR),
                Dependency::verified(
                    "hud-consumer",
                    &r.parent,
                    if r.kind == "hud-digit-small" {
                        "0x801D7888, 0x801D7914, 0x801D90CC and 0x801D9140 pass status values. 0x801D88E4 and 0x801D8C9C force the sentinel."
                    } else {
                        QUEUE
                    },
                ),
            ],
            Some(Binding::InterfaceSprite { page, clut, .. }) if r.kind == "dragon-icon" => {
                if pages.page(*page) != Some(icons) || pages.active(*clut, 16) != Some(colors) {
                    return Err(invalid());
                }
                r.pack = "dragon-icon-verified".into();
                vec![
                    Dependency::verified("texture-source", &resources[icons].id, ICON),
                    Dependency::verified("palette", &resources[colors].id, ICON),
                    Dependency::verified(
                        "form-selection",
                        &r.parent,
                        "0x800A68A4 shifts the history and records the form. Fallback uses 0..3, ordinary rows add four, special 0x800A805C reaches form 24. The saved list copies a history row at 0x800A659C.",
                    ),
                ]
            }
            _ => continue,
        };
        Dependency::resolve(&mut r.dependencies, links, &r.id)?;
    }
    Ok(())
}
