use crate::{
    Error, Result,
    area::{self, bytes, half},
    environment::Tint,
    record::{self, Binding, Builder},
    scene::tag,
};
use serde::{Deserialize, Serialize};

fn invalid() -> Error {
    Error::Invalid("invalid terrain decoration or selector".into())
}

#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct Decoration {
    pub offset: usize,
    pub anchor: [u8; 2],
    pub opcode: u8,
    #[serde(default, skip_serializing_if = "Vec::is_empty")]
    pub colors: Vec<[[u8; 3]; 4]>,
}

#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(tag = "kind", rename_all = "kebab-case", deny_unknown_fields)]
pub enum Draw {
    Strips {
        u: [u8; 2],
        v: [[u8; 2]; 2],
        repeats: u8,
        clut: u16,
    },
    Packed {
        words: Vec<u32>,
    },
    Solid {
        mask: u8,
        header: usize,
    },
    Shaded {
        condition: u16,
        quads: usize,
    },
    Trigger {
        group: usize,
    },
}

pub(crate) fn records(
    builder: &mut Builder<'_>,
    source: &[u8],
    document: &area::Document,
) -> Result<()> {
    let mut groups = std::collections::BTreeMap::<usize, Vec<String>>::new();
    for operation in area::switches(source)? {
        let size = if matches!(operation.opcode, 0 | 2) {
            12
        } else {
            8
        };
        let id = builder.add(
            "area-switch",
            operation.offset,
            size,
            format!("group-{:x}/cell-{}", operation.group, operation.cell),
        )?;
        groups.entry(operation.group).or_default().push(id.clone());
        if operation.opcode < 2 {
            for i in (4..size).step_by(4) {
                let word = builder.id("surface-word", operation.offset + i);
                builder.record_mut(&word).uses.push(id.clone());
                builder.edge(&id,"replacement-word",word,format!("Condition 0x{:04X}, branch {}, part {}. An empty resident slot skips the packet.",operation.condition,i/4-1,operation.part));
            }
        } else {
            let r = builder.record_mut(&id);
            r.pack = if operation.opcode == 2 {
                "fixed-cell-height-verified"
            } else {
                "fixed-cell-attribute-verified"
            }
            .into();
        }
        builder.record_mut(&id).binding = Some(Box::new(Binding::AreaSwitch { operation }));
    }
    let mut header = None;
    for tint in &document.tints {
        match tint {
            Tint::Base { .. } => {
                header =
                    Some(builder.add("surface-header-colors", 26, 4, "surface-header".into())?)
            }
            Tint::Header { offset, .. } => header = Some(builder.id("area-setup", *offset)),
            _ => {}
        }
    }
    for d in &document.decorations {
        let id = builder.add(
            "area-decoration",
            d.offset,
            4 + 32 * d.colors.len(),
            format!("anchor-{}-{}", d.anchor[0], d.anchor[1]),
        )?;
        let draw = d.draw(source)?;
        match &draw {
            Draw::Packed { words } => {
                for &word in words {
                    if let Some(span) = area::resolve(source, word)?.coordinate_read {
                        let coord = builder.add(
                            record::coordinate_kind(&span),
                            span.offset,
                            span.size,
                            id.clone(),
                        )?;
                        builder.edge(
                            &id,
                            "surface-coordinates",
                            coord,
                            format!("SLUS selector 0x{word:08X}"),
                        );
                    }
                }
            }
            Draw::Trigger { group } => {
                for target in groups.get(group).ok_or_else(invalid)? {
                    builder.record_mut(target).uses.push(id.clone());
                    builder.edge(
                        &id,
                        "trigger",
                        target.clone(),
                        "States 0x23 to 0x24, then 0x25 back to 0x23, switch the selected group."
                            .into(),
                    );
                }
            }
            Draw::Solid { header: offset, .. } => {
                let target = header.as_ref().ok_or_else(invalid)?;
                builder.record_mut(target).uses.push(id.clone());
                builder.edge(
                    &id,
                    "overlay-color",
                    target.clone(),
                    format!("RGB555 from header +0x{offset:X} after setup."),
                );
            }
            _ => {}
        }
        let r = builder.record_mut(&id);
        tag(&mut r.categories, "object-decoration");
        if d.opcode == 15 {
            tag(&mut r.categories, "animated-environment");
        }
        if matches!(draw, Draw::Trigger { .. }) {
            r.pack = "fixed-switch-trigger-verified".into();
        }
        r.binding = Some(Box::new(Binding::Decoration {
            opcode: d.opcode,
            anchor: d.anchor,
            draw,
        }));
    }
    Ok(())
}

impl Decoration {
    pub(crate) fn read(source: &[u8], offset: usize, anchor: [u8; 2], size: usize) -> Result<Self> {
        let opcode = source[offset + 3];
        let mut colors = Vec::new();
        if opcode == 0x21 {
            let (quads, tail) = bytes(source, offset + 4, size - 4)?.as_chunks::<32>();
            if quads.is_empty() || !tail.is_empty() {
                return Err(invalid());
            }
            for quad in quads {
                colors.push(std::array::from_fn(|i| {
                    let j = 16 + 4 * i;
                    [quad[j + 2], quad[j + 1], quad[j]]
                }));
            }
        } else if size != 4 {
            return Err(invalid());
        }
        let op = Self {
            offset,
            anchor,
            opcode,
            colors,
        };
        op.draw(source)?;
        Ok(op)
    }

    pub fn draw(&self, source: &[u8]) -> Result<Draw> {
        let word = half(source, self.offset)?;
        Ok(match self.opcode {
            1..=3 | 5..=7 | 9 | 0x31 => {
                let k = usize::from((self.opcode & 15) - 1);
                let top = [
                    0, 63, 0, 63, 0, 31, 32, 63, 80, 143, 32, 63, 80, 143, 0, 63, 0, 31,
                ];
                let bottom = [
                    31, 32, 31, 32, 15, 16, 47, 48, 111, 112, 47, 48, 111, 112, 31, 32, 15, 16,
                ];
                Draw::Strips {
                    u: [
                        [0, 63],
                        [0, 63],
                        [64, 95],
                        [80, 95],
                        [0, 79],
                        [64, 95],
                        [80, 143],
                        [0, 63],
                        [64, 95],
                    ][k],
                    v: std::array::from_fn(|i| [top[2 * k + i], bottom[2 * k + i]]),
                    repeats: if k == 1 { 2 } else { 3 },
                    clut: 0x78c0 + [0, 0, 0, 0, 14, 0, 11, 0, 0][k],
                }
            }
            4 => Draw::Packed {
                words: vec![0xb1800110],
            },
            15 => Draw::Packed {
                words: vec![0xba009124],
            },
            0x12 | 0x14 | 0x16 | 0x1a | 0x1c => Draw::Solid {
                mask: self.opcode & 7,
                header: 26 + usize::from((self.opcode - 16) >> 3) * 2,
            },
            0x21 => Draw::Shaded {
                condition: word as u16,
                quads: self.colors.len(),
            },
            0x23 => {
                let group = 4 * (half(source, 40)? + word);
                if !area::switches(source)?.iter().any(|s| s.group == group) {
                    return Err(invalid());
                }
                Draw::Trigger { group }
            }
            0x3f..=0x4a => {
                let k = usize::from(self.opcode - 0x3f) / 2;
                let words = [0xb1800007, 0xb1810007, 0xbd800006, 0xbd810006];
                let (start, n) = if k < 4 { (k, 1) } else { (2 * (k - 4), 2) };
                Draw::Packed {
                    words: words[start..start + n].to_vec(),
                }
            }
            _ => return Err(invalid()),
        })
    }

    pub fn strip_word(row: u8, timer: u32) -> Result<u32> {
        if row > 7 {
            return Err(invalid());
        }
        let shade = (63 - u32::from(row) * 8 - (timer & 7)) >> 2;
        Ok(0xba009124 | shade << 19)
    }

    pub(crate) fn write(&self, old: &Self, out: &mut [u8]) -> Result<()> {
        if self.offset != old.offset
            || self.anchor != old.anchor
            || self.colors.len() != old.colors.len()
        {
            return Err(invalid());
        }
        if self.opcode != old.opcode {
            let compatible = matches!(
                (old.draw(out)?, self.draw(out)?),
                (Draw::Strips { .. }, Draw::Strips { .. })
                    | (Draw::Solid { .. }, Draw::Solid { .. })
            ) || (0x3f..=0x4a).contains(&old.opcode)
                && (0x3f..=0x4a).contains(&self.opcode);
            if !compatible {
                return Err(invalid());
            }
            out[self.offset + 3] = self.opcode;
        }
        for (i, colors) in self.colors.iter().enumerate() {
            for (j, &[r, g, b]) in colors.iter().enumerate() {
                let at = self.offset + 20 + 32 * i + 4 * j;
                out[at..at + 3].copy_from_slice(&[b, g, r]);
            }
        }
        Ok(())
    }
}
