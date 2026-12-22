use crate::{
    catalog::Geometry,
    interchange::{Edit, Edits, Error, Field, Package, verified},
    links,
};
use serde::Serialize;
use std::collections::{BTreeMap, BTreeSet};

#[derive(Debug, Serialize, PartialEq, Eq)]
pub struct Difference {
    pub offset: usize,
    pub before: u8,
    pub after: u8,
    pub mask: u8,
    pub owners: BTreeSet<String>,
}

#[derive(Debug)]
pub struct Replacement {
    pub bytes: Vec<u8>,
    pub differences: Vec<Difference>,
    pub consumers: BTreeSet<String>,
}

#[derive(Default)]
struct Plan {
    writes: BTreeMap<usize, Difference>,
    consumers: BTreeSet<String>,
}

impl Plan {
    fn propose(
        &mut self,
        source: &[u8],
        offset: usize,
        mask: u8,
        value: u8,
        owner: &str,
    ) -> Result<(), Error> {
        let before = *source.get(offset).ok_or(Error::Invalid("destination"))?;
        let diff = self.writes.entry(offset).or_insert_with(|| Difference {
            offset,
            before,
            after: before,
            mask: 0,
            owners: BTreeSet::new(),
        });
        let conflict = (diff.after ^ value) & diff.mask & mask;
        if conflict != 0 {
            return Err(Error::Conflict {
                offset,
                first: diff.owners.iter().cloned().collect::<Vec<_>>().join(", "),
                second: owner.into(),
            });
        }
        diff.after = (diff.after & !mask) | (value & mask);
        diff.mask |= mask;
        diff.owners.insert(owner.into());
        Ok(())
    }

    fn apply(self, source: &[u8]) -> Replacement {
        let mut bytes = source.to_vec();
        let differences = self
            .writes
            .into_values()
            .filter(|d| d.before != d.after)
            .collect::<Vec<_>>();
        for d in &differences {
            bytes[d.offset] = d.after;
        }
        Replacement {
            bytes,
            differences,
            consumers: self.consumers,
        }
    }
}

fn texture_field(original: &[u8], edit: &Edit) -> Result<(usize, u16, u16), Error> {
    use bof3_geometry::{Layout, QUAD_SIZE, Quad};
    let invalid = || Error::Invalid("texture binding");
    let mut row: [u8; QUAD_SIZE] = original.try_into().map_err(|_| invalid())?;
    let mut quad = Quad::read(original, 0).map_err(|_| invalid())?;
    let word = u16::try_from(edit.value).map_err(|_| invalid())?;
    let offset = match (&edit.field, edit.element) {
        (Field::TextureClut, None) if word & 0xfff0 == 0x78c0 => {
            quad.palette = word & 15;
            0
        }
        (Field::TextureUv, Some(i @ 0..=3)) => {
            quad.uv[i] = word.to_le_bytes();
            32 + 2 * i
        }
        _ => return Err(invalid()),
    };
    bof3_geometry::write(
        Layout {
            meshes: &[],
            placements: &[],
            quads: &[0],
        },
        original,
        bof3_geometry::Edits {
            meshes: &[],
            placements: &[],
            quads: &[quad],
        },
        &mut row,
    )
    .map_err(|_| invalid())?;
    Ok((
        offset,
        u16::MAX,
        u16::from_le_bytes([row[offset], row[offset + 1]]),
    ))
}

fn field(geometry: &Geometry, edit: &Edit) -> Result<(usize, u16, u16), Error> {
    use Field::*;
    let invalid = Error::Invalid("field, element or value");
    let v = edit.value;
    match (geometry, &edit.field, edit.element) {
        (Geometry::Quad(_), VertexX | VertexY | VertexZ, Some(i @ 0..=3)) => {
            let axis = match edit.field {
                VertexX => 0,
                VertexY => 1,
                _ => 2,
            };
            Ok((
                2 + 6 * i + 2 * axis,
                65535,
                i16::try_from(v).map_err(|_| invalid)? as u16,
            ))
        }
        (Geometry::Quad(_), U | V, Some(i @ 0..=3)) => Ok((
            32 + 2 * i + usize::from(edit.field == V),
            255,
            u16::from(u8::try_from(v).map_err(|_| invalid)?),
        )),
        (Geometry::Quad(_), Palette, None) if (0..16).contains(&v) => Ok((0, 15, v as u16)),
        (Geometry::Placement(_), Direction, None) if (0..8).contains(&v) => Ok((0, 7, v as u16)),
        (Geometry::Mesh(_), Lighting, None) if (0..2).contains(&v) => Ok((3, 128, (v as u16) << 7)),
        _ => Err(invalid),
    }
}

pub fn import(
    inputs: &[(&str, &[u8])],
    package: &Package,
    edit_bytes: &[u8],
) -> Result<BTreeMap<String, Replacement>, Error> {
    let archives = verified(inputs, package)?;
    let edits = Edits::read(edit_bytes, &package.manifest)?;
    let graph = links::dependencies(&archives).map_err(Error::Catalog)?;
    let mut records = BTreeMap::new();
    let mut plans = BTreeMap::new();
    let sources: BTreeMap<_, _> = inputs.iter().copied().collect();
    for a in &archives {
        let name = a.name.as_str();
        let data = sources[name];
        plans.insert(name, Plan::default());
        for entry in &a.entries {
            for obj in &entry.objects {
                records.insert(obj.record.id.as_str(), (name, data, entry.offset, obj));
            }
        }
    }
    for edit in edits.edits {
        let &(name, bytes, base, obj) = records
            .get(edit.record.as_str())
            .ok_or(Error::Invalid("edit owner"))?;
        let (relative, mask, value) = if matches!(edit.field, Field::TextureUv | Field::TextureClut)
        {
            if !matches!(obj.geometry, Geometry::Quad(_)) || obj.conditional_samples.is_none() {
                return Err(Error::Invalid("unqualified texture binding"));
            }
            let start = base
                .checked_add(obj.record.offset)
                .ok_or(Error::Invalid("quad offset"))?;
            let row = bytes
                .get(start..)
                .and_then(|s| s.get(..obj.record.size))
                .ok_or(Error::Invalid("quad extent"))?;
            texture_field(row, &edit)?
        } else {
            field(&obj.geometry, &edit)?
        };
        let owner = format!(
            "{} {:?} {:?}={}",
            edit.record, edit.field, edit.element, edit.value
        );
        let plan = plans.get_mut(name).ok_or(Error::Invalid("source"))?;
        for (i, (m, v)) in mask
            .to_le_bytes()
            .into_iter()
            .zip(value.to_le_bytes())
            .enumerate()
        {
            if m == 0 {
                continue;
            }
            if relative + i >= obj.record.size {
                return Err(Error::Invalid("field span"));
            }
            let offset = base
                .checked_add(obj.record.offset)
                .and_then(|o| o.checked_add(relative + i))
                .ok_or(Error::Invalid("field offset"))?;
            plan.propose(bytes, offset, m, v, &owner)?;
        }
        let mut pending = vec![obj.record.id.as_str()];
        while let Some(id) = pending.pop() {
            if plan.consumers.insert(id.into())
                && let Some(users) = graph.consumers.get(id)
            {
                pending.extend(users.iter().map(|edge| edge.consumer));
            }
        }
    }
    inputs
        .iter()
        .map(|&(name, bytes)| {
            let plan = plans.remove(name).ok_or(Error::Invalid("plan"))?;
            Ok((name.into(), plan.apply(bytes)))
        })
        .collect()
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn packed_texture_claims_both_bytes() {
        let bytes = [0u8; 40];
        let mut edit = Edit {
            record: "quad".into(),
            field: Field::TextureUv,
            element: Some(2),
            value: 0x0102,
        };
        assert_eq!(texture_field(&bytes, &edit).unwrap(), (36, 65535, 0x0102));
        assert!(texture_field(&bytes[..39], &edit).is_err());
        edit.field = Field::TextureClut;
        edit.element = None;
        edit.value = 0x78cf;
        assert_eq!(texture_field(&bytes, &edit).unwrap(), (0, 65535, 15));
        edit.value = 0x78d0;
        assert!(texture_field(&bytes, &edit).is_err());
    }
    #[test]
    fn masks_and_padding() {
        let bytes = [0xaa, 0x0f, 0x55];
        let mut plan = Plan::default();
        plan.propose(&bytes, 1, 0xf0, 0x80, "texture").unwrap();
        plan.propose(&bytes, 1, 3, 0, "object").unwrap();
        plan.propose(&bytes, 1, 1, 0, "alias").unwrap();
        assert!(matches!(
            plan.propose(&bytes, 1, 128, 0, "bad"),
            Err(Error::Conflict { offset: 1, .. })
        ));
        assert!(plan.propose(&bytes, 3, 1, 0, "past end").is_err());
        assert_eq!(plan.apply(&bytes).bytes, [0xaa, 0x8c, 0x55]);
        assert_eq!(Plan::default().apply(&bytes).bytes, bytes);
    }
}
