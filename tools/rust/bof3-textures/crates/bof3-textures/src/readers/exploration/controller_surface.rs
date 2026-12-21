use crate::{
    Error, Result,
    catalog::record::{Record, SurfaceRead},
    catalog::{Dependency, Resource},
    readers::combat::scene::{self, tag},
    readers::exploration::{
        area::{self, bytes, half},
        dispatch::Calls,
        vram::Pages,
    },
};
use std::collections::BTreeSet;

const BASE: usize = 0x2c00;

fn invalid() -> Error {
    Error::Invalid("invalid AREA controller surface selection".into())
}

fn word(data: &[u8], offset: usize) -> Result<u32> {
    Ok(u32::from_le_bytes(
        bytes(data, offset, 4)?.try_into().unwrap(),
    ))
}

fn grid(terrain: &[u8], x: usize, y: usize, wall: bool) -> Result<u32> {
    let header = bytes(terrain, 0, 2)?;
    let [w, h] = [usize::from(header[0]), usize::from(header[1])];
    if x >= w || y >= h {
        return Err(invalid());
    }
    let cells = 4 * half(terrain, 2)?;
    let record = half(terrain, cells + 2 * (y * w + x))? + usize::from(wall);
    word(terrain, cells + 4 * ((w * h).div_ceil(2) + record))
}

struct Source<'a> {
    code: &'a [u8],
    terrain: &'a [u8],
    x: usize,
    y: usize,
    argument: u8,
}

impl Source<'_> {
    fn byte(&self, pc: usize) -> Result<u32> {
        Ok(u32::from(bytes(self.code, pc - BASE, 1)?[0]))
    }
    fn half(&self, pc: usize) -> Result<u32> {
        Ok(half(self.code, pc - BASE)? as u32)
    }
    fn row(&self, pc: usize) -> Result<u32> {
        word(self.code, pc - BASE)
    }
    fn table(&self, pc: usize, n: usize, stride: usize) -> Result<Vec<u32>> {
        (0..n).map(|i| self.row(pc + i * stride)).collect()
    }
    fn interval(&self, limits: usize, base: usize) -> Result<Vec<u32>> {
        let row = limits + 2 * self.x;
        let a = self.byte(row)? as usize;
        let b = self.byte(row + 1)? as usize;
        if a >= b {
            return Err(invalid());
        }
        self.table(base + 8 * a, b - a, 8)
    }
    fn gate(&self, wall: bool) -> Result<Vec<u32>> {
        let at = 0x47f4 + 4 * self.x;
        let d = self.byte(at + 2)? as usize;
        let mut list = Vec::new();
        if wall {
            let x = self.byte(at)? as usize;
            let y = self.byte(at + 1)? as usize;
            for i in 0..2 {
                let (x, y) = if d == 0 {
                    (x + i, y + 1)
                } else {
                    (x + 1, y + i)
                };
                list.push(grid(self.terrain, x, y, true)?);
            }
        } else {
            for i in 0..6 {
                let pos = 0x4826 + d * 24 + i * 4;
                let tone = self.byte(0x4858 + self.byte(pos)? as usize)?;
                list.push(0x12000000 + (tone << 16) + self.byte(pos + 1)?);
            }
        }
        Ok(list)
    }
    fn fade(&self, clear: bool) -> Result<Vec<u32>> {
        let at = 0x47d4 + 4 * self.x;
        let [left, top, right, bottom]: [u8; 4] =
            bytes(self.code, at - BASE, 4)?.try_into().unwrap();
        let mut cells = Vec::new();
        for y in top..=bottom {
            for x in left..=right {
                let w = grid(self.terrain, x.into(), y.into(), false)?;
                if w != 0 {
                    cells.push(w & 0xff07ffff)
                }
            }
        }
        if cells.is_empty() {
            return Err(invalid());
        }
        if clear {
            return Ok(cells);
        }
        let mut out = Vec::new();
        for tick in 1u32..=18 {
            out.extend(cells.iter().map(|v| *v | (tick.min(16) << 19)));
        }
        Ok(out)
    }
    fn update(&self, pc: u16) -> Result<Vec<u32>> {
        let mut list = Vec::new();
        if pc == 0x2ea0 {
            for x in 17..=18 {
                list.push((grid(self.terrain, x, 97, false)? & !255) | (0xe6 + x as u32 - 17));
            }
        } else {
            for tick in (0..208).step_by(4) {
                let row = tick / 8;
                let slot = 3 * (tick / 4 % 2) + row % 3;
                let y = row + 71;
                if pc == 0x31e4 {
                    list.push(
                        (grid(self.terrain, 13, y, true)? & !255) | self.byte(0x2c04 + slot)?,
                    );
                } else {
                    for x in 14..=21 {
                        list.push(
                            (grid(self.terrain, x, y, false)? & !255)
                                | self.byte(0x2c0c + slot)?
                                | (x as u32 - 11),
                        );
                    }
                }
            }
        }
        Ok(list)
    }
    fn optional(&self, indices: usize, values: usize) -> Result<Vec<u32>> {
        let i = self.byte(indices + self.x)? as usize;
        if i == 0 {
            Ok(Vec::new())
        } else {
            Ok(vec![self.row(values + 4 * i)?])
        }
    }
    fn select(&self, area: u16, pc: u16) -> Result<(u16, Vec<u32>)> {
        let x = self.x;
        let flip = u32::from(self.y == 0) << 21;
        let pair = |v| vec![v | flip, (v + 1) | flip];
        let flag = |base| vec![base, base + 1 + x as u32, base + 5 + x as u32];
        Ok(match (area, pc) {
            (27, 0x35b8) => (0x34f8, vec![0x13500126, 0x13510125]),
            (41, 0x2ffc) => (0x2f2c, self.table(0x42d4, 2, 4)?),
            (41, 0x3164) => (0x3078, vec![0xbd5000f9]),
            (41, 0x3658) => (
                0x351c,
                (0..14).map(|n| 0xba009124 + ((13 - n) << 19)).collect(),
            ),
            (41, 0x381c) => (
                0x3748,
                (0..6)
                    .map(|n| Ok(0xbd500000 | self.byte(0x4370 + n)?))
                    .collect::<Result<_>>()?,
            ),
            (41, 0x39d8) => (0x3924, self.table(0x42d4, 2, 4)?),
            (42, 0x38d0) => (0x3800, vec![0xb600b100]),
            (48, 0x3cd0) => (
                0x3bb8,
                self.table(0x4df4, 16, 4)?
                    .into_iter()
                    .filter(|&w| w != 0)
                    .collect(),
            ),
            (77, 0x55d0) => (0x54ec, vec![0x21800133]),
            (82, 0x4678) => (0x451c, vec![0x1300900f, 0x1300980c]),
            (86, 0x3290) => (0x30f8, self.interval(0x367c, 0x36c4)?),
            (95, 0x3074) => (0x2f94, vec![0xb600b102]),
            (96, 0x3004) => (0x2f24, vec![0xb600b102]),
            (102, 0x3130) => (0x2ff8, vec![0xba009124]),
            (102, 0x38c8) => (0x3768, vec![0xba009124]),
            (103, 0x4df0) => {
                let mut list = Vec::new();
                for (slot, base) in [0x21800000, 0x25800000].into_iter().enumerate() {
                    for i in 0..16 {
                        let pos = 0x5998 + i * 8;
                        list.push(base | (self.byte(pos)? << 16) | self.byte(pos + 1 + slot)?);
                    }
                }
                (0x4ab0, list)
            }
            (106, 0x3190) => {
                let mut list = Vec::new();
                for n in 0..8 {
                    let i = self.byte(0x3f18 + n)? as usize;
                    let value = self.row(0x3f20 + i * 4)?;
                    let rate = i32::from(self.byte(0x3f30 + i)? as i8);
                    for j in 0..23 {
                        let change = self.byte(0x3e90 + j)? as i32 * rate;
                        list.push(value.wrapping_add(((change as u32) << 12) & 0xfff80000));
                    }
                }
                (0x302c, list)
            }
            (106, 0x337c) => (
                0x3280,
                (0..13)
                    .map(|i| Ok(0xbb009120 | (self.byte(0x3ed8 + i)? << 16)))
                    .collect::<Result<_>>()?,
            ),
            (108, 0x4268) => (
                0x4184,
                (0..109)
                    .step_by(8)
                    .map(|g| 0x25100100 + (g << 16))
                    .collect(),
            ),
            (111, 0x3398) => (0x32bc, vec![0x2378013d]),
            (112, 0x347c) => (0x32fc, self.interval(0x4250, 0x4298)?),
            (117, 0x3380) => (0x31cc, vec![0x25500123]),
            (117, 0x3aac) => (0x3a44, flag(0x275000f3)),
            (118, 0x3be0) => (
                0x389c,
                vec![0x26500000 | ((u32::from(x == 0) * 41) << 16) | self.half(0x514c + 2 * x)?],
            ),
            (118, 0x4898) => (0x4830, flag(0x285000f3)),
            (119, 0x3558) => (0x33a4, vec![0x25500127]),
            (120, 0x428c) => (0x411c, (0xbf009111..=0xbf009116).collect()),
            (135, 0x3dbc) => (0x3d04, vec![0x23500125]),
            (135, 0x3e74) => (0x3de4, vec![0x23800126]),
            (139, 0x42b0) => (0x4008, vec![0x01500000 | self.half(0x4460 + x * 2)? | flip]),
            (140, 0x32a8) => (0x30bc, vec![0x01780119]),
            (140, 0x374c) => (0, self.gate(true)?),
            (140, 0x3bec) => (0x3a34, self.gate(false)?),
            (141, 0x2e74 | 0x3178) => (0, self.fade(pc == 0x2e74)?),
            (147, 0x33bc) => (0x3238, pair(0x14500000 | self.half(0x35b0 + 2 * x)?)),
            (147, 0x3540) => (0x3418, self.optional(0x35d0, 0x35d8)?),
            (148, 0x3428) => (0x32ac, pair(self.row(0x4ff0 + 4 * x)?)),
            (148, 0x358c) => (0x3484, self.optional(0x5010, 0x5018)?),
            (148, 0x392c) => (0x3808, self.table(0x5080, 9, 4)?),
            (157, 0x3408) => (
                0x3180,
                vec![0x01500117 | (u32::from(self.y & 1 == 0) << 21) | ((self.y as u32 & 2) << 15)],
            ),
            (158, 0x33ec) => (0x3140, vec![0x0150010f | flip | (flip >> 5)]),
            (160 | 162..=165, 0x33e4) => (0x3140, vec![0x0150010f | flip]),
            (161, 0x33f0) | (166, 0x33e4) => (0x3140, vec![0x0151010f | flip]),
            (167, 0x3580) => (0x32ec, pair(self.row(0x4a70 + 4 * x)?)),
            (167, 0x3c80) => (
                0x3bc4,
                vec![
                    0xbb509100
                        | u32::from(
                            self.argument
                                .checked_sub(75)
                                .filter(|&v| v <= 1)
                                .ok_or_else(invalid)?,
                        ),
                ],
            ),
            (168, 0x3d0c) => (0x3a78, pair(self.row(0x4b68 + 4 * x)?)),
            (168, 0x4468) => (0x43fc, vec![0x28709126, 0x28709127]),
            (169, 0x33c0) => (0x3238, pair(0x1251010b)),
            (170, 0x44ac) => (0x420c, pair(0x25510126)),
            (170, 0x48ec) => (0x4734, self.table(0x58c8, 2, 4)?),
            (171, 0x338c) => {
                let base = 0x0169012f | (self.byte(0x3f78 + x)? << 24);
                (0x3138, vec![base, base + 1])
            }
            (173, 0x2ea0 | 0x31e4 | 0x32dc) => (0, self.update(pc)?),
            (173, 0x3b0c) => (0x39e4, self.table(0x4f24, self.byte(0x52ed)? as usize, 20)?),
            (173, 0x41f8) => (0x40d8, self.table(0x5358 + 24 * x, 6, 4)?),
            (173, 0x4868) => (0x469c, vec![0x0179011d, 0x0179011c]),
            (174, 0x3c34) => (0x3ab8, pair(self.row(0x4fd8 + 4 * x)?)),
            (199, 0x3550 | 0x3628) => {
                let slot = usize::from(pc == 0x3628);
                let a = 0x25808000 + self.byte(0x4544 + slot)?;
                let b = 0x25808000 + self.byte(0x4546 + slot)?;
                (
                    if slot == 0 { 0x34ec } else { 0x35c4 },
                    vec![a, a + 1, b, b + 1],
                )
            }
            _ => return Err(invalid()),
        })
    }
}

fn condition(area: u16, site: u16) -> &'static str {
    match (area, site) {
        (41, 0x3658) => "The 14 updates add (13-counter)<<19 to 0xBA009124.",
        (48, _) => {
            "Read eight pairs on the selected parity. Zero skips the draw. For a zero intensity field, add 80+((phase>>5)&56)."
        }
        (82, _) => {
            "The first flagged call uses index 15 then clears the flag. Subsequent calls take paired UV 12. Round the height, after the oscillation above 64, down to a multiple of eight."
        }
        (42 | 95 | 96, _) => "OR the caller's fading intensity into bits 19..23.",
        (102, _) => "The particle age and slot change bits 19..23 only.",
        (103, _) => {
            "Slots 0 and 1 read columns 5 and 6 of the 16 rows at 0x801F5994. Apply the current frame and scroll copies first."
        }
        (106, 0x3190) => {
            "Each four-byte run indexes 0x801F3F20. Add the signed per-tile rate times the envelope, shifted by 12 and masked with 0xFFF80000."
        }
        (117, 0x3aac) | (118, 0x4898) => {
            "Use the base, or base + 1 + initial X + 4 * flag from 0x8015B5D4."
        }
        (120, _) => {
            "Counter 0..11 selects counter/2 and (counter/2+2)%6. The caller supplies intensity."
        }
        (140, 0x374c) => {
            "Check both adjacent cells along the selected axis. Reuse a wall link or allocate and initialize the packet pair if absent."
        }
        (141, 0x2e74) => {
            "Clear intensity in the inclusive rectangle at 0x801F47D4 + 4*X. Refresh both packets when 0x801558F0 returns a live cell. Grid index zero has no packet."
        }
        (141, 0x3178) => {
            "Wait for bit 20 at 0x80144EF8, byte 0x8014933B equal to one, or bit 122, 123 or 124 at 0x80144F28 according to initial X 0..4. On ticks 1..18, write intensity 8*min(tick,16) and refresh only the current buffer at 0x80143D44 for live cells."
        }
        (147, 0x3540) | (148, 0x358c) => "Index zero skips the extra draw.",
        (173, 0x2ea0) => {
            "After the first band copy update the two floor words at (17,97) and (18,97)."
        }
        (173, 0x31e4 | 0x32dc) => {
            "Over 208 ticks use row 71+tick/8 and phase (tick/4)&1. Write wall X 13 and floor X 14..21. A zero result at 0x801558F0 skips the packet update."
        }
        (199, _) => {
            "Each of two 32-particle runs alternates between adjacent indices using the low bit at 0x801F54D2 plus the base byte at 0x801F4544."
        }
        _ => "Apply the initializer arguments and the recorded branches before submission.",
    }
}

pub(crate) struct Input<'a> {
    pub area: u16,
    pub code: &'a [u8],
    pub position: [u8; 2],
    pub argument: u8,
}

pub(crate) struct Draws {
    pub count: usize,
    pub reads: Vec<SurfaceRead>,
    pub views: Vec<(u32, area::View)>,
}

impl Input<'_> {
    pub(crate) fn bind(
        self,
        calls: &Calls,
        terrain: &[u8],
        resources: &[Resource],
        r: &mut Record,
    ) -> Result<Draws> {
        let source = Source {
            code: self.code,
            terrain,
            x: usize::from(self.position[0]),
            y: usize::from(self.position[1]),
            argument: self.argument,
        };
        let mut words = BTreeSet::new();
        let mut count = 0;
        let mut reads = Vec::new();
        for c in calls.external.iter().filter(|c| c.target == 0x80155560) {
            let site = c.site as u16;
            if c.site >> 16 != 0x801f {
                return Err(invalid());
            }
            let (packet, choices) = source.select(self.area, site)?;
            let destination = if self.area == 141 && site == 0x3178 {
                "current packet".to_owned()
            } else if packet == 0 {
                "existing packet pair".to_owned()
            } else {
                let constructor = 0x801f0000 | u32::from(packet);
                if !calls
                    .external
                    .iter()
                    .any(|p| p.site == constructor && p.target == 0x8017a9b8)
                {
                    return Err(invalid());
                }
                count += 1;
                format!("FT4 at {constructor:#010x}")
            };
            let detail = if choices.is_empty() {
                "skipped".into()
            } else {
                format!("{} selections", choices.len())
            };
            r.evidence.push(format!(
                "{:#010x} to SLUS 0x80155560 for {destination}, {detail}. {}",
                c.site,
                condition(self.area, site)
            ));
            words.extend(choices.iter().copied());
            reads.push(SurfaceRead {
                site: c.site,
                constructor: (packet != 0).then_some(0x801f0000 | u32::from(packet)),
                words: choices,
            });
        }
        let mut views = Vec::new();
        let pages = Pages::new(resources)?;
        let mut owners = BTreeSet::new();
        for w in words {
            let v = area::resolve(terrain, w)?;
            let [texture, palette] =
                scene::surface_sources(&pages, v.normal_page, v.alternate_page, v.clut)?;
            owners.insert(("texture-source", texture));
            owners.insert(("palette", palette));
            views.push((w, v));
        }
        for (kind, index) in owners {
            r.dependencies.push(Dependency::verified(kind,&resources[index].id,
   "The local surface words select these AREA pages and staged CLUTs. Apply admitted transfers before sampling. Intensity changes leave the indexed texels and UVs intact."));
        }
        if !views.is_empty() {
            tag(&mut r.categories, "area-terrain");
        }
        Ok(Draws {
            count,
            views,
            reads,
        })
    }
}

pub(crate) fn inspect(area: u16, parent: &mut Resource, code: &[u8]) -> Result<()> {
    let mut index = |start: usize, count: usize, stride: usize, width: usize| -> Result<()> {
        let mut groups = std::collections::BTreeMap::<u32, Vec<(usize, u16)>>::new();
        for i in 0..count {
            let at = start - BASE + i * stride;
            let key = match width {
                4 => word(code, at)?,
                2 => half(code, at)? as u32,
                1 => u32::from(bytes(code, at, 1)?[0]),
                _ => return Err(invalid()),
            };
            if width == 4 && key == 0 {
                continue;
            }
            groups
                .entry(key & 0xff00ff00)
                .or_default()
                .push((at, u16::from(key as u8)));
        }
        for group in groups.values() {
            for &(at, _) in group {
                parent.graphics.choice(
                    at,
                    crate::readers::combat::graphics::Field::SurfaceIndex,
                    group.iter().map(|&(_, value)| value),
                );
            }
        }
        Ok(())
    };
    match area {
        41 => {
            index(0x42d4, 2, 4, 4)?;
            index(0x4370, 6, 1, 1)?;
        }
        48 => index(0x4df4, 16, 4, 4)?,
        86 => index(0x36c4, 58, 8, 4)?,
        103 => {
            index(0x5999, 16, 8, 1)?;
            index(0x599a, 16, 8, 1)?;
        }
        106 => index(0x3f18, 8, 1, 1)?,
        112 => index(0x4298, 89, 8, 4)?,
        118 => index(0x514c, 7, 2, 2)?,
        140 => index(0x4827, 12, 4, 1)?,
        147 => index(0x35b0, 8, 2, 2)?,
        148 => {
            index(0x4ff0, 5, 4, 4)?;
            index(0x5080, 9, 4, 4)?;
        }
        167 => index(0x4a70, 4, 4, 4)?,
        168 => index(0x4b68, 5, 4, 4)?,
        173 => {
            index(0x2c04, 6, 1, 1)?;
            index(0x2c0c, 6, 1, 1)?;
            index(0x4f24, 49, 20, 4)?;
            index(0x5358, 12, 4, 4)?;
        }
        199 => index(0x4544, 4, 1, 1)?,
        _ => {}
    }
    Ok(())
}
