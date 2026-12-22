use serde::{Deserialize, Serialize};

pub const QUAD_SIZE: usize = 40;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct Error(&'static str);
impl std::fmt::Display for Error {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        write!(f, "area object: {}", self.0)
    }
}
impl std::error::Error for Error {}
type Result<T> = std::result::Result<T, Error>;

fn record(source: &[u8], offset: usize, length: usize) -> Result<&[u8]> {
    source
        .get(offset..)
        .and_then(|s| s.get(..length))
        .ok_or_else(|| invalid("selected record exceeds its payload"))
}

#[derive(Debug, PartialEq, Eq, Deserialize, Serialize)]
#[serde(deny_unknown_fields)]
pub struct Placement {
    pub offset: usize,
    pub selector: u8,
    pub direction: u8,
    pub position_q16: [u32; 2],
}

impl Placement {
    pub fn read(source: &[u8], offset: usize) -> Result<Self> {
        let row = record(source, offset, 14)?;
        if !matches!(row[0] >> 4, 10 | 11) || row[0] & 15 > 7 {
            return Err(invalid("invalid object placement"));
        }
        let axis = |i: usize| u32::from(row[i + 1]) << 16 | u32::from(row[i] != 0) << 15;
        Ok(Self {
            offset,
            selector: row[9],
            direction: row[0] & 15,
            position_q16: [axis(1), axis(3)],
        })
    }

    pub fn entity_address(&self, source: &[u8], next_slot: u8) -> Result<Option<u32>> {
        let row = record(source, self.offset, 14)?;
        Ok(match row[0] >> 4 {
            10 if next_slot < 30 => Some(0x80146888 + 152 * u32::from(next_slot)),
            10 => None,
            11 if row[11] < 4 => Some(0x80147a58 + 152 * u32::from(row[11])),
            _ => return Err(invalid("invalid object slot")),
        })
    }

    fn write(&self, bytes: &mut [u8]) -> Result<()> {
        if self.direction > 7 {
            return Err(invalid("direction exceeds the eight rotation entries"));
        }
        let row = &mut bytes[self.offset..self.offset + 14];
        row[0] = row[0] & 0xf0 | self.direction;
        row[9] = self.selector;
        for (i, axis) in [1, 3].into_iter().zip(self.position_q16) {
            if axis & 0xff007fff != 0 {
                return Err(invalid(
                    "use unsigned byte positions with whole or half cells",
                ));
            }
            let half = axis & 0x8000 != 0;
            if (row[i] != 0) != half {
                row[i] = u8::from(half);
            }
            row[i + 1] = (axis >> 16) as u8;
        }
        Ok(())
    }
}

#[derive(Debug, PartialEq, Eq, Deserialize, Serialize)]
#[serde(deny_unknown_fields)]
pub struct Mesh {
    pub offset: usize,
    pub count: u8,
    pub first_quad: u32,
    pub blend: Option<u8>,
    pub lighting: bool,
}

impl Mesh {
    pub fn read(source: &[u8], offset: usize) -> Result<Self> {
        let row = record(source, offset, 8)?;
        let flags = row[3];
        if !(1..128).contains(&row[0]) {
            return Err(invalid("invalid signed mesh count"));
        }
        Ok(Self {
            offset,
            count: row[0],
            first_quad: u32::from_le_bytes([row[4], row[5], row[6], row[7]]),
            blend: (flags & 64 != 0).then_some(flags & 3),
            lighting: flags & 128 != 0,
        })
    }

    pub fn page(&self, alternate: bool) -> u16 {
        let blend = u16::from(self.blend.unwrap_or(2));
        if alternate {
            0x2b | (blend << 7)
        } else {
            0x1b | (blend << 5)
        }
    }

    fn write(&self, old: &Self, originals: &[Self], bytes: &mut [u8]) -> Result<()> {
        if self.offset != old.offset
            || self.count == 0
            || self.count > old.count
            || self.blend.is_some_and(|v| v > 3)
        {
            return Err(invalid(
                "mesh locator, blend or packet allocation out of range",
            ));
        }
        let bounded = originals.iter().any(|m| {
            self.first_quad
                .checked_sub(m.first_quad)
                .is_some_and(|start| {
                    let delta = start as usize;
                    delta.is_multiple_of(QUAD_SIZE)
                        && delta / QUAD_SIZE + usize::from(self.count) <= usize::from(m.count)
                })
        });
        if !bounded {
            return Err(invalid("unqualified quad list"));
        }
        let row = &mut bytes[old.offset..old.offset + 8];
        row[0] = self.count;
        row[3] = (row[3] & 0x3c)
            | self.blend.map_or(row[3] & 3, |v| v | 64)
            | u8::from(self.lighting) << 7;
        row[4..].copy_from_slice(&self.first_quad.to_le_bytes());
        Ok(())
    }
}
#[derive(Debug, PartialEq, Eq, Deserialize, Serialize)]
#[serde(deny_unknown_fields)]
pub struct Quad {
    pub offset: usize,
    pub palette: u16,
    pub vertices: [[i16; 3]; 4],
    pub normal: [i16; 3],
    pub uv: [[u8; 2]; 4],
}

fn invalid(reason: &'static str) -> Error {
    Error(reason)
}

fn ranges(offsets: &[usize], size: usize) -> Result<()> {
    let mut previous_end = 0;
    for &offset in offsets {
        if offset < previous_end
            || offset % 4 != 0
            || offset.checked_add(QUAD_SIZE).is_none_or(|end| end > size)
        {
            return Err(invalid("overlapping, unaligned or truncated quad"));
        }
        previous_end = offset + QUAD_SIZE;
    }
    Ok(())
}

pub fn quads(offsets: &[usize], bytes: &[u8]) -> Result<Vec<Quad>> {
    ranges(offsets, bytes.len())?;
    offsets
        .iter()
        .map(|&offset| Quad::read(bytes, offset))
        .collect()
}

impl Quad {
    pub fn read(bytes: &[u8], offset: usize) -> Result<Self> {
        if !offset.is_multiple_of(4) {
            return Err(invalid("unaligned quad"));
        }
        let raw = record(bytes, offset, QUAD_SIZE)?;
        let palette = u16::from_le_bytes([raw[0], raw[1]]);
        if palette >= 16 {
            return Err(invalid("palette outside CLUT row 483"));
        }
        let triple = |start: usize| {
            std::array::from_fn(|i| {
                let base = start + 2 * i;
                i16::from_le_bytes([raw[base], raw[base + 1]])
            })
        };
        Ok(Quad {
            offset,
            palette,
            vertices: std::array::from_fn(|i| triple(2 + 6 * i)),
            normal: triple(26),
            uv: std::array::from_fn(|i| [raw[32 + 2 * i], raw[33 + 2 * i]]),
        })
    }
}

pub struct Layout<'a> {
    pub meshes: &'a [usize],
    pub placements: &'a [usize],
    pub quads: &'a [usize],
}

pub struct Edits<'a> {
    pub meshes: &'a [Mesh],
    pub placements: &'a [Placement],
    pub quads: &'a [Quad],
}

pub fn write(layout: Layout<'_>, original: &[u8], doc: Edits<'_>, bytes: &mut [u8]) -> Result<()> {
    if bytes.len() != original.len() {
        return Err(invalid("destination extent differs"));
    }
    ranges(layout.quads, original.len())?;
    if doc.quads.len() != layout.quads.len()
        || doc.placements.len() != layout.placements.len()
        || doc.meshes.len() != layout.meshes.len()
    {
        return Err(invalid("preserve mesh, placement and quad counts"));
    }
    if doc.meshes.is_empty() && doc.placements.is_empty() && doc.quads.is_empty() {
        return Ok(());
    }
    let mut staged = bytes.to_vec();
    apply(layout, original, doc, &mut staged)?;
    bytes.copy_from_slice(&staged);
    Ok(())
}

fn apply(layout: Layout<'_>, original: &[u8], doc: Edits<'_>, bytes: &mut [u8]) -> Result<()> {
    let before = layout
        .meshes
        .iter()
        .map(|&at| Mesh::read(original, at))
        .collect::<Result<Vec<_>>>()?;
    for (m, old) in doc.meshes.iter().zip(&before) {
        m.write(old, &before, bytes)?;
    }
    for (p, &offset) in doc.placements.iter().zip(layout.placements) {
        let old = Placement::read(original, offset)?;
        if p.offset != offset
            || doc.meshes.get(usize::from(p.selector)).is_none_or(|m| {
                before
                    .get(usize::from(old.selector))
                    .is_none_or(|prev| m.count > prev.count)
            })
        {
            return Err(invalid(
                "invalid placement or selected mesh exceeds original draw capacity",
            ));
        }
        p.write(bytes)?;
    }
    for (&offset, q) in layout.quads.iter().zip(doc.quads) {
        if q.offset != offset || q.palette >= 16 {
            return Err(invalid("changed quad locator or palette outside 0..15"));
        }
        let raw = &mut bytes[offset..offset + QUAD_SIZE];
        raw[..2].copy_from_slice(&q.palette.to_le_bytes());
        for (dst, word) in raw[2..32]
            .as_chunks_mut::<2>()
            .0
            .iter_mut()
            .zip(q.vertices.iter().flatten().chain(&q.normal))
        {
            dst.copy_from_slice(&word.to_le_bytes());
        }
        raw[32..].copy_from_slice(q.uv.as_flattened());
    }
    Ok(())
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn rejects_invalid_spans_and_fields() {
        let bytes = [0u8; 80];
        assert!(Placement::read(&bytes, usize::MAX).is_err());
        assert!(Mesh::read(&bytes, 73).is_err());
        assert!(Mesh::read(&bytes, 0).is_err());
        assert!(Quad::read(&bytes, 44).is_err());
        assert!(Quad::read(&bytes, 1).is_err());
        assert!(quads(&[0, 4], &bytes).is_err());
        assert!(Quad::read(&[16; 40], 0).is_err());
    }

    #[test]
    fn edits_preserve_unowned_fields_and_fail_atomically() {
        let mut original = [0u8; 64];
        original[0] = 0xa2;
        original[1] = 7;
        original[16] = 1;
        original[19] = 0xbd;
        original[24] = 15;
        original[26..28].copy_from_slice(&(-123i16).to_le_bytes());
        original[63] = 250;
        let mut placements = [Placement::read(&original, 0).unwrap()];
        let meshes = [Mesh::read(&original, 16).unwrap()];
        let mut polygons = quads(&[24], &original).unwrap();
        assert_eq!(placements[0].position_q16[0], 32768);
        assert_eq!(polygons[0].vertices[0][0], -123);
        assert_eq!(polygons[0].uv[3][1], 250);
        let mut output = original;
        let layout = || Layout {
            placements: &[0],
            meshes: &[16],
            quads: &[24],
        };
        write(
            layout(),
            &original,
            Edits {
                placements: &placements,
                meshes: &meshes,
                quads: &polygons,
            },
            &mut output,
        )
        .unwrap();
        assert_eq!(output, original);
        placements[0].direction = 5;
        polygons[0].palette = 16;
        assert!(
            write(
                layout(),
                &original,
                Edits {
                    placements: &placements,
                    meshes: &meshes,
                    quads: &polygons
                },
                &mut output
            )
            .is_err()
        );
        assert_eq!(output, original);
        polygons[0].palette = 3;
        write(
            layout(),
            &original,
            Edits {
                placements: &placements,
                meshes: &meshes,
                quads: &polygons,
            },
            &mut output,
        )
        .unwrap();
        let mut expected = original;
        expected[0] = 0xa5;
        expected[24] = 3;
        assert_eq!(output, expected);
    }
}
