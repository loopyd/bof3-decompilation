use crate::{
    Error, Result,
    area::{bytes, half},
    catalog::{Dependency, Resource},
    composition::SourceFrame,
    dispatch::Code,
    environment::wave,
    generated::{ScreenCopy, paint, sine, sine_table},
    graphics::Field,
    png::WordImage,
    record::{Binding, PrimitiveSource, Record},
};

const BASE: u32 = 0x801f6c00;
const STRIP: u32 = 0x801f829c;
const FAN: u32 = 0x801f8624;
const GHOST: u32 = 0x801f8148;

fn invalid() -> Error {
    Error::Invalid("unqualified scenario page or packet".into())
}

fn light(code: &[u8], pc: u32) -> Result<u8> {
    let instruction = bytes(code, (pc - BASE) as usize, 4)?;
    if instruction[1..] != [0, if pc == GHOST { 3 } else { 22 }, 0x24] {
        return Err(invalid());
    }
    Ok(instruction[0])
}

pub(crate) fn inspect(parent: &mut Resource, source: &[u8], n: u8) -> Result<()> {
    let (sites, params): (&[_], &[_]) = match n {
        8 => (
            &[
                (0x801f8170, 0x8017abdc),
                (0x801f81c0, 0x8017abdc),
                (0x801f859c, 0x801f8108),
                (0x801f7714, 0x801f8108),
                (0x801f85d8, 0x801f823c),
            ],
            &[(STRIP, Field::StripLight, 96), (FAN, Field::FanLight, 96)],
        ),
        15 => (
            &[
                (0x801f7bf4, 0x8017c1e4),
                (0x801f7c10, 0x8017aa6c),
                (0x801f7e14, 0x801f7ffc),
                (0x801f7e94, 0x801f81d8),
                (0x801f7fbc, 0x801f81d8),
            ],
            &[(GHOST, Field::GhostLight, 144)],
        ),
        _ => return Ok(()),
    };
    let code = Code::new(BASE, source)?;
    for &(site, target) in sites {
        if code.word(site)? != 0x0c000000 | ((target & 0x0fffffff) >> 2) {
            return Err(invalid());
        }
    }
    for &(pc, field, value) in params {
        if light(source, pc)? != value {
            return Err(invalid());
        }
        parent.graphics.choice((pc - BASE) as usize, field, 0..=255);
    }
    parent.pack = "scene-lighting-verified".into();
    Ok(())
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Vertex {
    pub xy: [i16; 2],
    pub uv: [u8; 2],
    pub rgb: [u8; 3],
}

#[derive(Debug, PartialEq, Eq)]
pub struct Draw {
    pub copies: Option<[ScreenCopy; 2]>,
    pub quads: Vec<[Vertex; 4]>,
}

fn split([x, y]: [i16; 2], buffer: u8) -> Result<[ScreenCopy; 2]> {
    if buffer > 1 {
        return Err(invalid());
    }
    Ok(std::array::from_fn(|i| ScreenCopy {
        from: [
            (x as usize).wrapping_add(64 * i).wrapping_sub(64) & 1023,
            (y as usize)
                .wrapping_add(240 * usize::from(buffer))
                .wrapping_sub(64)
                & 511,
        ],
        to: [832, 256 + 128 * i],
        extent: [64, 128],
    }))
}

fn root(slus: &[u8], value: u32) -> Result<i32> {
    if value == 0 {
        return Ok(0);
    }
    let e = value.leading_zeros() & !1;
    let index = if e >= 24 {
        value << (e - 24)
    } else {
        value >> (24 - e)
    };
    let start = 0x800 + 0x801862d8 - 0x80096800;
    let mantissa = half(slus, start + 2 * (index as usize - 64))?;
    if !(4096..8192).contains(&mantissa) {
        return Err(invalid());
    }
    Ok(((mantissa << ((31 - e) >> 1)) >> 12) as i32)
}

struct Row {
    x: i32,
    y: i32,
    width: i32,
    u: i32,
    v: i32,
    span: i32,
}

fn pair(quads: &mut Vec<[Vertex; 4]>, rows: [Row; 2], shade: u8) {
    for side in 0..=1 {
        quads.push(std::array::from_fn(|i| {
            let row = &rows[i / 2];
            let edge = i % 2 == side;
            let sign = if !edge {
                0
            } else if side == 0 {
                -1
            } else {
                1
            };
            Vertex {
                xy: [(row.x + sign * row.width) as i16, row.y as i16],
                uv: [
                    (if side == 0 { row.u } else { 0 } + sign * row.span) as u8,
                    (row.v + 128 * side as i32) as u8,
                ],
                rgb: if !edge {
                    [shade; 3]
                } else if side == 0 {
                    [64, 64, 128]
                } else {
                    [128, 64, 64]
                },
            }
        }));
    }
}

#[derive(Clone, Debug)]
pub struct Ripple {
    state: u8,
    ticks: u8,
    center: [i16; 2],
    phase: u16,
    history: [u16; 64],
}

impl Ripple {
    pub fn start(entry: u8, random: &[u8]) -> Result<Self> {
        if !matches!(entry, 0 | 6 | 10) || random.len() != if entry == 10 { 0 } else { 64 } {
            return Err(invalid());
        }
        let mut r = Self {
            state: if entry == 10 { 10 } else { entry + 1 },
            ticks: 0,
            center: [0; 2],
            phase: 0,
            history: [0; 64],
        };
        for &delta in random {
            r.phase = r.phase.wrapping_add(u16::from(delta));
            r.shift();
        }
        Ok(r)
    }
    fn shift(&mut self) {
        self.history.copy_within(..63, 1);
        self.history[0] = self.phase;
    }
    fn strips(
        &self,
        draw: &mut Draw,
        code: &[u8],
        slus: &[u8],
        radius: i32,
        amp: i32,
    ) -> Result<()> {
        let table = sine_table(slus)?;
        let shade = light(code, STRIP)?;
        let [x, y] = self.center.map(i32::from);
        for i in 0..radius * 2 {
            let dy = i - radius;
            let w = root(slus, (radius * radius - (dy + 1).pow(2)) as u32)?;
            let dx = (amp * sine(table, i32::from(self.history[i as usize]))) >> 12;
            pair(
                &mut draw.quads,
                [0, 1].map(|k| Row {
                    x: x + dx,
                    y: y + dy + k,
                    width: w,
                    u: 64,
                    v: 64 + dy + k,
                    span: w,
                }),
                shade,
            )
        }
        Ok(())
    }
    fn fan(&self, draw: &mut Draw, code: &[u8], radius: i32) -> Result<()> {
        let shade = light(code, FAN)?;
        let [x, y] = self.center.map(i32::from);
        for i in 24..40 {
            pair(
                &mut draw.quads,
                [i, i + 1].map(|k| {
                    let (c, s) = (wave(k + 8), wave(k));
                    Row {
                        x,
                        y: y + ((radius * s) >> 12),
                        width: (radius * c) >> 12,
                        u: 63,
                        v: 64 + (s >> 7),
                        span: c >> 7,
                    }
                }),
                shade,
            )
        }
        Ok(())
    }
    pub fn state(&self) -> Option<u8> {
        (self.state != 255).then_some(self.state)
    }

    pub fn step(
        &mut self,
        code: &[u8],
        slus: &[u8],
        center: [i16; 2],
        buffer: u8,
        random: u8,
        signal: u16,
    ) -> Result<Option<Draw>> {
        let mut draw = Draw {
            copies: None,
            quads: vec![],
        };
        let tick = i32::from(self.ticks);
        let (count, next) = match self.state {
            1 | 2 | 3 | 7 | 8 => {
                self.center = center;
                draw.copies = Some(split(center, buffer)?);
                self.shift();
                let (radius, amp) = match self.state {
                    1 | 7 => (tick, (tick + 3) / 4),
                    3 => (32, 8 - (tick + 3) / 4),
                    _ => (32, 8),
                };
                self.strips(&mut draw, code, slus, radius, amp)?;
                self.phase = self.phase.wrapping_add(u16::from(random));
                if matches!(self.state, 2 | 8) {
                    if signal != 11 {
                        return Ok(Some(draw));
                    }
                    (1, self.state + 1)
                } else {
                    (32, self.state + 1)
                }
            }
            4 => {
                self.fan(&mut draw, code, 32 - (tick + 3) / 4)?;
                (64, 5)
            }
            5 => {
                self.fan(&mut draw, code, 16 * (tick + 1))?;
                (20, 255)
            }
            9 => {
                self.fan(&mut draw, code, 32 - tick)?;
                (32, 255)
            }
            10 => {
                self.center = center;
                draw.copies = Some(split(center, buffer)?);
                self.fan(&mut draw, code, 320)?;
                (1, 11)
            }
            11 => {
                self.fan(&mut draw, code, 320 - 16 * tick)?;
                (20, 255)
            }
            _ => return Ok(None),
        };
        self.ticks += 1;
        if self.ticks == count {
            self.ticks = 0;
            self.state = next;
        }
        Ok(Some(draw))
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum GhostLight {
    Pulse(u8),
    FadeIn(u8),
    FadeOut(u8),
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Ghost {
    left: usize,
}

impl Ghost {
    pub fn new(area: u16, actor: u8) -> Result<Self> {
        if actor >= 30 {
            return Err(invalid());
        }
        let left = match area {
            173 => 0,
            174 => 24 * usize::from(actor),
            _ => return Err(invalid()),
        };
        Ok(Self { left })
    }
    pub fn clear(self, page: &mut WordImage) -> Result<()> {
        Self::check(page)?;
        if self.left < 192 {
            for y in 128..176 {
                let i = y * 192 + self.left;
                page.words[i..i + 24].fill(0);
            }
        }
        Ok(())
    }
    fn check(page: &WordImage) -> Result<()> {
        if (page.width, page.height) != (192, 256) {
            return Err(invalid());
        }
        page.validate()
    }
    pub fn actor(self, page: &mut WordImage, mut frame: SourceFrame) -> Result<()> {
        Self::check(page)?;
        frame.image.validate()?;
        frame.origin_x = frame
            .origin_x
            .checked_add(self.left as i16 + 12)
            .ok_or_else(invalid)?;
        frame.origin_y = frame.origin_y.checked_add(165).ok_or_else(invalid)?;
        paint(page, frame);
        Ok(())
    }
    pub fn quad(
        self,
        code: &[u8],
        slus: &[u8],
        center: [i16; 2],
        mode: GhostLight,
    ) -> Result<[Vertex; 4]> {
        let [x, y] = center;
        let [a, b, c] = match mode {
            GhostLight::Pulse(phase) => {
                let table = sine_table(slus)?;
                let p = i32::from(phase.wrapping_add(8)) * 16;
                let green = |k| [0, (32 + (sine(table, p + k) >> 7)) as u8, 0];
                [[light(code, GHOST)?; 3], green(0), green(1024)]
            }
            GhostLight::FadeIn(t) | GhostLight::FadeOut(t) if t < 56 => {
                let (top, bottom) = if matches!(mode, GhostLight::FadeIn(_)) {
                    (2 * t + 2, (t + 1).min(48))
                } else {
                    (110 - 2 * t, 47u8.saturating_sub(t))
                };
                [[top; 3], [bottom; 3], [bottom; 3]]
            }
            _ => return Err(invalid()),
        };
        Ok(std::array::from_fn(|i| {
            let dx = 24 * (i % 2) as i16;
            let dy = 48 * (i / 2) as i16;
            Vertex {
                xy: [x.wrapping_add(dx - 12), y.wrapping_add(dy - 37)],
                uv: [(self.left + dx as usize) as u8, (128 + dy) as u8],
                rgb: [a, a, b, c][i],
            }
        }))
    }
}
pub(crate) fn associate(resources: &[Resource], records: &mut [Record]) -> Result<()> {
    let exe = resources
        .iter()
        .find(|r| r.source == crate::sources::RELEASE)
        .ok_or_else(invalid)?;
    let game = resources
        .iter()
        .find(|r| r.source == "BIN/ETC/GAME.EMI" && r.entry == Some(0))
        .ok_or_else(invalid)?;
    let mut actors = Vec::new();
    for (area, offsets) in [
        (173, &[0x27d9, 0x27eb][..]),
        (174, &[0x2415, 0x2426, 0x243a, 0x244f, 0x262a]),
    ] {
        for &offset in offsets {
            let r = records
                .iter()
                .find(|r| {
                    r.offset == offset
                        && matches!(
                            r.binding.as_deref(),
                            Some(Binding::AreaActor{area:a,handler:0,sprite_id:756,..}) if *a==area
                        )
                })
                .ok_or_else(invalid)?;
            let route = if area == 173 {
                "AREA173 events 7 and 8 call 0x801F4ADC or 0x801F4BB0 via opcode 03. Both use (12,165)."
            } else {
                "AREA174 events 3..5 use 0x801F3D78 or 0x801F3E68 at (12+24*actor index,165). Callback 0x801F3F4C can start the fade out."
            };
            actors.push(Dependency::verified("offscreen-actor", &r.id, route));
        }
    }
    let mut seen = std::collections::BTreeSet::new();
    for r in records {
        let Some(Binding::EffectPrimitive {
            site,
            constructor: 0x8017a9e0,
            opcode: 0x3c,
            source:
                PrimitiveSource::ScenePage {
                    position: Some([832, 256]),
                    bits: 16,
                    blend,
                    clut: None,
                },
        }) = r.binding.as_deref()
        else {
            continue;
        };
        if site.checked_sub(BASE).map(|n| n as usize) != Some(r.offset) || !seen.insert(*site) {
            return Err(invalid());
        }
        let mut links = Vec::new();
        let reason = match (r.source.as_str(), *site, *blend) {
            ("BIN/SCENARIO/SCENA08.EMI", 0x801f8328 | 0x801f8428 | 0x801f8644 | 0x801f87c4, 0) => {
                for (source, route) in [
                    (
                        "BIN/WORLD00/AREA034.EMI",
                        "Event 6 at 0x801F2F74 calls DE 01 via 0x801AAA9C. Callback 0x801F2D1C installs state 6.",
                    ),
                    (
                        "BIN/WORLD02/AREA108.EMI",
                        "Actor script 22 at 0x801F5D08 calls DE 0B for state 10. CA 04 installs interaction callback 0x801F4414. On action 2, selector 12 at 0x801C84EC runs the area sequence. 0x801F55D0 sets scenario state 3. SCENA08 0x801FB404 installs state 0.",
                    ),
                ] {
                    let init = resources
                        .iter()
                        .find(|r| r.source == source && r.kind == "area-initializer")
                        .ok_or_else(invalid)?;
                    links.push(Dependency::verified("area-script", &init.id, route));
                }
                links.push(Dependency::verified("copy-order",&exe.id,"SLUS 0x8017ABDC builds GP0(80h). Bucket 2 appends both copies before GT4 via 0x8014E5A0. Preserve wrap and 16-bit words including STP. U=64 lies outside the 64-word destination. Read previous VRAM there and apply intervening writes before each fan."));
                links.push(Dependency::verified("effect-selector",&game.id,"GAME 0x8019A15C slot 0x51 dispatches SCENA08 0x801F707C. Initial states 0,6,10 select the routes at 0x801FE8A0. No allocation means no copy."));
                "0x801F8170 and 0x801F81C0 copy 64x128 each from (cx-64 or cx,cy-64+240*buffer) to (832,256 or 384). States 1..3 and 7..8 refresh before strips. States 4,5,9 reuse the last copy. State 10 copies once before its fan and state 11 reuses it."
            }
            ("BIN/SCENARIO/SCENA15.EMI", 0x801f8040 | 0x801f8214, 1) => {
                links.extend_from_slice(&actors);
                links.push(Dependency::verified("effect-selector",&game.id,"0x801A9310 calls the area callback. Allocation failure skips 0x9D. GAME 0x801991F8 queues actor references before controller dispatch. 0x801F83AC sets the position before consumption at 0x80199218."));
                links.push(Dependency::verified("copy-order",&exe.id,"Actor flag +24 bit 3 redirects through 0x8014C64C. Add 832 to X and 16+240*(buffer XOR 1) to Y before draw offset 240*buffer. Bucket 7 precedes 6. 0x8014BE6C orders by depth. Apply the actual preceding draws, retaining uncovered words on clip, queue failure or transparent texels."));
                "0x801F7AEC skips modes 1 and 3. Otherwise clear 24x48 at (832+x-12,384) once in the 192x256 scissor, then use the actor at (832+x,421). 0x801F8040 pulses and 0x801F8214 fades. Both sample (x-12,128)..(x+12,176) on page 0x13D, without a CLUT."
            }
            _ => return Err(invalid()),
        };
        links.push(Dependency::verified(
            "direct-color-source",
            &r.parent,
            reason,
        ));
        Dependency::resolve(&mut r.dependencies, links, &r.id)?;
        r.pack = "scene-inputs-verified".into();
        r.evidence_status = "consumer-qualified".into();
    }
    if seen.len() != 6 {
        return Err(invalid());
    }
    Ok(())
}
