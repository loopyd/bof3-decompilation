use crate::{
    Error, Result, animation,
    area::bytes,
    catalog::{Dependency, Resource},
    composition::SourceFrame,
    dispatch::Code,
    generated::paint,
    graphics::Field,
    palette::Clut,
    png::WordImage,
    preview::{self, SpriteFrameContext},
    record::{Binding, PrimitiveSource, Record},
    sprite_bank,
};

const BASE: u32 = 0x801d0c00;
const STEP: u32 = 0x801d2348;
const POSE: u32 = 0x801d2f80;
const OVERLAY: &str = "BIN/SCENARIO/SCE15EF1.EMI";
const PARTY: &str = "BIN/PLCHAR/PL247.EMI";

fn invalid() -> Error {
    Error::Invalid("unqualified AREA174 particle input".into())
}

fn offset(pc: u32) -> usize {
    (pc - BASE) as usize
}

pub(crate) fn inspect(r: &mut Resource, src: &[u8]) -> Result<()> {
    if r.source != OVERLAY {
        return Ok(());
    }
    let code = Code::new(BASE, src)?;
    for (pc, word) in [
        (0x801d21c0, 0x0c065807),
        (0x801d220c, 0x0c053959),
        (0x801d2324, 0x24040050),
        (0x801d2344, 0x0c0535b7),
        (STEP, 0x24050024),
        (0x801d234c, 0x0c0534a4),
        (0x801d240c, 0x0c05edbd),
        (0x801d2e54, 0x0c065807),
        (0x801d2ea0, 0x0c053959),
        (0x801d2f7c, 0x0c0535ae),
        (POSE, 0x24040007),
        (0x801d2f84, 0x0c0534a4),
        (0x801d3044, 0x0c05edbd),
        (0x801d393c, 0x00280010),
        (0x801d3940, 0x00300020),
        (0x801d3944, 0x00640030),
        (0x801d3948, 0x00780060),
        (0x801d40ac, 0),
    ] {
        if code.word(pc)? != word {
            return Err(invalid());
        }
    }
    r.graphics
        .choice(offset(STEP), Field::ParticleCursor, (0..=36).step_by(2));
    r.graphics.choice(offset(POSE), Field::ParticlePose, 0..8);
    r.pack = "particle-inputs-verified".into();
    Ok(())
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Effect {
    Scatter,
    Gather,
}

impl Effect {
    fn input(self, src: &[u8]) -> Result<(usize, u8, usize, u8)> {
        let step = bytes(src, offset(STEP), 4)?;
        let pose = bytes(src, offset(POSE), 4)?;
        if step[1..] != [0, 5, 0x24]
            || pose[1..] != [0, 4, 0x24]
            || step[0] > 36
            || step[0] & 1 != 0
            || pose[0] > 7
        {
            return Err(invalid());
        }
        Ok(match self {
            Self::Scatter => (1, 80, usize::from(step[0] / 2), 121),
            Self::Gather => (0, pose[0], 0, 122),
        })
    }

    pub fn party_frame(self, code: &[u8], bank: &[u8]) -> Result<SourceFrame> {
        let (root, selector, step, clut) = self.input(code)?;
        let doc = sprite_bank::decode(bank)?;
        let sheet = doc.roots.get(root).ok_or_else(invalid)?;
        let choice = sprite_bank::select_from(bank, sheet, selector, false)?;
        let program = &choice.program;
        let decoded = animation::decode(bank, program.offset, program.end)?;
        let cell_offset = decoded.start(step)?.cell_address();
        let cell = sheet
            .cells
            .iter()
            .find(|c| c.offset == cell_offset)
            .ok_or_else(invalid)?;
        let words = sheet.palettes.first().ok_or_else(invalid)?.words;
        let mut entity = vec![0; 0x60];
        entity[0x24..0x29].copy_from_slice(&[0x89, 0x1d, 128, clut, 2]);
        entity[0x2a] = choice.mirror_flag;
        entity[0x2e] = 128;
        entity[0x30] = 128;
        let ctx = SpriteFrameContext {
            root,
            image: choice.image_index.into(),
            palette: 0,
            palette_stage: None,
            cell_offset,
            entity,
            graph_type: 0,
            texture_origin: [832, 384],
            palette_origin: Clut::entity(2, clut, 0)?.origin,
            draw_mode: 0xe100009d,
            texture_window: 0xe2000000,
            part_order: (0..cell.parts.len()).collect(),
        };
        let mut frame = preview::sprite_cell(bank, sheet, &ctx, words)?;
        frame.origin_x = frame.origin_x.checked_sub(128).ok_or_else(invalid)?;
        frame.origin_y = frame.origin_y.checked_sub(128).ok_or_else(invalid)?;
        Ok(frame)
    }
}

#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub enum Capture {
    #[default]
    Initial,
    Actor,
}

fn check(page: &WordImage) -> Result<()> {
    if (page.width, page.height) != (192, 256) {
        return Err(invalid());
    }
    page.validate()
}

impl Capture {
    pub fn allocate(&mut self, page: &mut WordImage, free: bool, timer: u8) -> Result<u16> {
        check(page)?;
        if !free {
            return Ok(if timer == 0 { 256 } else { u16::from(timer) });
        }
        *self = Self::Actor;
        for row in page.words.chunks_mut(page.width) {
            row[..128].fill(0);
        }
        Ok(2)
    }

    pub fn draw(self, page: &mut WordImage, mut sprite: SourceFrame) -> Result<()> {
        if self != Self::Actor {
            return Err(invalid());
        }
        check(page)?;
        sprite.image.validate()?;
        sprite.origin_x = sprite.origin_x.checked_add(48).ok_or_else(invalid)?;
        sprite.origin_y = sprite.origin_y.checked_add(100).ok_or_else(invalid)?;
        paint(page, sprite);
        Ok(())
    }

    pub fn readback(self, page: &WordImage, centers: [[i16; 2]; 2]) -> Result<Vec<Pixel>> {
        check(page)?;
        let (x, y, width, height) = match self {
            Self::Initial => (16, 40, 32, 48),
            Self::Actor => (48, 100, 96, 120),
        };
        let mut pixels = Vec::new();
        for (row, src) in page.words.chunks(page.width).take(height).enumerate() {
            let [cx, cy] = centers[row / (height / 2)];
            for (col, &word) in src[..width].iter().enumerate() {
                if word != 0 {
                    pixels.push(Pixel {
                        position: [
                            cx.wrapping_add(col as i16 - x),
                            cy.wrapping_add(row as i16 - y),
                        ],
                        word,
                    });
                }
            }
        }
        Ok(pixels)
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Pixel {
    pub position: [i16; 2],
    pub word: u16,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Tile {
    pub position: [i16; 2],
    pub rgb: [u8; 3],
}

struct Particle {
    visible: bool,
    remaining: u8,
    velocity: [i16; 2],
    tile: Tile,
}

pub struct Burst {
    effect: Effect,
    particles: Vec<Particle>,
    ticks: u8,
}

impl Burst {
    pub fn new(effect: Effect, pixels: &[Pixel], mut random: impl FnMut() -> u32) -> Result<Self> {
        if pixels.len() > 96 * 120 {
            return Err(invalid());
        }
        let mut order: [bool; 16] = std::array::from_fn(|k| k & 1 != 0);
        let mut particles = Vec::with_capacity(pixels.len());
        for (i, &Pixel { mut position, word }) in pixels.iter().enumerate() {
            if word == 0 {
                return Err(invalid());
            }
            if i % 16 == 0 {
                for _ in 0..16 {
                    order.swap(random() as usize & 15, random() as usize & 15);
                }
            }
            let a = (random() & 15) as i16;
            let b = (random() & 15) as i16;
            let velocity = [a.max(b), -a.min(b)];
            let n = (random() & 30) as u8;
            let remaining = match effect {
                Effect::Scatter => 40 - n,
                Effect::Gather => {
                    for k in 0..2 {
                        position[k] = position[k].wrapping_add(velocity[k] * i16::from(n + 10));
                    }
                    n + 10
                }
            };
            let rgb = [0, 5, 10].map(|shift| (((word >> shift) & 31) << 3) as u8);
            particles.push(Particle {
                visible: order[i % 16],
                remaining,
                velocity,
                tile: Tile { position, rgb },
            });
        }
        Ok(Self {
            effect,
            particles,
            ticks: 80,
        })
    }
}

impl Iterator for Burst {
    type Item = Vec<Tile>;
    fn next(&mut self) -> Option<Vec<Tile>> {
        self.ticks = self.ticks.checked_sub(1)?;
        let mut tiles = Vec::new();
        for p in &mut self.particles {
            p.visible = !p.visible;
            if p.visible {
                continue;
            }
            let active = p.remaining != 0;
            p.remaining = p.remaining.saturating_sub(1);
            let sign = match self.effect {
                Effect::Gather if active => -1,
                Effect::Scatter if !active => 1,
                _ => 0,
            };
            for k in 0..2 {
                p.tile.position[k] = p.tile.position[k].wrapping_add(sign * p.velocity[k]);
            }
            tiles.push(p.tile);
        }
        Some(tiles)
    }
}

pub(crate) fn bind(records: &mut [Record], draws: &[usize], code: &[u8]) -> Result<()> {
    for (site, effect) in [(0x801d2a54, Effect::Scatter), (0x801d35a8, Effect::Gather)] {
        let n=draws.iter().copied().find(|&n|matches!(records[n].binding.as_deref(),
            Some(Binding::EffectPrimitive{site:s,opcode:0x68,source:PrimitiveSource::Untextured,..}) if *s==site)).ok_or_else(invalid)?;
        let (root, selector, step, _) = effect.input(code)?;
        let (member, slot, offset, why) = match effect {
            Effect::Scatter => (
                4,
                1,
                0x2523,
                "AREA174 action 21 calls DE 0A at 0x801F58F4. Root 1 takes 0x801D2344. The root-zero 0x4D branch cannot run for party member 4 here.",
            ),
            Effect::Gather => (
                2,
                2,
                0x2533,
                "AREA174 action 22 calls DE 13 at 0x801F5950. Controller 0xA3 waits for 0x80146864 == 0x29 before allocation. 0x801D2F7C selects step zero.",
            ),
        };
        let actor = records
            .iter()
            .find(|r| {
                r.offset == offset
                    && matches!(r.binding.as_deref(),
            Some(Binding::AreaParty{area:174,identifier:i,slot:s,..}) if (*i,*s)==(member,slot))
            })
            .ok_or_else(invalid)?;
        let mut links = vec![Dependency::verified("particle-actor", &actor.id, why)];
        let selectors = if effect == Effect::Scatter {
            80..=80
        } else {
            0..=7
        };
        for k in selectors {
            let pose=records.iter().find(|r|r.source==PARTY && matches!(r.binding.as_deref(),
                Some(Binding::FieldSelection{root:a,party_id:Some(i),selector:s,..}) if (*a,*i,*s)==(root,member,k))).ok_or_else(invalid)?;
            links.push(Dependency::verified(if k==selector{"particle-pose"}else{"particle-pose-option"},&pose.id,&format!(
                "SCENA15 0x801FE464 loads 7,4,2. GAME 0x801C1254 chooses PL247 root {root}, party slot {slot} and palette 0. Selector {k:#04x}, step {step}. SLUS 0x8014DC08 queues (832,384), outside the readback."
            )));
        }
        if effect == Effect::Scatter {
            for (at, id, pc, program) in [
                (0x24f0, 772, 0x801f571du32, 0x1a3e),
                (0x2501, 775, 0x801f57dc, 0x0f24),
            ] {
                let resident = records
                    .iter()
                    .find(|r| {
                        r.offset == at
                            && matches!(r.binding.as_deref(),
                    Some(Binding::AreaActor{area:174,sprite_id:i,..}) if *i==id)
                    })
                    .ok_or_else(invalid)?;
                let animation = records
                    .iter()
                    .find(|r| {
                        r.source == resident.source
                            && r.kind == "animation-program"
                            && r.offset == program
                    })
                    .ok_or_else(invalid)?;
                links.push(Dependency::verified("particle-actor",&resident.id,&format!("AREA174 DE 0A at {pc:#010x} passes resident {id} to controller 0xA1. Copy the current cell, page, mirror and CLUT. No party upload.")));
                links.push(Dependency::verified("particle-program",&animation.id,"Action opcode 0E selects this program before DE 0A. The cell depends on the actor clock."));
            }
        }
        links.push(Dependency::verified("particle-readback",&records[n].parent,
            "Controllers 0xA1/0xA3 share 0x801D40AC. On success clear 128 by 256 at (832,256), queue a clone centered at (48,100) and wait two ticks. The queue retains pointers, so use the last slot contents and completed draws. A full queue skips the actor. Allocation failure skips both writes and decrements the existing timer modulo 256. Row 0 reads 32 by 48 at startup. Row 1 reads 96 by 120 after any success. StoreImage at 0x801D240C or 0x801D3044 captures the current page, including intervening writers. Scan two halves into ten-byte rows at 0x800EA200. Skip zero words. Alternate visible particles over 80 ticks."));
        records[n].dependencies.extend(links);
    }
    Ok(())
}
