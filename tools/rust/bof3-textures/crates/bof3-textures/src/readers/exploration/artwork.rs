use std::collections::BTreeMap;

use emi_ex_v2::image::ArchiveImage;

use crate::{
    Result,
    catalog::Resource,
    catalog::record::{Binding, Record},
    codecs::formats,
    digest::{sha256, sha256_hex},
    readers::combat::{
        resident,
        scene::{link, tag},
        sprite_definition::Definition,
    },
};

pub(crate) struct Atlas<'a> {
    bank: &'a [u8],
    indices: Vec<u8>,
    colors: Vec<u16>,
}

impl<'a> Atlas<'a> {
    pub(crate) fn read(
        image: &'a ArchiveImage,
        resources: &[Resource],
        bank: usize,
    ) -> Result<Option<Self>> {
        let Some((texture, upload)) = resources.iter().enumerate().find_map(|(slot, r)| {
            r.upload
                .as_ref()
                .filter(|u| {
                    (u.x_words, u.y, u.chunks_per_row, u.chunks) == (448, 0, 16, 128)
                        && u.skipped_chunks.is_empty()
                })
                .map(|u| (slot, u))
        }) else {
            return Ok(None);
        };
        let Some((colors, palette)) = resources.iter().enumerate().find_map(|(slot, r)| {
            r.palette_upload
                .as_ref()
                .filter(|p| (p.vram_x_words, p.vram_y) == (0, 496))
                .map(|p| (slot, p))
        }) else {
            return Ok(None);
        };
        Ok(Some(Self {
            bank: image.entry(bank)?,
            indices: formats::indices(&upload.linear_words(image.entry(texture)?)?, 8)?,
            colors: palette.decode_words(image.entry(colors)?)?,
        }))
    }

    pub(crate) fn signature(
        &self,
        document: &resident::Document,
        d: &Definition,
        clut: u16,
    ) -> Option<String> {
        if d.indexed_8bit == 0 || d.page >= 16 {
            return None;
        }
        let group = document.groups.get(usize::from(d.group))?;
        if group
            .programs
            .iter()
            .any(|p| !matches!(p, resident::Program::Decoded(_)))
        {
            return None;
        }
        let end = group.programs.iter().map(resident::Program::end).max()?;
        let x_base = usize::from(d.page).checked_sub(7)? * 128;
        let y_base = usize::from(d.v_base);
        let palette_row = usize::from(clut >> 6).checked_sub(496)?;
        let palette_x = usize::from(clut & 63) * 16;
        let mut material = sha256(self.bank.get(group.offset..end)?).to_vec();
        material.push(d.indexed_8bit);
        let mut used = [false; 256];
        for cell in document
            .cells
            .iter()
            .filter(|cell| (group.offset..end).contains(&cell.offset))
        {
            for part in &cell.parts {
                let (width, height) = part.dimensions().ok()?;
                let width = usize::from(width);
                let x = x_base + usize::from(part.u);
                let y = y_base + usize::from(part.v);
                let bottom = y + usize::from(height);
                if usize::from(part.u) + width > 256 || x + width > 1024 || bottom > 256 {
                    return None;
                }
                let mut part_pixels = Vec::with_capacity(width * usize::from(height));
                for row in y..bottom {
                    let start = row * 1024 + x;
                    let line = self.indices.get(start..start + width)?;
                    for index in line {
                        used[usize::from(*index)] = true;
                    }
                    part_pixels.extend_from_slice(line);
                }
                material.extend_from_slice(&sha256(&part_pixels));
            }
        }
        if !used.contains(&true) {
            return None;
        }
        for (i, _) in used.iter().enumerate().filter(|(_, present)| **present) {
            if palette_x + i >= 256 {
                return None;
            }
            let color = self.colors.get(palette_row * 256 + palette_x + i)?;
            material.extend_from_slice(&color.to_le_bytes());
        }
        Some(sha256_hex(&material))
    }
}

fn key(record: &Record) -> Option<(u16, &str)> {
    if let Some(Binding::SpriteDefinition {
        definition,
        first_match: true,
        artwork_sha256: Some(hash),
        ..
    }) = record.binding.as_deref()
    {
        Some((definition.id, hash))
    } else {
        None
    }
}

pub(crate) fn associate(
    resources: &mut [Resource],
    records: &mut [Record],
    owners: &BTreeMap<String, usize>,
    slots: &BTreeMap<String, usize>,
) -> Vec<Record> {
    let mut examples = BTreeMap::<(u16, String), BTreeMap<String, String>>::new();
    for record in records.iter() {
        if !matches!(
            record.kind.as_str(),
            "area-actor"
                | "area-controller"
                | "encounter-figure"
                | "sprite-lookup"
                | "party-action"
        ) {
            continue;
        }
        for edge in record
            .dependencies
            .iter()
            .filter(|e| e.kind == "sprite-definition")
        {
            let Some(index) = edge.target.as_ref().and_then(|id| slots.get(id)) else {
                continue;
            };
            let Some((id, hash)) = key(&records[*index]) else {
                continue;
            };
            let roles = examples.entry((id, hash.to_owned())).or_default();
            for role in record.categories.iter().filter(|role| {
                role.as_str() != "unclassified-graphics"
                    && (role.as_str() != "minigame" || record.kind == "sprite-lookup")
            }) {
                roles
                    .entry(role.clone())
                    .or_insert_with(|| record.id.clone());
            }
        }
    }
    let mut related = Vec::new();
    for record in records {
        if !record
            .categories
            .iter()
            .any(|role| role == "unclassified-graphics")
        {
            continue;
        }
        let Some((id, hash)) = key(record) else {
            continue;
        };
        let Some(roles) = examples
            .get(&(id, hash.to_owned()))
            .filter(|roles| !roles.is_empty())
        else {
            continue;
        };
        for (role, example) in roles {
            tag(&mut record.categories, role);
            tag(&mut resources[owners[&record.parent]].categories, role);
            record.evidence.push(format!("Same sprite key, resident group bytes, part index planes and selected color words as {role} request {example}."));
        }
        record.evidence_status = "conditional".into();
        link(
            record,
            "local-draw",
            None,
            "The artwork has a consumer in another area. Local activation and residency remain unresolved. Copies are independently editable.".into(),
        );
        related.push(record.clone());
    }
    related
}
