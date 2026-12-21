use crate::{
    Error, Result,
    area::{bytes, half},
    catalog::{Dependency, Resource},
    composition::SampleState,
    dispatch::Code,
    graphics::Field,
    record::{Binding, PrimitiveSource, Record},
    residency::Load,
    scene::tag,
    vram::Pages,
};

const BASE: u32 = 0x801f6c00;
const LOCAL: u32 = 0x80117000;
const PANELS: [u32; 4] = [0x801f7718, 0x801f7850, 0x801f7904, 0x801f79cc];
const TILE: [i16; 4] = [0, 240, 16, 16];

fn invalid(site: u32) -> Error {
    Error::Invalid(format!("invalid scenario texture at {site:#010x}"))
}

fn palette_site(pc: u32) -> Option<(u32, u8)> {
    Some(match pc {
        0x801f8bf4 => (0x801f8cfc, 160),
        0x801f8e54 => (0x801f8fa4, 176),
        0x801f7d54 => (0x801f7df8, 160),
        0x801f77d4 => (0x801f7878, 160),
        0x801f786c => (0x801f7888, 64),
        0x801f7a0c => (0x801f7a28, 48),
        0x801f7c84 => (0x801f7ca0, 32),
        0x801170f8 => (0x80117190, 80),
        _ => return None,
    })
}

pub(crate) fn inspect(parent: &mut Resource, source: &[u8]) -> Result<()> {
    let base = parent.load_argument.ok_or_else(|| invalid(0))?;
    let code = Code::new(base, source)?;
    let sites: &[u32] = match (base, code.word(base)?) {
        (BASE, 0x105) => {
            window(
                &code,
                [0x801f8e10, 0x801f8e1c, 0x801f8e28, 0x801f90d4, 0x801f90f0],
                0x0c05f06a,
            )?;
            &[0x801f8bf4, 0x801f8e54]
        }
        (BASE, 0x109) => &[0x801f7d54],
        (BASE, 0x10d) => &[0x801f77d4],
        (BASE, 0x10f) => &[0x801f786c, 0x801f7a0c, 0x801f7c84],
        (BASE, 0x111) => {
            window(
                &code,
                [0x801f76b0, 0x801f76b8, 0x801f76fc, 0x801f7ae0, 0x801f7b20],
                0x0c05f0b6,
            )?;
            if code.word(0x801f7730)? != 0x24570010 || code.word(0x801f7760)? != 0x241600ac {
                return Err(invalid(0x801f7730));
            }
            parent
                .graphics
                .choice((0x801f7760 - BASE) as usize, Field::PanelLight, 0..=255);
            &[]
        }
        (BASE, 0x114) => {
            let offset = (0x801fe5e8 - BASE) as usize;
            if bytes(source, offset, 12)? != [64, 3, 0, 0, 0, 96, 64, 2, 0, 0, 0, 200]
                || code.word(0x801f978c)? != 0x24020020
            {
                return Err(invalid(0x801fe5e8));
            }
            for at in [offset + 4, offset + 10] {
                parent.graphics.choice(at, Field::SceneU, [0, 24]);
            }
            parent
                .graphics
                .choice((0x801f978c - BASE) as usize, Field::SceneLight, 0..=255);
            &[]
        }
        (LOCAL, 0x104) => {
            if code.word(0x801180cc)? != 0x240278c5 {
                return Err(invalid(0x801180cc));
            }
            parent
                .graphics
                .choice((0x801180cc - LOCAL) as usize, Field::SceneClut, 0..16);
            &[0x801170f8]
        }
        _ => return Ok(()),
    };
    for &site in sites {
        let (pc, x) = palette_site(site).ok_or_else(|| invalid(site))?;
        if code.word(pc)? != 0x24040000 | u32::from(x) {
            return Err(invalid(pc));
        }
        parent.graphics.choice(
            (pc - base) as usize,
            Field::EffectPaletteX,
            (0..=240).step_by(16),
        );
    }
    parent.pack = "scene-packet-edits-verified".into();
    Ok(())
}

fn window(code: &Code<'_>, sites: [u32; 5], setter: u32) -> Result<()> {
    for (pc, expected) in sites
        .into_iter()
        .zip([0x240200f0, 0x24020010, setter, 0x24020100, setter])
    {
        if code.word(pc)? != expected {
            return Err(invalid(pc));
        }
    }
    Ok(())
}

fn areas(site: u32) -> Result<&'static [u16]> {
    Ok(match site {
        0x801f6efc | 0x801f71a8 => &[],
        0x801f8bf4 => &[1, 25],
        0x801f8e54 => &[1],
        0x801f7d54 => &[48, 65],
        0x801f77d4 => &[32],
        0x801170f8 | 0x80117fac => &[49],
        0x801f786c | 0x801f7a0c => &[75, 86, 128],
        0x801f7c84 => &[128],
        0x801f9548 => &[173, 174],
        _ if PANELS.contains(&site) => &[133, 135, 136],
        _ => return Err(invalid(site)),
    })
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Quad {
    pub page: u16,
    pub clut: u16,
    pub colors: usize,
    pub uv: [[u8; 2]; 4],
    pub window: Option<[i16; 4]>,
    pub intensity: Option<u8>,
}

impl Quad {
    pub fn sampling(self) -> Result<SampleState> {
        Ok(
            SampleState::from_commands(0xe1000000 | u32::from(self.page), 0xe2000000)?
                .with_window(self.window),
        )
    }

    pub fn colors(self) -> Result<crate::palette::Clut> {
        let bank = crate::palette::Clut {
            origin: [
                usize::from(self.clut & 63) * 16,
                usize::from(self.clut >> 6),
            ],
            length: self.colors,
        };
        bank.address()?;
        Ok(bank)
    }
}

fn corners(u: u8, v: u8, right: u8, bottom: u8) -> [[u8; 2]; 4] {
    [[u, v], [right, v], [u, bottom], [right, bottom]]
}

pub fn indexed(
    source: &[u8],
    site: u32,
    area: u16,
    frame: u32,
    projected_height: u16,
) -> Result<Option<Quad>> {
    if !areas(site)?.contains(&area) || (site == 0x801f9548 && frame & 1 == 0) {
        return Ok(None);
    }
    let base = if site < BASE { LOCAL } else { BASE };
    let at = |pc: u32| {
        u32::checked_sub(pc, base)
            .map(|v| v as usize)
            .ok_or_else(|| invalid(pc))
    };
    let param = |pc| -> Result<u8> { Ok(bytes(source, at(pc)?, 1)?[0]) };
    let header = match site {
        0x801170f8 | 0x80117fac => 0x104,
        0x801f8bf4 | 0x801f8e54 => 0x105,
        0x801f7d54 => 0x109,
        0x801f77d4 => 0x10d,
        0x801f786c | 0x801f7a0c | 0x801f7c84 => 0x10f,
        0x801f9548 => 0x114,
        _ if PANELS.contains(&site) => 0x111,
        _ => return Err(invalid(site)),
    };
    if bytes(source, 0, 4)? != u32::to_le_bytes(header)
        || bytes(source, at(site)?, 4)? != 0x0c05ea6eu32.to_le_bytes()
    {
        return Err(invalid(site));
    }
    if site == 0x801f9548 {
        let k = at(0x801fe5e8)? + if area == 174 { 6 } else { 0 };
        let [u, v] = bytes(source, k + 4, 2)? else {
            return Err(invalid(site));
        };
        let x = half(source, k)?;
        if !matches!((area, x, *v), (173, 832, 96) | (174, 576, 200))
            || half(source, k + 2)? != 0
            || !matches!(u, 0 | 24)
        {
            return Err(invalid(site));
        }
        return Ok(Some(Quad {
            page: 0xa0 | (x as u16 / 64),
            clut: 0x7c0a,
            colors: 32,
            uv: corners(*u, *v, u + 24, v + 16),
            window: None,
            intensity: Some(param(0x801f978c)?),
        }));
    }
    if let Some(index) = PANELS.iter().position(|&p| site == p) {
        let uv = match index {
            0 => [[0, 2], [2, 0], [0, 18], [2, 21]],
            1 | 2 => corners(0, 0, 21, 21),
            _ => [[0, 0], [2, 2], [0, 20], [2, 18]],
        };
        return Ok(Some(Quad {
            page: 15,
            clut: 0x7843,
            colors: 16,
            uv,
            window: Some(TILE),
            intensity: Some(param(0x801f7760)?),
        }));
    }
    let clut = if site == 0x80117fac {
        let c = half(source, at(0x801180cc)?)?;
        if c & !15 != 0x78c0 {
            return Err(invalid(site));
        }
        c as u16
    } else {
        let (pc, _) = palette_site(site).ok_or_else(|| invalid(site))?;
        let x = param(pc)?;
        if x & 15 != 0 {
            return Err(invalid(pc));
        }
        0x78c0 | u16::from(x >> 4)
    };
    let (page, uv) = match site {
        0x801f8bf4 => (0x3b, corners(224, 48, 255, 80)),
        0x801f8e54 => {
            let v = (frame >> 2) as u8 & 0x15;
            (
                0x1b,
                corners(0, v, 16, v.wrapping_add(projected_height as u8)),
            )
        }
        0x801f786c => (0x1b, corners(0, 152, 128, 255)),
        0x801f7a0c => (0x1b, corners(176, 80, 192, 96)),
        0x801f7c84 => {
            let size = at(0x801fe800)?;
            if half(source, size)? != 64 || half(source, size + 2)? != 40 {
                return Err(invalid(site));
            }
            (0x1b, corners(192, 80, 255, 120))
        }
        _ => (0x3b, corners(224, 48, 255, 79)),
    };
    Ok(Some(Quad {
        page,
        clut,
        colors: 16,
        uv,
        window: (site == 0x801f8e54).then_some(TILE),
        intensity: None,
    }))
}
fn gate(site: u32) -> Result<&'static str> {
    Ok(match site {
        0x801f6efc | 0x801f71a8 => {
            "Dispatch entry only. No US installer reaches the selector, so the nominal page has no active source or CLUT. Preserve the packet code."
        }
        0x801f8bf4 => {
            "AREA001/025 installers select 0x0B. The upper V is 48 and the lower V is 80."
        }
        0x801f8e54 => {
            "0x801F92E8 tests AREA001 before allocating 0x10. Start V is (counter >> 2) & 0x15. Add the absolute projected Y span modulo 256. SLUS 0x8017C1A8 at 0x801F8E28 wraps UV inside (0,240,16,16) until 0x801F90F0 restores 256 by 256."
        }
        0x801f7d54 => {
            "AREA065 at 0x801F8408 can allocate 0x2E. GAME 0x801A7AD8 matches AREA048 at 0x801FA228 for 0x2C. Both use UV (224,48)..(255,79)."
        }
        0x801f77d4 => {
            "AREA032 at 0x801F3B08 or 0x801F3E5C installs 0x50. The UV range is (224,48)..(255,79)."
        }
        0x801170f8 | 0x80117fac => {
            "AREA049 entry 13. SLUS 0x8017A620 packs page 0x3B on retail hardware. Alternate GPU types encode the same origin and blend as 0xAB. Use (224,48)..(255,79)."
        }
        0x801f786c | 0x801f7a0c => {
            "AREA075/086 DE callbacks and AREA128 D0 08 80 03 at 0x801F3D71 can install 0x5D. AREA128 also reaches 0x5E. State 2 emits the background. 0x801F7924 clamps each of eight digit counts to three and skips value 10."
        }
        0x801f7c84 => {
            "AREA128 test at 0x801FDEB0 and the flag checks enter state 4. Substate 3 installs 0x5E. The 64 by 40 window at 0x801FE7FC selects UV (192,80)..(255,120)."
        }
        0x801f9548 => {
            "Controller 0x9E state 3, odd frames only. Work byte +6 bit 2 chooses the six-byte row at 0x801FE5E8 or +6. Bit 0 reverses the projected geometry. The two adjacent 24 by 16 sources address the 32-color bank of actor 756."
        }
        _ if PANELS.contains(&site) => {
            "0x801F8198, 0x801F83A4 and 0x801F841C check AREA133/135/136. AREA136 events 10 and 11 also enter state 5. Selector 0x77 state 2 draws the two edges and two inner halves. The argument at 0x801F760C selects CLUT (48,481). SLUS 0x8017C2D8 at 0x801F76FC wraps UV inside (0,240,16,16) until 0x801F7B20 restores 256 by 256. The village copies that replace row 481 have no such installation."
        }
        _ => return Err(invalid(site)),
    })
}

fn input(resources: &mut [Resource], index: usize, record: &Record) -> String {
    let r = &mut resources[index];
    tag(&mut r.categories, "textured-effect");
    if !r.uses.contains(&record.id) {
        r.uses.push(record.id.clone());
    }
    r.id.clone()
}

fn pair(resources: &mut [Resource], r: &Record, area: u16, q: Quad) -> Result<[Dependency; 2]> {
    let mut pages = Pages::new(&[])?;
    for slot in [609u16, area + 683] {
        for (i, item) in resources
            .iter()
            .enumerate()
            .filter(|(_, v)| v.transfer.as_ref().is_some_and(|t| t.slot == slot))
        {
            pages.install(i, item, Load::Completed)?;
        }
    }
    let bits = if q.page & 128 != 0 { 8 } else { 4 };
    let origin = [usize::from(q.page & 15) * 64, usize::from(q.page & 16) * 16];
    let texture = pages
        .rectangle(origin, [bits * 16, 256])
        .ok_or_else(|| invalid(q.page.into()))?;
    pages.stage(q.clut, q.colors)?;
    let palette = pages
        .active(q.clut, q.colors)
        .ok_or_else(|| invalid(q.clut.into()))?;
    let t = input(resources, texture, r);
    let p = input(resources, palette, r);
    Ok([
        Dependency::verified(
            "texture-source",
            &t,
            &format!(
                "AREA{area:03} after FIRST and completed AREA transfers. Page {:#04x} at {origin:?}, {bits} bits. Keep an older upload until replaced.",
                q.page
            ),
        ),
        Dependency::verified(
            "palette",
            &p,
            &format!(
                "AREA{area:03} after GAME 0x8019FBFC, SLUS 0x8014E284 and dirty upload 0x8014E22C. CLUT {:#06x} spans {} colors. Use the last staged values.",
                q.clut, q.colors
            ),
        ),
    ])
}

pub(crate) fn bind(resources: &mut [Resource], r: &mut Record, code: &[u8]) -> Result<()> {
    let Some(Binding::EffectPrimitive { site, source, .. }) = r.binding.as_deref() else {
        return Ok(());
    };
    let site = *site;
    let (page, clut) = match source {
        PrimitiveSource::FieldPage { page, clut, .. } => (Some(*page), *clut),
        PrimitiveSource::ScenePage {
            position,
            bits,
            blend,
            clut: Some(clut),
        } => {
            let page = position.map(|[x, y]| {
                (x / 64) | (y / 16) | (u16::from(*blend) << 5) | if *bits == 8 { 128 } else { 0 }
            });
            (page, *clut)
        }
        _ => return Ok(()),
    };
    let locations = areas(site)?;
    let why = gate(site)?;
    let mut links = vec![Dependency::verified("scene-packet", &r.parent, why)];
    if locations.is_empty() {
        for kind in ["palette", "texture-source"] {
            links.push(Dependency::verified(kind, &r.parent, why));
        }
        r.pack = "inactive-packet-verified".into();
    } else {
        for &area in locations {
            let q = indexed(code, site, area, 1, 0)?.ok_or_else(|| invalid(site))?;
            if page.is_some_and(|p| p != q.page) || clut != q.clut {
                return Err(invalid(site));
            }
            links.extend(pair(resources, r, area, q)?);
        }
        r.pack = "scene-inputs-verified".into();
    }
    Dependency::resolve(&mut r.dependencies, links, &r.id)?;
    r.evidence_status = "consumer-qualified".into();
    Ok(())
}
