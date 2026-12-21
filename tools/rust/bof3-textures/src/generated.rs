use crate::{
    Error, Result,
    animation::{self, PlaybackMode},
    area::{bytes, half},
    catalog::Resource,
    composition::SourceFrame,
    environment::wave,
    graphics::Field,
    palette::Clut,
    png::WordImage,
    preview::{self, SpriteFrameContext},
    sprite_bank,
    vram::Vram,
};

const BASE: usize = 0x801eec00;
const MASK: usize = 0x801ef904 - BASE;
const TILES: usize = 0x801f13a4 - BASE;
const CENTERS: usize = 0x801ef9d8 - BASE;
const SCRATCH: [usize; 2] = [832, 256];

fn invalid() -> Error {
    Error::Invalid("invalid generated texture source or draw state".into())
}

fn word(code: &[u8], at: usize) -> Result<u32> {
    Ok(u32::from_le_bytes(bytes(code, at, 4)?.try_into().unwrap()))
}

pub(crate) fn inspect(r: &mut Resource, code: &[u8], n: u8) -> Result<()> {
    match n {
        64 => {
            if word(code, MASK)? != 0x3404ffff || word(code, 0x801ef970 - BASE)? != 0x0c053959 {
                return Err(invalid());
            }
            for field in [Field::MaskRed, Field::MaskGreen, Field::MaskBlue] {
                r.graphics.choice(MASK, field, 0..=31);
            }
            for (i, uv) in [[0, 0], [0, 80], [88, 0], [88, 80]].into_iter().enumerate() {
                if tile(code, i)? != uv {
                    return Err(invalid());
                }
                r.graphics.choice(TILES + 4 * i, Field::TileU, [0, 88]);
                r.graphics.choice(TILES + 4 * i + 2, Field::TileV, [0, 80]);
            }
        }
        109 => {
            for site in [0x801eedc8, 0x801ef25c] {
                if word(code, site - BASE)? != 0x0c05eaf7 {
                    return Err(invalid());
                }
            }
            for (i, center) in [[228, 168], [92, 168], [92, 92], [228, 92]]
                .into_iter()
                .enumerate()
            {
                if read_center(code, i)? != center {
                    return Err(invalid());
                }
                r.graphics.choice(CENTERS + 8 * i, Field::CopyX, [92, 228]);
                r.graphics
                    .choice(CENTERS + 8 * i + 4, Field::CopyY, [92, 168]);
            }
        }
        _ => return Err(invalid()),
    }
    r.pack = "generator-inputs-verified".into();
    Ok(())
}

fn tile(code: &[u8], i: usize) -> Result<[u8; 2]> {
    match (half(code, TILES + 4 * i)?, half(code, TILES + 4 * i + 2)?) {
        (u @ (0 | 88), v @ (0 | 80)) => Ok([u as u8, v as u8]),
        _ => Err(invalid()),
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Layer {
    pub uv: [u8; 2],
    pub offset: [i16; 2],
    pub extent: [usize; 2],
    pub page: u16,
    pub intensity: u8,
}

pub fn layers(code: &[u8], phase: u8) -> Result<[Layer; 4]> {
    if phase > 128 || !phase.is_multiple_of(2) {
        return Err(invalid());
    }
    let layer = |i| -> Result<Layer> {
        Ok(Layer {
            uv: tile(code, i)?,
            offset: [if i < 2 { -32 } else { -40 }, -64],
            extent: [80, 72],
            page: if i % 2 == 0 { 0x13d } else { 0x15d },
            intensity: if i < 2 { 128 - phase } else { phase },
        })
    };
    Ok([layer(1)?, layer(0)?, layer(3)?, layer(2)?])
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct CastingActor {
    pub root: usize,
    pub facing: u8,
    pub slot: u8,
    pub tint_slots: [Option<u8>; 2],
}

fn colors(
    root: &sprite_bank::Root,
    i: usize,
    mask: u16,
    tint: Option<u8>,
) -> Result<(u8, [u16; 32])> {
    if i % 2 == 1 {
        let mut words = [mask; 32];
        words[0] = 0;
        return Ok((125, words));
    }
    let mut words = root.palettes.get(i / 2).ok_or_else(invalid)?.words;
    for value in &mut words[1..] {
        *value |= 0x8000;
        if tint.is_some() {
            let red = (*value & 31).saturating_sub(6);
            let green = ((*value >> 5) & 31).saturating_sub(10);
            *value = (*value & 0xfc00) | (green << 5) | red;
        }
    }
    let selector = if let Some(slot) = tint {
        if slot < 224 {
            return Err(invalid());
        }
        words[0] = 0;
        slot
    } else {
        123 + (i / 2) as u8
    };
    Ok((selector, words))
}

fn boundary(source: &[u8], program: &sprite_bank::Program) -> Result<usize> {
    let decoded = animation::decode(source, program.offset, program.end)?;
    let mut play = decoded.start(0)?;
    for _ in 0..program.steps.len() * 256 {
        if play.advance(PlaybackMode::ForwardStop)?.boundary {
            return Ok(play.cell_address());
        }
    }
    Err(invalid())
}

pub(crate) fn paint(page: &mut WordImage, frame: SourceFrame) {
    for (y, row) in frame.image.words.chunks(frame.image.width).enumerate() {
        let dy = i32::from(frame.origin_y) + y as i32;
        if !(0..page.height as i32).contains(&dy) {
            continue;
        }
        for (x, &color) in row.iter().enumerate() {
            let dx = i32::from(frame.origin_x) + x as i32;
            if color != 0 && (0..page.width as i32).contains(&dx) {
                page.words[dy as usize * page.width + dx as usize] = color;
            }
        }
    }
}

pub fn transformation(
    code: &[u8],
    resource: &Resource,
    bank: &[u8],
    actor: CastingActor,
) -> Result<WordImage> {
    let immediate = word(code, MASK)?;
    let request = resource.battle_request.as_ref().ok_or_else(invalid)?;
    if immediate >> 15 != 0x3404ffff >> 15
        || actor.facing > 3
        || actor.slot > 2
        || request.casting_base(actor.root) != Some(56)
        || (actor.tint_slots[0].is_some() && actor.tint_slots[0] == actor.tint_slots[1])
    {
        return Err(invalid());
    }
    let document = sprite_bank::decode(bank)?;
    let root = document.roots.get(actor.root).ok_or_else(invalid)?;
    let mut page = WordImage {
        width: 192,
        height: 256,
        words: vec![0; 192 * 256],
    };
    for (i, [x, y]) in [[32, 64], [32, 144], [128, 64], [128, 144]]
        .into_iter()
        .enumerate()
    {
        let selector = actor.facing + if i < 2 { 56 } else { 60 };
        let choice = sprite_bank::select_from(bank, root, selector, false)?;
        let cell_offset = boundary(bank, &choice.program)?;
        let cell = root
            .cells
            .iter()
            .find(|c| c.offset == cell_offset)
            .ok_or_else(invalid)?;
        let (clut, words) = colors(root, i, immediate as u16, actor.tint_slots[i / 2])?;
        let mut entity = vec![0; 0x60];
        entity[0] = 1;
        entity[0x24..0x29].copy_from_slice(&[0x89, 5, actor.slot * 80, clut, 2]);
        entity[0x2a] = choice.mirror_flag;
        entity[0x2e] = x;
        entity[0x30] = y;
        let context = SpriteFrameContext {
            root: actor.root,
            image: choice.image_index.into(),
            palette: i / 2,
            palette_stage: None,
            cell_offset,
            entity,
            graph_type: 0,
            texture_origin: [320, usize::from(actor.slot) * 80],
            palette_origin: Clut::entity(2, clut, 0)?.origin,
            draw_mode: 0xe1000085,
            texture_window: 0xe2000000,
            part_order: (0..cell.parts.len()).collect(),
        };
        paint(
            &mut page,
            preview::sprite_cell(bank, root, &context, words)?,
        );
    }
    Ok(page)
}

fn read_center(code: &[u8], i: usize) -> Result<[usize; 2]> {
    match (
        word(code, CENTERS + 8 * i)?,
        word(code, CENTERS + 8 * i + 4)?,
    ) {
        (x @ (92 | 228), y @ (92 | 168)) => Ok([x as usize, y as usize]),
        _ => Err(invalid()),
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct ScreenEffect {
    pub caster: u8,
    pub target: u8,
    pub direction: u8,
    pub initial_center: [u16; 2],
    pub descending: bool,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct ScreenCopy {
    pub from: [usize; 2],
    pub to: [usize; 2],
    pub extent: [usize; 2],
}

impl ScreenCopy {
    pub fn apply(self, vram: &mut Vram) -> Result<()> {
        let [x, y] = self.from;
        let [w, h] = self.extent;
        if x >= 1024
            || y >= 512
            || w > 1024
            || h > 512
            || w == 0
            || h == 0
            || self.to[0] > 1024 - w
            || self.to[1] > 512 - h
        {
            return Err(invalid());
        }
        let first_w = w.min(1024 - x);
        let first_h = h.min(512 - y);
        for dx in [0, first_w] {
            for dy in [0, first_h] {
                let size = [
                    if dx == 0 { first_w } else { w - dx },
                    if dy == 0 { first_h } else { h - dy },
                ];
                vram.copy(
                    [(x + dx) % 1024, (y + dy) % 512],
                    [self.to[0] + dx, self.to[1] + dy],
                    size,
                )?;
            }
        }
        Ok(())
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Warp {
    pub copy: ScreenCopy,
    center: [usize; 2],
    radius: i32,
    twist: i32,
}

impl ScreenEffect {
    pub fn frame(self, code: &[u8], tick: usize, buffer: u8) -> Result<Option<Warp>> {
        if (self.target == 0x80 && self.caster < 3)
            || (self.target == 0x40 && self.caster >= 3)
            || tick > 146
        {
            return Ok(None);
        }
        if self.direction >= 4 || buffer > 1 {
            return Err(invalid());
        }
        let index = if self.target & 0x40 == 0 {
            self.direction ^ 2
        } else {
            self.direction
        };
        let center = if tick == 0 {
            self.initial_center.map(usize::from)
        } else {
            read_center(code, index as usize)?
        };
        let r = match tick {
            0..=41 => 2 + tick * 2,
            42..=106 => 84,
            _ => 84 - 2 * (tick - 106),
        };
        let step = (tick.saturating_sub(42) as i32 + 16) % 64;
        let twist = (16 - (step - 32).abs()) * if self.descending { -8 } else { 8 };
        let from = [
            (center[0] + 1024 - r) % 1024,
            (center[1] + 240 * usize::from(buffer) + 512 - r) % 512,
        ];
        Ok(Some(Warp {
            copy: ScreenCopy {
                from,
                to: SCRATCH,
                extent: [2 * r; 2],
            },
            center,
            radius: r as i32,
            twist,
        }))
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct WarpVertex {
    pub xy: [i16; 2],
    pub uv: [u8; 2],
    pub intensity: u8,
}

pub(crate) fn sine(table: &[u8], phase: i32) -> i32 {
    let i = phase.rem_euclid(4096);
    let at = 2 * (1024 - (i % 2048 - 1024).abs()) as usize;
    let value = i32::from(i16::from_le_bytes([table[at], table[at + 1]]));
    if i < 2048 { value } else { -value }
}

pub(crate) fn sine_table(slus: &[u8]) -> Result<&[u8]> {
    const TABLE: usize = 0x800 + 0x80185ac4 - 0x80096800;
    let table = bytes(slus, TABLE, 2 * 1025)?;
    if word(slus, 0x18)? != 0x80096800 || (0..=8).any(|i| sine(table, i * 128) != wave(i as usize))
    {
        return Err(invalid());
    }
    Ok(table)
}

impl Warp {
    pub fn quads(self, slus: &[u8]) -> Result<Vec<[WarpVertex; 4]>> {
        if self.radius == 2 {
            return Ok(Vec::new());
        }
        let table = sine_table(slus)?;
        let make = |j: i32, k: i32| {
            let count = 8 - j;
            let angle = k * 256 + self.twist * count * (count + 1) / 2;
            let size = if j == 8 {
                self.radius
            } else {
                j * (self.radius >> 3)
            };
            let mut xy = [0i16; 2];
            let mut uv = [0u8; 2];
            for d in 0..2 {
                xy[d] = (self.center[d] as i32
                    + ((sine(table, angle + 1024 * d as i32) * size) >> 12))
                    as i16;
                uv[d] = (self.radius
                    + ((wave(k as usize * 2 + 8 * d) * j * (self.radius >> 3)) >> 12))
                    as u8;
            }
            WarpVertex {
                xy,
                uv,
                intensity: (16 * j) as u8,
            }
        };
        let mut result = Vec::with_capacity(128);
        for j in (0..8).rev() {
            for k in 0..16 {
                let (a, b) = if self.twist > 0 {
                    (k, k + 1)
                } else {
                    (k + 1, k)
                };
                result.push([make(j + 1, a), make(j + 1, b), make(j, a), make(j, b)]);
            }
        }
        Ok(result)
    }
}
