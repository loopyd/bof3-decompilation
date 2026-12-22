use std::collections::BTreeMap;

use bof3_geometry::{Mesh, Placement, QUAD_SIZE};
use emi_ex_v2::image::ArchiveImage;

use crate::{
    Error, Result,
    catalog::Resource,
    catalog::record::{self, Binding, Builder, CoordinateSpace, Record},
    readers::combat::scene::{Operation, link, tag},
};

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

fn invalid(reason: &str) -> Error {
    Error::Invalid(format!("area object: {reason}"))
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
    let doc = crate::readers::combat::graphics::decode(resource, raw)?;
    if crate::readers::combat::graphics::encode(resource, raw, &doc)? != raw {
        return Err(invalid("quad inverse differs"));
    }
    let pages = crate::readers::exploration::vram::Pages::new(resources)?;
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
