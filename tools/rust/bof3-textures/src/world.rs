use std::collections::BTreeMap;

use crate::{
    Error, Result,
    catalog::{Dependency, Resource},
    digest::sha256_hex,
    record::{Binding, Builder, CoordinateSpace, Record},
    scene::{contains, link, palette_contains, tag},
};

const EMITTERS: [(u16, usize); 11] = [
    (16, 0xdd8),
    (33, 0xd0c),
    (45, 0xdd8),
    (65, 0xe10),
    (87, 0xe0c),
    (88, 0x193c),
    (104, 0xe9c),
    (115, 0xddc),
    (121, 0xdf0),
    (151, 0xd48),
    (152, 0xc9c),
];

fn invalid() -> Error {
    Error::Invalid("world marker code or table differs from the qualified overlay".into())
}

fn table(source: &[u8], entry: usize) -> Result<usize> {
    let mut code = source
        .get(entry..entry + 0x128)
        .ok_or_else(invalid)?
        .to_vec();
    let address = usize::from(u16::from_le_bytes([code[0xbc], code[0xbd]]));
    for i in 0..4 {
        let start = 0xbc + i * 20;
        let operand = &mut code[start..start + 2];
        if usize::from(u16::from_le_bytes([operand[0], operand[1]])) != address + i {
            return Err(invalid());
        }
        operand.fill(0);
    }
    let offset = address.checked_sub(0x2c00).ok_or_else(invalid)?;
    let data = source.get(offset..offset + 112).ok_or_else(invalid)?;
    if sha256_hex(&code) != "365fd346ccfb05439cb8aa318cfcf40e408943428d91274229f2f3a840ecb6a1"
        || sha256_hex(data) != "81e7e8eb208f98670cdd75ded26cfbad9e199897992802af0d5c1eae9953fa9f"
    {
        return Err(invalid());
    }
    let jal = 0x0c00_0000 | ((0x801f2c00u32 + entry as u32) >> 2 & 0x03ff_ffff);
    for call in [
        0x1bc, 0x22c, 0x2a0, 0x2d0, 0x344, 0x3b8, 0x3e8, 0x4b0, 0x72c, 0x744,
    ] {
        if source.get(entry + call..entry + call + 4) != Some(jal.to_le_bytes().as_slice()) {
            return Err(invalid());
        }
    }
    Ok(offset)
}

pub(crate) fn markers(
    area: u16,
    script: usize,
    source: &[u8],
    resources: &mut [Resource],
    records: &mut [Record],
) -> Result<Vec<Record>> {
    let Some(&(_, entry)) = EMITTERS.iter().find(|(i, _)| *i == area) else {
        return Ok(Vec::new());
    };
    let offset = table(source, entry)?;
    let mut selectors: BTreeMap<u8, Option<u16>> = (0..6).map(|i| (i, None)).collect();
    for row in source[offset + 88..offset + 112].as_chunks::<4>().0 {
        let mask = u16::from_le_bytes([row[0], row[1]]);
        selectors.insert(row[2], Some(mask));
        selectors.insert(row[2] + 1, Some(mask));
    }
    let script_id = resources[script].id.clone();
    for resource in resources.iter_mut() {
        if resource.area_surface.is_some() || resource.entry == Some(script) {
            tag(&mut resource.categories, "world-map");
            resource.evidence.push(format!(
                "{}@0x{:08X}:world-hud-emitter",
                script_id,
                0x801f2c00 + entry
            ));
        }
        if resource.area_surface.is_some() {
            resource.dependencies.push(Dependency {
                kind: "area-overlay".into(),
                target: Some(script_id.clone()),
                status: "conditional".into(),
                reason: "This area's local overlay contains the world HUD. Other regions' uploads and transition state require separate evidence.".into(),
            });
        }
    }
    for record in records
        .iter_mut()
        .filter(|r| r.categories.iter().any(|c| c == "area-terrain"))
    {
        tag(&mut record.categories, "world-map");
    }
    let mut builder = Builder::new(&resources[script], source, CoordinateSpace::EntryPayload);
    for (selector, mask) in selectors {
        let start = offset + 4 * usize::from(selector);
        let [width, height, u, v] = source[start..start + 4].try_into().unwrap();
        let id = builder.add(
            "world-marker",
            start,
            4,
            format!("area-{area}/metric-{selector}"),
        )?;
        let record = builder.record_mut(&id);
        record.categories = vec!["interface".into(), "world-map".into()];
        record.pack = "preservation-only".into();
        record.evidence_status = "conditional".into();
        record.evidence.push(format!(
            "0x{:08X}:relocated-width-height-u-v",
            0x801f2c00 + entry
        ));
        record.binding = Some(Box::new(Binding::WorldMarker {
            area,
            selector,
            mask,
            page: 0x9c,
            clut: 0x7b80,
            uv: [u, v],
            size: [width, height],
        }));
        let texture = resources.iter().find(|r| {
            contains(r, 768 + usize::from(u) / 2, 256 + usize::from(v))
                && contains(
                    r,
                    768 + (usize::from(u) + usize::from(width) - 1) / 2,
                    255 + usize::from(v) + usize::from(height),
                )
        });
        let palette = resources.iter().find(|r| palette_contains(r, 0x7b80));
        link(
            record,
            "texture-source",
            texture.map(|r| r.id.clone()),
            "Normal page 0x9c, 8-bit sprite footprint if the local upload remains active.".into(),
        );
        link(
            record,
            "palette",
            palette.map(|r| r.id.clone()),
            "Staged row 494, columns 0..255 before intervening changes.".into(),
        );
    }
    let result = builder.finish();
    for resource in resources {
        if matches!(resource.load_argument, Some(0x0a081000 | 0x80033e00)) {
            tag(&mut resource.categories, "world-map");
        }
        for record in &result {
            if record
                .dependencies
                .iter()
                .any(|edge| edge.target.as_ref() == Some(&resource.id))
            {
                tag(&mut resource.categories, "interface");
                resource.uses.push(record.id.clone());
            }
        }
        if resource.id == script_id {
            resource.dependencies.push(Dependency {
                kind: "marker-mask-tail".into(),
                status: "unresolved".into(),
                target: None,
                reason: "Six rows are shared by the six- and eight-iteration scans. Later reads overlap the subsequent pointer table. Their selectors are not qualified metrics.".into(),
            });
        }
    }
    Ok(result)
}
