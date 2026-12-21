use crate::{
    Error, Result,
    area::{bytes, half},
    catalog::{Dependency, Resource},
    composition::SampleState,
    dispatch::Calls,
    graphics::Field,
    record::Record,
    scene::tag,
    vram::Pages,
};

const BASE: usize = 0x2c00;

fn invalid() -> Error {
    Error::Invalid("unqualified AREA packet or palette".into())
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Texture {
    pub page: u16,
    pub clut: u16,
    pub window: Option<[i16; 4]>,
}
impl Texture {
    pub fn sampling(self) -> Result<SampleState> {
        Ok(
            SampleState::from_commands(0xe1000000 | u32::from(self.page), 0xe2000000)?
                .with_window(self.window),
        )
    }
    fn colors(self) -> usize {
        if self.page & 128 == 0 { 16 } else { 256 }
    }
}

struct Packet {
    site: u16,
    immediate: u16,
    texture: Texture,
}

const fn packet(
    site: u16,
    immediate: u16,
    page: u16,
    clut: u16,
    window: Option<[i16; 4]>,
) -> Packet {
    Packet {
        site,
        immediate,
        texture: Texture { page, clut, window },
    }
}

const RING: Option<[i16; 4]> = Some([0, 0, 64, 64]);

fn packets(area: u16) -> &'static [Packet] {
    const TABLE: &[(u16, &[Packet])] = &[
        (37, &[packet(0x2e6c, 0x2ef4, 0x1b, 0x78cf, None)]),
        (47, &[packet(0x35ac, 0x3648, 0x1b, 0x78cf, None)]),
        (
            60,
            &[
                packet(0x2d34, 0x2dd0, 0x95, 0x7900, Some([224, 0, 32, 32])),
                packet(0x2e6c, 0x2f08, 0x99, 0x7980, None),
            ],
        ),
        (
            75,
            &[packet(
                0x2f08,
                0x2ff8,
                0x3b,
                0x78cd,
                Some([208, 64, 16, 16]),
            )],
        ),
        (
            105,
            &[packet(0x2e6c, 0x2ebc, 0x7b, 0x78c6, Some([96, 16, 16, 16]))],
        ),
        (
            119,
            &[
                packet(0x3704, 0x387c, 0x3b, 0x78ca, None),
                packet(0x395c, 0x3a74, 0x3b, 0x78ca, None),
            ],
        ),
        (
            189,
            &[
                packet(0x38a8, 0x3944, 0x95, 0x7900, Some([32, 0, 32, 32])),
                packet(0x3c7c, 0, 0xb7, 0x7980, None),
                packet(0x418c, 0x4214, 0xd7, 0x7a00, None),
                packet(0x426c, 0, 0xb7, 0x7980, None),
            ],
        ),
        (
            196,
            &[
                packet(0x30dc, 0x3314, 0xd5, 0x7940, None),
                packet(0x33dc, 0x3480, 0xb5, 0x7900, None),
                packet(0x3678, 0x37a8, 0x3b, 0x78ca, None),
                packet(0x3a30, 0x3b38, 0x7b, 0x78c0, RING),
                packet(0x3b4c, 0x3c54, 0x7b, 0x78c0, RING),
                packet(0x3c68, 0x3d70, 0x7b, 0x78c0, RING),
                packet(0x3d84, 0x3e8c, 0x7b, 0x78c0, RING),
            ],
        ),
        (197, &[packet(0x384c, 0x3964, 0x3b, 0x78ca, None)]),
        (
            199,
            &[
                packet(0x2f2c, 0x2fbc, 0x99, 0x79c0, Some([16, 0, 16, 16])),
                packet(0x2fd0, 0x3068, 0x99, 0x79c0, Some([16, 0, 16, 16])),
                packet(0x3100, 0, 0x95, 0x7940, None),
                packet(0x4164, 0x427c, 0x7b, 0x78c0, RING),
                packet(0x4290, 0x43a0, 0x7b, 0x78c0, RING),
            ],
        ),
    ];
    TABLE
        .iter()
        .find(|(i, _)| *i == area)
        .map_or(&[], |(_, list)| *list)
}
fn offset(v: u16) -> usize {
    usize::from(v) - BASE
}

impl Packet {
    fn count(&self, area: u16) -> u8 {
        match (area, self.immediate) {
            (189, 0) => 2,
            (199, 0) => 8,
            _ => 1,
        }
    }
    fn select(&self, area: u16, code: &[u8], choice: u8) -> Result<Texture> {
        if choice >= self.count(area) {
            return Err(invalid());
        }
        let mut v = self.texture;
        if area == 199 && self.immediate == 0 {
            let n = bytes(code, 0x44dc - BASE + usize::from(choice) * 14, 1)?[0];
            if !matches!(n, 1 | 2) {
                return Err(invalid());
            }
            v.page += 2 * u16::from(n);
            v.clut += 64 * u16::from(n);
        } else if self.immediate == 0 {
            v.clut += 64 * u16::from(choice);
        } else {
            let at = offset(self.immediate);
            let c = half(code, at)? as u16;
            if area == 75 {
                if c > 240 || c & 15 != 0 {
                    return Err(invalid());
                }
                v.clut = 0x78c0 | c >> 4;
            } else {
                if (v.colors() == 16 && c & !15 != 0x78c0)
                    || (v.colors() == 256 && (c & 63 != 0 || !(484..=495).contains(&(c >> 6))))
                {
                    return Err(invalid());
                }
                v.clut = c;
            }
        }
        Ok(v)
    }
}

pub fn direct(area: u16, code: &[u8], pc: u32, choice: u8) -> Result<Texture> {
    let p = packets(area)
        .iter()
        .find(|p| pc == 0x801f0000 | u32::from(p.site))
        .ok_or_else(invalid)?;
    let word = bytes(code, offset(p.site), 4)?;
    let constructor: u32 = match (area, p.site) {
        (37 | 47, _) | (196, 0x30dc | 0x33dc) => 0x8017a9e0,
        _ => 0x8017a9b8,
    };
    if word != (0x0c000000 | (constructor >> 2 & 0x03ffffff)).to_le_bytes() {
        return Err(invalid());
    }
    p.select(area, code, choice)
}

pub(crate) fn inspect(
    area: u16,
    code: &[u8],
    resources: &mut [Resource],
    index: usize,
) -> Result<()> {
    if packets(area).is_empty() {
        return Ok(());
    }
    let pages = Pages::new(resources)?;
    for p in packets(area) {
        let pc = 0x801f0000 | u32::from(p.site);
        for choice in 0..p.count(area) {
            let t = direct(area, code, pc, choice)?;
            if pages.page(t.page).is_none() || pages.palette(t.clut, t.colors()).is_none() {
                return Err(invalid());
            }
        }
        if p.immediate == 0 {
            continue;
        }
        let at = offset(p.immediate);
        let word = half(code, at + 2)?;
        if word != if area == 75 { 0x2404 } else { 0x2402 } || p.select(area, code, 0)? != p.texture
        {
            return Err(invalid());
        }
        let layout = &mut resources[index].graphics;
        if area == 75 {
            layout.choice(at, Field::EffectPaletteX, (0..=240).step_by(16));
        } else if p.texture.colors() == 16 {
            layout.choice(at, Field::ControllerClut, 0x78c0..=0x78cf);
        } else {
            layout.choice(
                at,
                Field::ControllerClut,
                (484..=495)
                    .map(|y| y << 6)
                    .filter(|&v| pages.palette(v, 256).is_some()),
            );
        }
    }
    Ok(())
}

pub(crate) fn bind(
    area: u16,
    code: &[u8],
    calls: &Calls,
    resources: &[Resource],
    r: &mut Record,
) -> Result<usize> {
    if packets(area).is_empty() {
        return Ok(0);
    }
    let pages = Pages::new(resources)?;
    let mut count = 0;
    for p in packets(area) {
        let pc = 0x801f0000 | u32::from(p.site);
        if !calls.external.iter().any(|c| c.site == pc) {
            continue;
        }
        count += 1;
        tag(&mut r.categories, "textured-effect");
        for choice in 0..p.count(area) {
            let t = direct(area, code, pc, choice)?;
            let text = pages.page(t.page).ok_or_else(invalid)?;
            let colors = pages.palette(t.clut, t.colors()).ok_or_else(invalid)?;
            let why = match (area, p.site) {
                (189, 0x3c7c | 0x426c) => {
                    "Two layers use row 486 plus the loop index. Apply the day-cycle changes before upload."
                }
                (199, 0x3100) => {
                    "Eight 14-byte rows at 0x801F44DC select X 320+128*n and CLUT row 485+n."
                }
                (196, 0x30dc | 0x33dc) => {
                    "The two gradient layers share UV (176,32)..(207,63). The last slide copy into (408,288) supplies the words."
                }
                _ => {
                    "Use the selected AREA after the upload, with the last admitted transfers and staged colors."
                }
            };
            let detail = format!(
                "{pc:#010x} choice {choice}. Page {:#04x}, CLUT {:#06x}, window {:?}. {why} Bypassed draws sample nothing.",
                t.page, t.clut, t.window
            );
            for (kind, index) in [("texture-source", text), ("palette", colors)] {
                r.dependencies
                    .push(Dependency::verified(kind, &resources[index].id, &detail));
            }
        }
    }
    Ok(count)
}
