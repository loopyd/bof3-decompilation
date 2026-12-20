use std::collections::BTreeMap;

use emi_ex_v2::image::ArchiveImage;
use serde::{Deserialize, Serialize};

use crate::{
    Error, Result,
    catalog::Resource,
    record::{self, Binding, Builder, CoordinateSpace, Record},
    scene::{self, Operation, link, tag},
};

const SCHEMA: &str = "bof3.object-quads/v1";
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
pub struct Document {
    pub schema: String,
    pub quads: Vec<Quad>,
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
    for &offset in &resource.object_quads {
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

pub fn decode(resource: &Resource, bytes: &[u8]) -> Result<Document> {
    ranges(resource, bytes.len())?;
    let mut quads = Vec::new();
    for &offset in &resource.object_quads {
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
    Ok(Document {
        schema: SCHEMA.into(),
        quads,
    })
}

pub fn encode(resource: &Resource, original: &[u8], doc: &Document) -> Result<Vec<u8>> {
    ranges(resource, original.len())?;
    if doc.schema != SCHEMA || doc.quads.len() != resource.object_quads.len() {
        return Err(invalid("schema and physical quad count are fixed"));
    }
    let mut bytes = original.to_vec();
    for (&offset, q) in resource.object_quads.iter().zip(&doc.quads) {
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
    Ok(bytes)
}

fn bind(record: &mut Record, value: Binding) {
    record.categories = vec!["object-decoration".into()];
    record.evidence_status = "conditional".into();
    if record.kind != "object-quad" {
        record.pack = "preservation-only".into();
    }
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
        let record = builder.record_mut(&id);
        let position =
            |i: usize| (u32::from(op.data[i + 1]) << 16) | (u32::from(op.data[i] != 0) << 15);
        bind(
            record,
            Binding::ObjectPlacement {
                selector,
                handler: op.data[0] >> 4,
                position_q16: [position(1), position(3)],
                guards: op.guards.clone(),
            },
        );
        link(record,"mesh",Some(target.clone()),"Initializer byte 9 selects directory[2] + 8 * selector if the branch and allocation succeed".into());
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
            "Header and active placements are preserved. Other consumers remain unresolved.".into(),
        ];
    }
    resource.object_quads = uses.keys().copied().collect();
    resource.pack = "object-quad-edits-verified".into();
    resource
        .evidence
        .push("SLUS_004.22@0x8015AF08,0x8015B200:40-byte-quad".into());
    let raw = image.entry(entry)?;
    let doc = decode(resource, raw)?;
    if encode(resource, raw, &doc)? != raw {
        return Err(invalid("quad inverse differs"));
    }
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
        let texture = resources.iter().find(|r| {
            quad.uv
                .iter()
                .all(|&[u, v]| scene::contains(r, 704 + usize::from(u) / 4, 256 + usize::from(v)))
        });
        let palette = resources.iter().find(|r| scene::palette_contains(r, clut));
        link(
            record,
            "texture",
            texture.map(|r| r.id.clone()),
            "Four-bit page at (704,256), conditional on residency".into(),
        );
        link(
            record,
            "palette",
            palette.map(|r| r.id.clone()),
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
    let mut builder = Builder::new(&resources[script], raw, CoordinateSpace::EntryPayload);
    let mut meshes = Vec::new();
    let mut uses: BTreeMap<usize, BTreeMap<usize, Vec<String>>> = BTreeMap::new();
    for selector in 0..count {
        let offset = table + 8 * usize::from(selector);
        let row = &raw[offset..offset + 8];
        let n = row[0];
        if !(1..128).contains(&n) {
            return Err(invalid("invalid signed count"));
        }
        let flags = row[3];
        let blend = if flags & 0x40 != 0 { flags & 3 } else { 2 };
        let page = 0x1b | (u16::from(blend) << 5);
        let pointer = u32::from_le_bytes(row[4..].try_into().unwrap());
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
                page,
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
    Ok(result)
}
