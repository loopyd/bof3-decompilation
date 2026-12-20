use std::collections::BTreeMap;

use emi_ex_v2::image::ArchiveImage;
use serde::{Deserialize, Serialize};

use crate::{
    Error, Result,
    catalog::Resource,
    record::{self, Binding, Builder, CoordinateSpace, Record},
    scene::{Operation, link, tag},
};

const QUAD_SIZE: usize = 40;
const SCRIPT: u32 = 0x801f2c00;
const EXTERNAL: u32 = 0x80117000;
const US_COUNTS: [u8; 200] = [
    0, 5, 2, 0, 3, 0, 2, 0, 0, 2, 0, 0, 0, 1, 1, 1, 0, 1, 1, 0, 0, 1, 0, 0, 3, 4, 1, 1, 0, 0, 0, 2,
    1, 0, 2, 0, 0, 0, 0, 3, 4, 0, 0, 0, 3, 0, 0, 0, 3, 1, 1, 0, 2, 0, 1, 1, 0, 2, 1, 0, 0, 1, 0, 0,
    0, 0, 0, 4, 1, 1, 0, 0, 0, 0, 1, 0, 0, 3, 0, 0, 0, 0, 0, 1, 1, 0, 0, 2, 2, 0, 0, 0, 0, 0, 0, 1,
    1, 0, 0, 1, 1, 0, 0, 0, 2, 0, 1, 0, 3, 0, 0, 3, 0, 0, 0, 0, 0, 1, 1, 0, 0, 2, 1, 1, 0, 0, 1, 0,
    0, 0, 2, 0, 1, 1, 1, 6, 1, 0, 0, 0, 0, 0, 0, 0, 0, 3, 2, 0, 2, 2, 0, 1, 0, 0, 0, 0, 2, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 3, 0, 0, 1, 0, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 1, 0, 0, 0,
    0, 2, 0, 0, 0, 1, 0, 1,
];

#[derive(Debug, PartialEq, Eq, Deserialize, Serialize)]
#[serde(deny_unknown_fields)]
pub struct Placement {
    pub offset: usize,
    pub selector: u8,
    pub direction: u8,
    pub position_q16: [u32; 2],
}

impl Placement {
    pub(crate) fn read(source: &[u8], offset: usize) -> Result<Self> {
        let row = crate::area::bytes(source, offset, 14)?;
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
        let row = crate::area::bytes(source, self.offset, 14)?;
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
    pub(crate) fn read(source: &[u8], offset: usize) -> Result<Self> {
        let row = crate::area::bytes(source, offset, 8)?;
        let flags = row[3];
        if !(1..128).contains(&row[0]) {
            return Err(invalid("invalid signed mesh count"));
        }
        Ok(Self {
            offset,
            count: row[0],
            first_quad: u32::from_le_bytes(row[4..].try_into().unwrap()),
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

    pub fn packets(&self, available: usize) -> usize {
        let count = usize::from(self.count);
        if count * QUAD_SIZE <= available {
            count
        } else {
            0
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

fn invalid(reason: &str) -> Error {
    Error::Invalid(format!("area object: {reason}"))
}

fn ranges(resource: &Resource, size: usize) -> Result<()> {
    let mut previous_end = 0;
    for &offset in &resource.graphics.quads {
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

pub(crate) fn quads(resource: &Resource, bytes: &[u8]) -> Result<Vec<Quad>> {
    ranges(resource, bytes.len())?;
    let mut quads = Vec::new();
    for &offset in &resource.graphics.quads {
        let raw = &bytes[offset..offset + QUAD_SIZE];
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
        quads.push(Quad {
            offset,
            palette,
            vertices: std::array::from_fn(|i| triple(2 + 6 * i)),
            normal: triple(26),
            uv: std::array::from_fn(|i| [raw[32 + 2 * i], raw[33 + 2 * i]]),
        });
    }
    Ok(quads)
}

pub(crate) fn write(
    resource: &Resource,
    original: &[u8],
    doc: &crate::graphics::Document,
    bytes: &mut [u8],
) -> Result<()> {
    let layout = &resource.graphics;
    ranges(resource, original.len())?;
    if doc.quads.len() != layout.quads.len()
        || doc.placements.len() != layout.placements.len()
        || doc.meshes.len() != layout.meshes.len()
    {
        return Err(invalid("preserve mesh, placement and quad counts"));
    }
    let before = layout
        .meshes
        .iter()
        .map(|&at| Mesh::read(original, at))
        .collect::<Result<Vec<_>>>()?;
    for (m, old) in doc.meshes.iter().zip(&before) {
        m.write(old, &before, bytes)?;
    }
    for (p, &offset) in doc.placements.iter().zip(&layout.placements) {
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
    for (&offset, q) in resource.graphics.quads.iter().zip(&doc.quads) {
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

fn bind(record: &mut Record, value: Binding) {
    record.categories = vec!["object-decoration".into()];
    record.evidence_status = "conditional".into();
    record.binding = Some(Box::new(value));
}

fn placements(builder: &mut Builder<'_>, ops: &[Operation<'_>], meshes: &[String]) -> Result<()> {
    for op in ops.iter().filter(|op| matches!(op.data[0] >> 4, 10 | 11)) {
        let selector = op.data[9];
        let target = meshes
            .get(usize::from(selector))
            .ok_or_else(|| invalid("missing selected mesh"))?;
        let id = builder.add(
            "object-placement",
            op.offset,
            op.data.len(),
            format!("mesh-{selector}"),
        )?;
        builder.record_mut(target).uses.push(id.clone());
        let record = builder.record_mut(&id);
        let placement = Placement::read(op.data, 0)?;
        let handler = op.data[0] >> 4;
        placement.entity_address(op.data, 0)?;
        bind(
            record,
            Binding::ObjectPlacement {
                selector,
                handler,
                direction: placement.direction,
                slot: (handler == 11).then_some(op.data[11]),
                position_q16: placement.position_q16,
                guards: op.guards.clone(),
            },
        );
        record
            .evidence
            .push("SLUS_004.22@0x8015477C,0x8015B410:Q16-position-height-zero-outside".into());
        link(record,"mesh",Some(target.clone()),if handler==10{
            "After guards, allocate below 30 slots at 0x80146888. A full list skips the draw. Byte 9 selects directory[2] + 8 * selector."
        }else{
            "After guards, byte 11 selects the 152-byte slot at 0x80147A58. Byte 9 selects directory[2] + 8 * selector."
        }.into());
    }
    Ok(())
}

fn geometry(
    image: &ArchiveImage,
    resources: &mut [Resource],
    entry: usize,
    uses: BTreeMap<usize, Vec<String>>,
) -> Result<Vec<Record>> {
    let resource = &mut resources[entry];
    tag(&mut resource.categories, "object-decoration");
    if resource.load_argument == Some(EXTERNAL) {
        resource.kind = "object-geometry".into();
        resource.storage = "us-object-quads".into();
        resource.decode = "quad-layout-verified".into();
        resource.evidence_status = "consumer-qualified".into();
        resource.findings = vec![
            "Only the linked quad lists are editable here. The initializer owns their mesh selectors.".into(),
        ];
    }
    resource.graphics.quads = uses.keys().copied().collect();
    resource.pack = "object-quad-edits-verified".into();
    resource
        .evidence
        .push("SLUS_004.22@0x8015AF08,0x8015B200:40-byte-quad".into());
    let raw = image.entry(entry)?;
    let doc = crate::graphics::decode(resource, raw)?;
    if crate::graphics::encode(resource, raw, &doc)? != raw {
        return Err(invalid("quad inverse differs"));
    }
    let pages = crate::vram::Pages::new(resources)?;
    let texture = pages
        .page(0x1b)
        .ok_or_else(|| invalid("incomplete local object page"))?;
    let mut builder = Builder::new(&resources[entry], raw, CoordinateSpace::EntryPayload);
    for quad in doc.quads {
        let id = builder.add(
            "object-quad",
            quad.offset,
            QUAD_SIZE,
            uses[&quad.offset][0].clone(),
        )?;
        let record = builder.record_mut(&id);
        record.uses.clone_from(&uses[&quad.offset]);
        let clut = 0x78c0 | quad.palette;
        bind(record, Binding::ObjectQuad { clut, uv: quad.uv });
        let palette = pages
            .palette(clut, 16)
            .ok_or_else(|| invalid("incomplete object palette"))?;
        link(
            record,
            "texture",
            Some(resources[texture].id.clone()),
            "Four-bit page (704,256) for all corner orders. Retain the preceding page on bypass."
                .into(),
        );
        link(
            record,
            "palette",
            Some(resources[palette].id.clone()),
            format!("CLUT 0x{clut:04x} before palette changes"),
        );
    }
    let records = builder.finish();
    for upload in resources
        .iter_mut()
        .filter(|r| r.upload.is_some() || r.palette_upload.is_some())
    {
        for rec in &records {
            if rec
                .dependencies
                .iter()
                .any(|edge| edge.target.as_ref() == Some(&upload.id))
            {
                tag(&mut upload.categories, "object-decoration");
                upload.uses.push(rec.id.clone());
            }
        }
    }
    Ok(records)
}

pub(crate) fn annotate(
    image: &ArchiveImage,
    resources: &mut [Resource],
    script: usize,
    area: u16,
    directory: usize,
    ops: &[Operation<'_>],
) -> Result<Vec<Record>> {
    let count = US_COUNTS[usize::from(area)];
    if count == 0 {
        if ops.iter().any(|op| matches!(op.data[0] >> 4, 10 | 11)) {
            return Err(invalid("missing descriptor table"));
        }
        return Ok(Vec::new());
    }
    let raw = image.entry(script)?;
    let pointer = raw
        .get(directory + 8..directory + 12)
        .ok_or_else(|| invalid("missing directory pointer"))?;
    let table = u32::from_le_bytes(pointer.try_into().unwrap())
        .checked_sub(SCRIPT)
        .ok_or_else(|| invalid("invalid directory pointer"))? as usize;
    if table + 8 * usize::from(count) > directory {
        return Err(invalid("descriptor table exceeds script"));
    }
    tag(&mut resources[script].categories, "object-decoration");
    resources[script].graphics.meshes = (0..usize::from(count)).map(|i| table + 8 * i).collect();
    resources[script].graphics.placements = ops
        .iter()
        .filter(|op| matches!(op.data[0] >> 4, 10 | 11))
        .map(|op| op.offset)
        .collect();
    resources[script].evidence.extend([
        "SLUS_004.22@0x8014C14C,0x8015AD00:entity-24-bit-6-and-packet-limit".into(),
        "SLUS_004.22@0x8015AE58,0x8015B184,0x8015B21C:blend-and-normal-lighting".into(),
    ]);
    let mut builder = Builder::new(&resources[script], raw, CoordinateSpace::EntryPayload);
    let mut meshes = Vec::new();
    let mut uses: BTreeMap<usize, BTreeMap<usize, Vec<String>>> = BTreeMap::new();
    for selector in 0..count {
        let offset = table + 8 * usize::from(selector);
        let row = &raw[offset..offset + 8];
        let mesh = Mesh::read(raw, offset)?;
        let n = mesh.count;
        let flags = row[3];
        let pointer = mesh.first_quad;
        let (entry, start) = if pointer >= SCRIPT {
            let start = (pointer - SCRIPT) as usize;
            if start + usize::from(n) * QUAD_SIZE > table {
                return Err(invalid("inline geometry exceeds allocation"));
            }
            (script, start)
        } else {
            let entry = resources
                .iter()
                .position(|r| r.emi_type == Some(0) && r.load_argument == Some(EXTERNAL))
                .ok_or_else(|| invalid("missing external geometry"))?;
            let start = pointer
                .checked_sub(EXTERNAL)
                .filter(|offset| *offset >= 4)
                .ok_or_else(|| invalid("invalid external geometry pointer"))?
                as usize;
            (entry, start)
        };
        let id = builder.add(
            "object-mesh",
            offset,
            8,
            format!("area-{area}/mesh-{selector}"),
        )?;
        let record = builder.record_mut(&id);
        bind(
            record,
            Binding::ObjectMesh {
                selector,
                count: n,
                flags,
                page: mesh.page(false),
                alternate_page: mesh.page(true),
                first_quad: pointer,
            },
        );
        for i in 0..usize::from(n) {
            let address = start + i * QUAD_SIZE;
            let target = record::entry_id(&resources[entry].id, "object-quad", address);
            uses.entry(entry)
                .or_default()
                .entry(address)
                .or_default()
                .push(id.clone());
            link(record, "mesh-quad", Some(target), format!("quad {i}"));
        }
        meshes.push(id);
    }
    placements(&mut builder, ops, &meshes)?;
    let mut result = builder.finish();
    for (entry, layouts) in uses {
        result.extend(geometry(image, resources, entry, layouts)?);
    }
    for row in &mut result {
        if matches!(row.kind.as_str(), "object-placement" | "object-mesh") {
            for dep in &mut row.dependencies {
                dep.status = "verified".into();
            }
        }
    }
    Ok(result)
}
