use std::collections::BTreeMap;

use crate::{
    Error, Result,
    catalog::{Dependency, Resource},
    digest::sha256_hex,
    record::{Binding, Builder, CoordinateSpace, Record},
    scene::{link, tag},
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
    let mut code = crate::area::bytes(source, entry, 0x74c)?.to_vec();
    let address = u16::from_le_bytes([code[0xbc], code[0xbd]]);
    for j in [
        0xbc, 0xd0, 0xe4, 0xf8, 0x250, 0x294, 0x2c4, 0x2f8, 0x368, 0x3ac, 0x3dc, 0x40c,
    ] {
        let operand = &mut code[j..j + 2];
        let delta = u16::from_le_bytes(operand.try_into().unwrap())
            .checked_sub(address)
            .ok_or_else(invalid)?;
        operand.copy_from_slice(&delta.to_le_bytes());
    }
    for j in [
        0x1bc, 0x22c, 0x270, 0x2a0, 0x2a8, 0x2d0, 0x2d8, 0x344, 0x388, 0x3b8, 0x3c0, 0x3e8, 0x3f0,
        0x4b0, 0x4cc, 0x72c, 0x744,
    ] {
        let op = &mut code[j..j + 4];
        let local = u32::from_le_bytes(op.try_into().unwrap())
            .checked_sub((0x2c00 + entry as u32) / 4)
            .ok_or_else(invalid)?;
        op.copy_from_slice(&local.to_le_bytes());
    }
    let offset = usize::from(address.checked_sub(0x2c00).ok_or_else(invalid)?);
    let data = crate::area::bytes(source, offset, 132)?;
    if !matches!(
        sha256_hex(&code).as_str(),
        "f1f9fdaed2e224d6f743b596dd2af7932b44c5bbacb4c94c02efada3908ece41"
            | "a8cfc118b722551c46173131abc54cfa17a63ebfe68146f5122971244ba7d359"
    ) || sha256_hex(&data[..112])
        != "81e7e8eb208f98670cdd75ded26cfbad9e199897992802af0d5c1eae9953fa9f"
        || data[114..116] != [31, 128]
        || data[118..120] != [31, 128]
    {
        return Err(invalid());
    }
    Ok(offset)
}

#[derive(Clone, Copy, Debug, PartialEq, Eq, serde::Serialize, serde::Deserialize)]
#[serde(deny_unknown_fields)]
pub struct Marker {
    pub selector: u8,
    pub size: [u8; 2],
    pub uv: [u8; 2],
}

fn metric(row: &[u8], selector: u8) -> Marker {
    Marker {
        selector,
        size: [row[0], row[1]],
        uv: [row[2], row[3]],
    }
}

pub(crate) fn decode(source: &[u8], offset: Option<usize>) -> Result<Vec<Marker>> {
    let Some(offset) = offset else {
        return Ok(Vec::new());
    };
    let data = crate::area::bytes(source, offset, 132)?;
    Ok((0..16)
        .chain(18..20)
        .map(|i| metric(&data[usize::from(i) * 4..], i))
        .collect())
}

pub(crate) fn write(bytes: &mut [u8], offset: Option<usize>, markers: &[Marker]) -> Result<()> {
    let original = decode(bytes, offset)?;
    if markers.len() != original.len() {
        return Err(invalid());
    }
    if let Some(offset) = offset {
        for (old, m) in original.iter().zip(markers) {
            if m.selector != old.selector
                || m.size.contains(&0)
                || usize::from(m.uv[0]) + usize::from(m.size[0]) > 128
                || usize::from(m.uv[1]) + usize::from(m.size[1]) > 256
            {
                return Err(Error::Invalid(
                    "world marker exceeds resident 128 by 256 strip or changes selector".into(),
                ));
            }
            let p = offset + 4 * usize::from(m.selector);
            bytes[p..p + 2].copy_from_slice(&m.size);
            bytes[p + 2..p + 4].copy_from_slice(&m.uv);
        }
    }
    Ok(())
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Layer {
    pub marker: Marker,
    pub position: [i16; 2],
    pub mask_row: Option<u8>,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Panel {
    Caption,
    Controls {
        cell: u8,
        assignments: [u16; 2],
        flags_6258: u16,
        flags_625a: u16,
        mode: u8,
    },
}

impl Panel {
    pub fn layers(
        self,
        source: &[u8],
        offset: usize,
        visibility: u8,
        [x, y]: [i16; 2],
    ) -> Result<Vec<Layer>> {
        let mut out = Vec::new();
        if visibility & 0x1b == 0 {
            return Ok(out);
        }
        let data = crate::area::bytes(source, offset, 132)?;
        let mut draw = |selector: u8, dx, dy, mask_row| -> Result<()> {
            let row = crate::area::bytes(data, 4 * usize::from(selector), 4)?;
            out.push(Layer {
                marker: metric(row, selector),
                position: [x.wrapping_add(dx), y.wrapping_add(dy)],
                mask_row,
            });
            Ok(())
        };
        match self {
            Self::Caption => {
                draw(4, 0, 0, None)?;
                draw(5, 128, 0, None)?;
            }
            Self::Controls {
                cell,
                assignments,
                flags_6258,
                flags_625a,
                mode,
            } => {
                draw(0, 0, 0, None)?;
                let active = !matches!(cell, 0xa0 | 0xa1);
                let override_flag = flags_625a & 0x1000 != 0;
                for (i, word) in assignments.into_iter().enumerate() {
                    let enabled = active && (i != 0 || cell != 0xae && !override_flag);
                    if enabled {
                        draw(1 + i as u8, 48, 16 * i as i16, None)?;
                    }
                    for n in 0..6 + 2 * i {
                        let at = 88 + n * 4;
                        if u16::from_le_bytes([data[at], data[at + 1]]) & word != 0 {
                            let selector = data[at + 2].wrapping_add(u8::from(enabled));
                            draw(selector, 56, 8 + 8 * i as i16, Some(n as u8))?;
                            break;
                        }
                    }
                }
                if matches!(
                    cell,
                    0xc0 | 0xa0 | 0xa1 | 0xae | 0xaf | 0x91 | 0x26..=0x29 | 0x2c
                ) || override_flag
                    || mode & 127 == 12
                    || flags_6258 & 0x4000 != 0
                {
                    draw(3, 48, 24, None)?;
                }
            }
        }
        Ok(out)
    }
}

pub(crate) fn qualify(resources: &mut [Resource]) -> Result<()> {
    let mut gates = Vec::new();
    for (path, index, rule) in [
        (
            crate::sources::RELEASE,
            None,
            "0x8014EB20 and 0x8017F56C install nine assignments. 0x80166CB0 reads the current map cell.",
        ),
        (
            "BIN/ETC/GAME.EMI",
            Some(0),
            "0x801B6610 tests the cell against the terminated list at 0x801CD2A4 for selector 3.",
        ),
        (
            "BIN/ETC/START.EMI",
            Some(8),
            "0x801E216C remaps six buttons. 0x801E5FF8 restores nine assignments or installs defaults.",
        ),
        (
            "BIN/ETC/STATUS.EMI",
            Some(0),
            "0x801E216C and 0x801E5FF8 share the START assignment and restore paths.",
        ),
    ] {
        let resource = resources
            .iter()
            .find(|r| r.source == path && r.entry == index)
            .ok_or_else(invalid)?;
        gates.push(Dependency {
            kind: "marker-state".into(),
            target: Some(resource.id.clone()),
            status: "verified".into(),
            reason: rule.into(),
        });
    }
    for archive in resources.chunk_by_mut(|a, b| a.source == b.source) {
        let Some(script) = archive
            .iter_mut()
            .find(|r| r.graphics.marker_table.is_some())
        else {
            continue;
        };
        let id = script.id.clone();
        let masks = script
            .dependencies
            .iter_mut()
            .find(|d| d.kind == "marker-mask-tail" && d.target.as_ref() == Some(&id))
            .ok_or_else(invalid)?;
        masks.status = "verified".into();
        script.dependencies.extend_from_slice(&gates);
        let overlay = archive
            .iter_mut()
            .find(|r| {
                r.area_surface
                    .as_ref()
                    .and_then(|a| a.request.as_ref())
                    .is_some()
            })
            .ok_or_else(invalid)?;
        let dependency = overlay
            .dependencies
            .iter_mut()
            .find(|d| d.kind == "area-overlay" && d.target.as_ref() == Some(&id))
            .ok_or_else(invalid)?;
        dependency.status = "verified".into();
    }
    Ok(())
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
    resources[script].graphics.marker_table = Some(offset);
    let pages = crate::vram::Pages::new(resources)?;
    let texture = pages.rectangle([768, 256], [64, 256]).ok_or_else(invalid)?;
    let palette = pages.palette(0x7b80, 256).ok_or_else(invalid)?;
    let original = crate::graphics::decode(&resources[script], source)?;
    if crate::graphics::encode(&resources[script], source, &original)? != source {
        return Err(invalid());
    }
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
                reason: "Local world HUD in the selected AREA overlay. Both panels skip visibility masks with no bits in 0x1b.".into(),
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
        record.uses.push(
            if mask.is_some() {
                "first matching assignment mask and cell variant"
            } else {
                "visibility, panel and cell flags"
            }
            .into(),
        );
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
            alternate_page: 0x22c,
            clut: 0x7b80,
            uv: [u, v],
            size: [width, height],
        }));
        link(
            record,
            "texture-source",
            Some(resources[texture].id.clone()),
            "Pages 0x9c and 0x22c share the first 128 indexed columns at (768,256).".into(),
        );
        link(
            record,
            "palette",
            Some(resources[palette].id.clone()),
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
                status: "conditional".into(),
                target: Some(script_id.clone()),
                reason: format!("At +0x{:x}, scan six or eight masks in order. Six valid assignments win before the two pointer reads. Other saved words may select fixed bytes 31/32 or no layer.",offset+88),
            });
        }
    }
    Ok(result)
}
