use serde::{Deserialize, Serialize};

use crate::{
    Error, Result,
    catalog::Resource,
    catalog::record::{Binding, Builder, Record},
    readers::combat::scene::{link, tag},
    readers::exploration::area::{bytes, half},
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
    decorations: &[crate::readers::exploration::decoration::Decoration],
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
    let pages = crate::readers::exploration::vram::Pages::new(resources)?;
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
