use serde::{Deserialize, Serialize};

use crate::{
    Error, Result,
    area::{bytes, half},
    catalog::Resource,
    record::{Binding, Builder, Record},
    scene::{link, tag},
};

#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct Transfer {
    pub tick: u8,
    pub source: [usize; 2],
    pub destination: [usize; 2],
    pub extent: [usize; 2],
}

#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct Timing {
    pub offset: usize,
    pub ticks: Vec<u8>,
    pub sources: Vec<[usize; 2]>,
}

#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(tag = "kind", rename_all = "kebab-case", deny_unknown_fields)]
pub enum Initializer {
    Fade {
        offset: usize,
        condition: u16,
        slots: u16,
        rows: u16,
        delta: [i8; 3],
    },
    Header {
        offset: usize,
        values: [[u16; 2]; 2],
    },
    Replace {
        offset: usize,
        x: u8,
        y: u8,
    },
}

pub fn initializers(source: &[u8]) -> Result<Vec<Initializer>> {
    let mut offset = 4 * half(source, 32)?;
    let end = 4 * half(source, 34)?;
    let mut result = Vec::new();
    while bytes(source, offset, 4)? != [0; 4] {
        let group = bytes(source, offset, 12)?;
        if group[2] != 3 || offset + 12 > end {
            return Err(invalid("area setup exceeds directory"));
        }
        let word = |i: usize| u16::from_le_bytes([group[i], group[i + 1]]);
        result.push(match group[3] {
            0xc0 => Initializer::Fade {
                offset,
                condition: word(0),
                slots: word(4),
                rows: word(6),
                delta: [group[8] as i8, group[9] as i8, group[10] as i8],
            },
            0xc1 => Initializer::Header {
                offset,
                values: [[word(4), word(8)], [word(6), word(10)]],
            },
            0xc2 => Initializer::Replace {
                offset,
                x: group[1],
                y: group[0],
            },
            _ => return Err(invalid("unknown area setup operation")),
        });
        offset += 12;
    }
    Ok(result)
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Scroll {
    pub position_q16: [u32; 2],
    pub initialized: bool,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct ScrollFrame {
    pub cell: [i16; 2],
    pub radius: u16,
    pub variant: u8,
    fraction: u16,
}

impl Scroll {
    pub fn step(
        &mut self,
        argument: u8,
        height: u8,
        timer: u32,
        enabled: bool,
        camera: [i16; 2],
    ) -> Result<Option<ScrollFrame>> {
        if !(2..=3).contains(&argument) {
            return Err(invalid("unknown scroll argument"));
        }
        let [x, y] = &mut self.position_q16;
        if !self.initialized {
            *y = y.wrapping_add((timer & 15) << 16);
            self.initialized = true;
        }
        if !enabled {
            return Ok(None);
        }
        *y = y.wrapping_add(u32::from(argument) << 10);
        if (*y >> 16) as i16 > i16::from(height) + 8 {
            *y = (*y & 65535) | 0xfff8_0000;
        }
        let cell = [(*x >> 16) as i16, (*y >> 16) as i16];
        if cell[0].abs_diff(camera[0]) >= 26 && cell[1].abs_diff(camera[1]) >= 26 {
            return Ok(None);
        }
        let variant = argument - 2;
        let radius = (u16::from(2 - variant) << 8) + 15u16.abs_diff((timer & 31) as u16);
        Ok(Some(ScrollFrame {
            cell,
            radius,
            variant,
            fraction: *y as u16,
        }))
    }
}

impl ScrollFrame {
    pub fn overlay(&self, column: u8, row: u8) -> Option<[[u8; 2]; 4]> {
        let (u, v, stride, width) = match self.variant {
            0 => (0u8, 160u8, 10u8, 8),
            1 => (80, 192, 12, 4),
            _ => return None,
        };
        if column >= width || row > width {
            return None;
        }
        let shift = ((u32::from(stride) * u32::from(self.fraction)) >> 16) as u8;
        let x = u + column * stride;
        let y = v + row * stride - shift;
        Some([
            [x, y],
            [x + stride, y],
            [x, y + stride],
            [x + stride, y + stride],
        ])
    }

    pub fn tile(&self, column: u8, row: u8, origin: [i16; 2], ring: [u8; 2]) -> Option<usize> {
        self.overlay(column, row)?;
        if ring[0] >= 28 || ring[1] >= 56 {
            return None;
        }
        let dx = i32::from(self.cell[0]) + i32::from(column) + i32::from(self.variant)
            - 2
            - i32::from(origin[0]);
        let dy = i32::from(self.cell[1]) + i32::from(row) + i32::from(self.variant)
            - 2
            - i32::from(origin[1]);
        if !(0..56).contains(&(dx + dy)) || !(0..56).contains(&(dx - dy)) {
            return None;
        }
        let x = ((dx - dy) as usize / 2 + 1 + usize::from(ring[0])) % 28;
        let y = ((dx + dy) as usize + 1 + usize::from(ring[1])) % 56;
        Some(4 * (28 * y + x) + 2)
    }

    pub fn packet(&self, tile: usize, slots: &[u8], buffer: bool) -> Result<Option<u32>> {
        if tile >= 28 * 56 * 4 || tile % 4 != 2 {
            return Err(invalid("invalid terrain ring slot"));
        }
        let index = half(slots, tile)? as u32 & 0xfff;
        Ok((index != 0).then_some(0x8012d880 + 80 * index + 40 * u32::from(buffer)))
    }
}

pub struct Conditions<'a> {
    pub flags: &'a [u8],
    pub alternate: bool,
    pub variant: u8,
    pub area_state: u8,
    pub mode: u8,
    pub submode: u16,
    pub angle: u16,
    pub selector: i8,
}

impl Conditions<'_> {
    pub fn enabled(&self, condition: u16) -> Result<bool> {
        let [lo, hi] = condition.to_le_bytes();
        let bit = lo & 1 != 0;
        Ok(match hi {
            0xff => self.alternate != bit,
            0xfe => self.variant == lo,
            0xfd => self.area_state != lo,
            0xfc => (self.mode == 4 || self.submode == 7) != bit,
            0xfb => (self.angle.wrapping_sub(0x200) & 0xfff <= 0x800) != bit,
            0xfa => i32::from(self.selector) == i32::from(lo),
            0..=0x3f => {
                let at = usize::from(hi & 31) * 8 + usize::from(lo >> 3);
                let byte = self
                    .flags
                    .get(at)
                    .ok_or_else(|| invalid("missing condition flag"))?;
                (byte & (1 << (lo & 7)) != 0) != (hi >= 0x20)
            }
            _ => bit,
        })
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Pass {
    Refresh,
    Frame {
        enabled: bool,
        gradient_camera: Option<[u32; 2]>,
    },
}

impl Control {
    pub fn transfer(
        &self,
        tick: u32,
        pass: Pass,
        state: &Conditions<'_>,
    ) -> Result<Option<&Transfer>> {
        let (Some(period), Some(condition)) = (self.period, self.condition) else {
            return Ok(None);
        };
        let palette = self.opcode == 0x80;
        let phase = match pass {
            Pass::Refresh if palette => {
                let period = u32::from(period as u8);
                tick.checked_rem(period)
                    .ok_or_else(|| invalid("zero refresh divisor"))?
                    + 1
            }
            Pass::Frame { enabled: true, .. } if state.enabled(condition)? => {
                tick.checked_rem(u32::from(period))
                    .ok_or_else(|| invalid("zero frame divisor"))?
                    + u32::from(palette)
            }
            _ => return Ok(None),
        };
        let frame = self
            .transfers
            .iter()
            .find(|t| u32::from(t.tick) >= phase)
            .ok_or_else(|| invalid("missing transfer threshold"))?;
        if palette && pass != Pass::Refresh && u32::from(frame.tick) != phase {
            return Ok(None);
        }
        Ok(Some(frame))
    }
}

#[derive(Debug, PartialEq, Eq)]
pub struct Frame {
    pub packet_bytes: usize,
    pub gradients: Vec<[[u8; 3]; 2]>,
}

impl Frame {
    fn append(&mut self, bytes: usize) -> bool {
        if self.packet_bytes <= bytes {
            return false;
        }
        self.packet_bytes -= bytes;
        true
    }
}

pub fn apply_transfers(
    controls: &[Control],
    tick: u32,
    pass: Pass,
    state: &Conditions<'_>,
    stage: &mut crate::palette::Stage,
    vram: &mut crate::vram::Vram,
    packet_bytes: usize,
) -> Result<Frame> {
    let mut frame = Frame {
        packet_bytes,
        gradients: Vec::new(),
    };
    for control in controls {
        if let Pass::Frame {
            enabled: true,
            gradient_camera: Some(camera),
        } = pass
            && let Some(gradient) = &control.gradient
            && let Some(colors) = gradient.colors(camera, state.alternate)
        {
            frame.append(12);
            if frame.append(36) {
                frame.gradients.push(colors);
            }
        }
        let Some(t) = control.transfer(tick, pass, state)? else {
            continue;
        };
        if control.opcode == 0x80 {
            stage.copy(t.source, t.destination, 16)?;
        } else if frame.append(24) {
            vram.copy(t.source, t.destination, t.extent)?;
        }
    }
    Ok(frame)
}

#[derive(Debug, PartialEq, Eq)]
pub struct Setup {
    pub header: [u16; 2],
    pub replacements: Vec<(usize, usize)>,
}

fn refresh(
    source: &[u8],
    tick: u32,
    state: &Conditions<'_>,
    stage: &mut crate::palette::Stage,
) -> Result<()> {
    for control in decode(source)? {
        if let Some(t) = control.transfer(tick, Pass::Refresh, state)? {
            stage.copy(t.source, t.destination, 16)?;
        }
    }
    Ok(())
}

pub fn battle_fade(
    source: &[u8],
    tick: u32,
    state: &Conditions<'_>,
    stage: &mut crate::palette::Stage,
    delta: i8,
    flags: u8,
) -> Result<()> {
    if flags & 1 == 0 {
        stage.fade(0xffff, 0xfff, [delta; 3]);
        refresh(source, tick, state, stage)?;
    }
    Ok(())
}

pub fn area148_fade(stage: &mut crate::palette::Stage, flag_after_toggle: bool) {
    if flag_after_toggle {
        stage.fade(0, 0x380, [-6, -4, -4]);
    } else {
        stage.fade(0, 0x180, [0; 3]);
    }
}

pub fn area189_fade(
    stage: &mut crate::palette::Stage,
    phase: u16,
    table: &[[i8; 3]; 16],
) -> Result<()> {
    let delta = match phase {
        432..=479 => {
            let step = ((phase - 432) / 3) as i8;
            [4 * step / 10 - 6, step / 8 - 2, 0]
        }
        912..=959 => table[usize::from(phase - 912) / 3],
        960.. => return Err(invalid("day phase exceeds timer wrap")),
        _ => return Ok(()),
    };
    stage.fade(0, 6, delta);
    Ok(())
}

pub fn setup(
    source: &[u8],
    tick: u32,
    state: &Conditions<'_>,
    stage: &mut crate::palette::Stage,
) -> Result<Setup> {
    let mut setup = Setup {
        header: [half(source, 26)? as u16, half(source, 28)? as u16],
        replacements: Vec::new(),
    };
    for operation in initializers(source)? {
        match operation {
            Initializer::Fade {
                condition,
                slots,
                rows,
                delta,
                ..
            } => {
                let change = if state.enabled(condition)? {
                    delta
                } else {
                    [0; 3]
                };
                stage.fade(i32::from(slots), i32::from(rows), change);
            }
            Initializer::Header { values, .. } => {
                setup.header = values[usize::from(state.alternate)]
            }
            Initializer::Replace { offset, x, y } => {
                if x >= source[0] || y >= source[1] {
                    return Err(invalid("invalid replacement position"));
                }
                let grid = half(source, 2)? * 4;
                let first =
                    grid + 4 * (usize::from(source[0]) * usize::from(source[1])).div_ceil(2);
                let cell = usize::from(y) * usize::from(source[0]) + usize::from(x);
                let target = first + 4 * half(source, grid + cell * 2)?;
                if target >= 4 * half(source, 4)? {
                    return Err(invalid("replacement exceeds grid"));
                }
                setup
                    .replacements
                    .push((target, offset + if state.alternate { 4 } else { 8 }));
            }
        }
    }
    refresh(source, tick, state, stage)?;
    Ok(setup)
}

pub struct Control {
    pub offset: usize,
    pub opcode: u8,
    pub size: usize,
    pub period: Option<u16>,
    pub condition: Option<u16>,
    pub transfers: Vec<Transfer>,
    pub gradient: Option<Gradient>,
}

fn invalid(detail: &str) -> Error {
    Error::Invalid(format!("area control: {detail}"))
}

pub fn decode(source: &[u8]) -> Result<Vec<Control>> {
    let mut offset = half(source, 34)? * 4;
    let limit = half(source, 36)? * 4;
    let mut result = Vec::new();
    loop {
        let header = bytes(source, offset, 4)?;
        if header == [0; 4] {
            break;
        }
        let size = usize::from(header[2]) * 4;
        let opcode = header[3];
        if size < 8 || offset + size > limit {
            return Err(invalid("group exceeds area data"));
        }
        let data = bytes(source, offset, size)?;
        let mut transfers = Vec::new();
        let period = match opcode {
            0x80 => {
                if data[7] != 0 {
                    return Err(invalid("refresh condition overlaps a transfer threshold"));
                }
                for frame in data[8..].as_chunks::<4>().0 {
                    let value = u32::from_le_bytes(*frame) as usize;
                    transfers.push(Transfer {
                        tick: frame[3],
                        source: [(value >> 12 & 15) * 16, 480 + (value >> 16 & 255)],
                        destination: [(value & 15) * 16, 480 + (value >> 4 & 255)],
                        extent: [16, 1],
                    });
                }
                Some(half(header, 0)? as u16)
            }
            0x82 => {
                let (frames, tail) = data[8..].as_chunks::<8>();
                if !tail.is_empty() {
                    return Err(invalid("partial move record"));
                }
                for frame in frames {
                    let [y, x, pages, _, v, u, rows, words] = frame.map(usize::from);
                    transfers.push(Transfer {
                        tick: frame[3],
                        source: [320 + (pages & 15) * 128 + u / 2, 256 + v],
                        destination: [320 + (pages >> 4) * 128 + x / 2, 256 + y],
                        extent: [words, rows + 1],
                    });
                }
                Some(u16::from(header[0]) + 1)
            }
            0x81 if size == 16 => None,
            0x83 => None,
            _ => return Err(invalid("unrecognized control layout")),
        };
        if let Some(period) = period {
            let end = if opcode == 0x80 { period } else { period - 1 };
            if period == 0
                || !transfers.is_sorted_by(|a, b| a.tick < b.tick)
                || transfers.last().is_none_or(|t| u16::from(t.tick) != end)
                || opcode == 0x80 && transfers[0].tick == 0
                || transfers.iter().any(|t| {
                    t.extent[0] == 0
                        || [t.source, t.destination]
                            .iter()
                            .any(|[x, y]| x + t.extent[0] > 1024 || y + t.extent[1] > 512)
                })
            {
                return Err(invalid("unbounded clock or transfer"));
            }
        }
        result.push(Control {
            offset,
            opcode,
            size,
            period,
            condition: period.map(|_| u16::from_le_bytes([data[4], data[5]])),
            gradient: (opcode == 0x81).then(|| Gradient {
                bounds: data[4..8].try_into().unwrap(),
                colors: std::array::from_fn(|i| {
                    u16::from_le_bytes([data[8 + 2 * i], data[9 + 2 * i]])
                }),
            }),
            transfers,
        });
        offset += size;
    }
    Ok(result)
}

#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(tag = "kind", rename_all = "kebab-case", deny_unknown_fields)]
pub enum Tint {
    Base {
        colors: [u16; 2],
    },
    Header {
        offset: usize,
        colors: [[u16; 2]; 2],
    },
    Fade {
        offset: usize,
        delta: [i8; 3],
    },
    Gradient {
        offset: usize,
        colors: [[u16; 2]; 2],
    },
}

pub(crate) fn tints(
    source: &[u8],
    decorations: &[crate::decoration::Decoration],
) -> Result<Vec<Tint>> {
    let mut result = Vec::new();
    for op in initializers(source)? {
        if let Initializer::Fade { offset, delta, .. } = op {
            result.push(Tint::Fade { offset, delta });
        } else if let Initializer::Header { offset, values } = op {
            result.push(Tint::Header {
                offset,
                colors: values.map(|row| row.map(|color| color & 0x7fff)),
            });
        }
    }
    if !result.iter().any(|t| matches!(t, Tint::Header { .. }))
        && decorations
            .iter()
            .any(|d| matches!(d.opcode, 0x12 | 0x14 | 0x16 | 0x1a | 0x1c))
    {
        result.push(Tint::Base {
            colors: [
                half(source, 26)? as u16 & 0x7fff,
                half(source, 28)? as u16 & 0x7fff,
            ],
        });
    }
    for control in decode(source)? {
        if control.opcode == 0x81 {
            let offset = control.offset;
            let mut colors = [[0; 2]; 2];
            for (i, pair) in colors.iter_mut().flatten().enumerate() {
                *pair = half(source, offset + 8 + 2 * i)? as u16 & 0x7fff;
            }
            result.push(Tint::Gradient { offset, colors });
        }
    }
    Ok(result)
}

pub(crate) fn adjust_tints(source: &mut [u8], before: &[Tint], desired: &[Tint]) -> Result<()> {
    if before.len() != desired.len() {
        return Err(invalid("tint count changed"));
    }
    for (new, old) in desired.iter().zip(before.iter().cloned()) {
        match (new, old) {
            (Tint::Base { colors }, Tint::Base { .. }) => {
                for (p, &value) in [26, 28].into_iter().zip(colors) {
                    if value > 0x7fff {
                        return Err(invalid("base color must use RGB555"));
                    }
                    let out = (half(source, p)? as u16 & 0x8000) | value;
                    source[p..p + 2].copy_from_slice(&out.to_le_bytes());
                }
            }
            (Tint::Fade { offset, delta }, Tint::Fade { offset: k, .. }) if *offset == k => {
                source[k + 8..k + 11].copy_from_slice(&delta.map(|v| v as u8));
            }
            (Tint::Header { offset, colors }, Tint::Header { offset: k, .. }) if *offset == k => {
                for (i, &value) in colors.iter().flatten().enumerate() {
                    if value > 0x7fff {
                        return Err(invalid("surface color must use RGB555"));
                    }
                    let p = k + 4 + i / 2 * 2 + i % 2 * 4;
                    let out = (half(source, p)? as u16 & 0x8000) | value;
                    source[p..p + 2].copy_from_slice(&out.to_le_bytes());
                }
            }
            (Tint::Gradient { offset, colors }, Tint::Gradient { offset: k, .. })
                if *offset == k =>
            {
                for (i, &value) in colors.iter().flatten().enumerate() {
                    if value > 0x7fff {
                        return Err(invalid("gradient must use RGB555"));
                    }
                    let p = k + 8 + 2 * i;
                    let out = (half(source, p)? as u16 & 0x8000) | value;
                    source[p..p + 2].copy_from_slice(&out.to_le_bytes());
                }
            }
            _ => return Err(invalid("tint offset or type changed")),
        }
    }
    Ok(())
}

#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct Gradient {
    pub bounds: [u8; 4],
    pub colors: [u16; 4],
}

impl Gradient {
    pub fn colors(&self, camera: [u32; 2], alternate: bool) -> Option<[[u8; 3]; 2]> {
        let [x0, y0, x1, y1] = self.bounds.map(u32::from);
        let x = 0x7fffu32.wrapping_sub(camera[0]) >> 8;
        let y = 0x8000u32.wrapping_sub(camera[1]) >> 8;
        if !(x0..=x1).contains(&x) || !(y0..=y1).contains(&y) {
            return None;
        }
        Some(std::array::from_fn(|i| {
            let word = self.colors[usize::from(alternate) * 2 + i];
            [0, 5, 10].map(|n| ((word >> n & 31) << 3) as u8)
        }))
    }
}
pub(crate) fn timings(source: &[u8]) -> Result<Vec<Timing>> {
    Ok(decode(source)?
        .into_iter()
        .filter(|c| c.period.is_some())
        .map(|control| Timing {
            offset: control.offset,
            ticks: control.transfers.iter().map(|t| t.tick).collect(),
            sources: control.transfers.iter().map(|t| t.source).collect(),
        })
        .collect())
}

pub(crate) fn retime(source: &mut [u8], desired: &[Timing]) -> Result<()> {
    let controls = decode(source)?;
    let mut edits = desired.iter();
    for control in controls.iter().filter(|c| c.period.is_some()) {
        let edit = edits
            .next()
            .ok_or_else(|| invalid("missing timing record"))?;
        if edit.offset != control.offset
            || edit.ticks.len() != control.transfers.len()
            || edit.sources.len() != control.transfers.len()
        {
            return Err(invalid("timing locators and frame counts must stay fixed"));
        }
        let stride = if control.opcode == 0x80 { 4 } else { 8 };
        for (i, tick) in edit.ticks.iter().enumerate() {
            let p = control.offset + 8 + i * stride;
            let at = edit.sources[i];
            if !control.transfers.iter().any(|t| t.source == at) {
                return Err(invalid("source is not a declared frame of this control"));
            }
            let [x, y] = at;
            if control.opcode == 0x80 {
                source[p + 1] = source[p + 1] & 15 | (x as u8 & 0xf0);
                source[p + 2] = (y - 480) as u8;
            } else {
                source[p + 2] = (source[p + 2] & 0xf0) | ((x - 320) / 128) as u8;
                source[p + 4] = (y - 256) as u8;
                source[p + 5] = (((x - 320) % 128) * 2) as u8 | (source[p + 5] & 1);
            }
            source[p + 3] = *tick;
        }
    }
    if edits.next().is_some() {
        return Err(invalid("extra timing record"));
    }
    Ok(())
}

pub(crate) fn controls(builder: &mut Builder<'_>, source: &[u8]) -> Result<()> {
    for operation in initializers(source)? {
        let (offset, consumer) = match operation {
            Initializer::Fade { offset, .. } => (
                offset,
                "0x801581B4,0x8015822C:mask-and-signed-channel-offsets",
            ),
            Initializer::Header { offset, .. } => (offset, "0x801583BC:write-surface-header-1A-1C"),
            Initializer::Replace { offset, .. } => (offset, "0x80158400:shared-floor-selection"),
        };
        let id = builder.add("area-setup", offset, 12, "area-setup".into())?;
        let record = builder.record_mut(&id);
        record.evidence = vec![format!("SLUS_004.22@0x80157F98,{consumer}")];
        if matches!(operation, Initializer::Header { .. }) {
            record
                .evidence
                .push("SLUS_004.22@0x80156ED4,0x80156FF8:RGB555-ring-tile-color".into());
        }
        record.binding = Some(Box::new(Binding::AreaSetup { operation }));
    }
    for control in decode(source)? {
        let opcode = control.opcode;
        let id = builder.add(
            "environment-control",
            control.offset,
            control.size,
            format!("control-{opcode:02x}"),
        )?;
        let record = builder.record_mut(&id);
        record.evidence.push(
            match opcode {
                0x80 => "SLUS_004.22@0x80158550:conditional-16-color-copy-on-exact-tick",
                0x81 => "SLUS_004.22@0x8015864C:camera-bounded-color-packet",
                0x82 => {
                    "SLUS_004.22@0x80158830,0x8017ABDC:GP0-80-first-threshold-at-or-after-phase"
                }
                0x83 => "SLUS_004.22@0x80158940:entity-region-flags",
                _ => unreachable!(),
            }
            .into(),
        );
        if control.period.is_some() || opcode == 0x81 {
            tag(&mut record.categories, "animated-environment");
        } else {
            record.pack = "fixed-entity-region-flags-verified".into();
        }
        record.binding = Some(Box::new(Binding::Environment {
            opcode,
            gradient: control.gradient,
            condition: control.condition,
            period: control.period,
            transfers: control.transfers,
        }));
    }
    Ok(())
}

pub(crate) fn associate(resources: &mut [Resource], records: &mut [Record]) -> Result<()> {
    let pages = crate::vram::Pages::new(resources)?;
    let mut writers = std::collections::BTreeMap::<_, Vec<_>>::new();
    for record in records.iter() {
        if let Some(Binding::Environment {
            opcode, transfers, ..
        }) = record.binding.as_deref()
            && let Some(frame) = transfers.first()
        {
            writers
                .entry((*opcode, frame.destination, frame.extent))
                .or_default()
                .push(record.id.clone());
        }
    }
    for record in records {
        let Some(Binding::Environment {
            opcode,
            transfers,
            period: Some(_),
            ..
        }) = record.binding.as_deref()
        else {
            continue;
        };
        let palette = *opcode == 0x80;
        let first = transfers
            .first()
            .ok_or_else(|| invalid("missing transfer sequence"))?;
        let mut owner = None;
        for frame in transfers {
            if (frame.destination, frame.extent) != (first.destination, first.extent) {
                return Err(invalid("transfer changes its destination"));
            }
            for [x, y] in [frame.source, frame.destination] {
                let index = if palette {
                    pages.palette(((y << 6) | (x >> 4)) as u16, 16)
                } else {
                    pages.rectangle([x, y], frame.extent)
                }
                .ok_or_else(|| invalid("transfer leaves the local source"))?;
                if owner.replace(index).is_some_and(|i| i != index) {
                    return Err(invalid("transfer crosses source owners"));
                }
            }
        }
        let resource = &mut resources[owner.unwrap()];
        tag(&mut resource.categories, "animated-environment");
        resource.uses.push(record.id.clone());
        let opcode = *opcode;
        let key = (opcode, first.destination, first.extent);
        let reason = if palette {
            "Setup and fade refresh select the first tick at or above phase + 1. Gated frame copies require an exact tick. Copy 16 staged words before the dirty upload."
        } else {
            "At an enabled tick the first threshold at or above phase selects a GP0(80h) move. Bucket 6 appends only with more than 24 free bytes."
        };
        link(
            record,
            if palette { "palette" } else { "texture-source" },
            Some(resource.id.clone()),
            reason.into(),
        );
        link(record,"previous-frame",Some(record.parent.clone()),"Retain the last destination on a miss, disabled frame or skipped packet. An admitted write replaces the whole destination in table order.".into());
        for id in &writers[&key] {
            if *id != record.id {
                link(
                    record,
                    "competing-transfer",
                    Some(id.clone()),
                    "Same destination. The last admitted control in source order wins.".into(),
                );
            }
        }
        record.evidence.extend([
            "SLUS_004.22@0x80155E7C,0x8015B5D4:condition".into(),
            "SLUS_004.22@0x801584A4:frame-gate-and-table-order".into(),
            if palette {
                "SLUS_004.22@0x801580A4:refresh"
            } else {
                "SLUS_004.22@0x8014E5A0,0x8017A8C8:append-or-skip"
            }
            .into(),
        ]);
    }
    Ok(())
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct WallQuad {
    pub page: u16,
    pub clut: u16,
    pub uv: [[u8; 2]; 4],
    pub vertices: [[i16; 3]; 4],
}

pub(crate) fn wave(phase: usize) -> i32 {
    let quarter = [0, 799, 1567, 2276, 2896, 3406, 3784, 4017, 4096];
    let v = quarter[if phase & 8 == 0 {
        phase & 7
    } else {
        8 - (phase & 7)
    }];
    if phase & 16 == 0 { v } else { -v }
}

pub fn wall_rings(centers: [[u8; 2]; 2], frame: usize) -> Vec<WallQuad> {
    let (step, count) = match frame {
        0..36 => (frame + 1, 1),
        36..100 => (frame - 35, 8),
        _ => return Vec::new(),
    };
    let radius = |k: usize| (8 * step).saturating_sub(32 * k).min(256) as i32;
    let mut quads = Vec::with_capacity(count * 32);
    for strip in 0..count {
        let side = 1 - strip % 2;
        let center = centers[side];
        for sector in 0..32 {
            let deltas: [[i32; 2]; 4] = std::array::from_fn(|i| {
                let phase = sector + (i & 1);
                let size = radius(strip + (i >> 1));
                [wave(phase) * size, wave(phase + 8) * size]
            });
            quads.push(WallQuad {
                page: 0x95 + 2 * side as u16,
                clut: 0x7940,
                uv: deltas
                    .map(|d| std::array::from_fn(|k| center[k].wrapping_add((d[k] >> 16) as u8))),
                vertices: deltas.map(|[u, v]| {
                    [
                        -0x3a40,
                        -0x2f40 - (u >> 13) as i16,
                        -0x3c0 + (v >> 13) as i16,
                    ]
                }),
            });
        }
    }
    quads
}
