use serde::{Deserialize, Serialize};

use crate::{
    Error, Result,
    area::{bytes, half},
    catalog::Resource,
    record::{Binding, Builder, Record},
    scene::{contains, link, palette_contains, tag},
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
}

pub(crate) struct Control {
    pub offset: usize,
    pub opcode: u8,
    pub size: usize,
    pub period: Option<u16>,
    pub transfers: Vec<Transfer>,
}

fn invalid(detail: &str) -> Error {
    Error::Invalid(format!("area control: {detail}"))
}

pub(crate) fn decode(source: &[u8]) -> Result<Vec<Control>> {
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
            transfers,
        });
        offset += size;
    }
    Ok(result)
}

pub(crate) fn timings(source: &[u8]) -> Result<Vec<Timing>> {
    Ok(decode(source)?
        .into_iter()
        .filter(|c| c.period.is_some())
        .map(|control| Timing {
            offset: control.offset,
            ticks: control.transfers.iter().map(|t| t.tick).collect(),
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
        if edit.offset != control.offset || edit.ticks.len() != control.transfers.len() {
            return Err(invalid("timing locators and frame counts must stay fixed"));
        }
        let stride = if control.opcode == 0x80 { 4 } else { 8 };
        for (i, tick) in edit.ticks.iter().enumerate() {
            source[control.offset + 11 + i * stride] = *tick;
        }
    }
    if edits.next().is_some() {
        return Err(invalid("extra timing record"));
    }
    Ok(())
}

pub(crate) fn controls(builder: &mut Builder<'_>, source: &[u8]) -> Result<()> {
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
        if control.period.is_some() {
            tag(&mut record.categories, "animated-environment");
        } else {
            record.pack = "preservation-only".into();
        }
        let condition = if control.period.is_some() {
            Some(half(source, control.offset + 4)? as u16)
        } else {
            None
        };
        record.binding = Some(Box::new(Binding::Environment {
            opcode,
            condition,
            period: control.period,
            transfers: control.transfers,
        }));
    }
    Ok(())
}

pub(crate) fn associate(resources: &mut [Resource], records: &mut [Record]) {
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
        let target = resources.iter().position(|r| {
            transfers.iter().all(|frame| {
                [frame.source, frame.destination].into_iter().all(|[x, y]| {
                    if palette {
                        palette_contains(r, ((y << 6) | (x >> 4)) as u16)
                    } else {
                        contains(r, x, y)
                            && contains(r, x + frame.extent[0] - 1, y + frame.extent[1] - 1)
                    }
                })
            })
        });
        let physical = target.map(|i| {
            tag(&mut resources[i].categories, "animated-environment");
            resources[i].uses.push(record.id.clone());
            resources[i].id.clone()
        });
        link(
            record,
            if palette { "palette" } else { "texture-source" },
            physical,
            "Original staging extents cover both ends. The timer, condition, resident bytes and earlier writes determine the result.".into(),
        );
        link(
            record,
            "previous-frame",
            None,
            "Runtime transfers can read earlier destinations. No inverse from a rendered frame."
                .into(),
        );
    }
}
