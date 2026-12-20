use std::collections::{BTreeMap, BTreeSet};

use emi_ex_v2::image::ArchiveImage;

use crate::{
    Error, Result, area,
    catalog::{Dependency, Resource},
    composition,
    record::{self, Binding, Builder, CoordinateSpace, Record},
    resident, sprite_definition,
};

const DIRECTORIES: [u16; 200] = [
    0x13f8, 0x15d0, 0xe84, 0x740, 0xd88, 0xe90, 0x610, 0x9b0, 0x27ac, 0xa08, 0x9e8, 0x4b0, 0x378,
    0x1700, 0xa7c, 0x14ac, 0x2380, 0x254, 0x4e8, 0x63c, 0x1d8, 0x770, 0xc30, 0xad4, 0x2ebc, 0xd8c,
    0x2098, 0x2120, 0x11bc, 0x1d4, 0x3c, 0x624, 0x1cbc, 0x2260, 0xd10, 0x2c8, 0x6c0, 0x1e68,
    0x1148, 0x1fcc, 0x1d1c, 0x2a34, 0x2a80, 0xbb4, 0x1370, 0x2578, 0x938, 0x1264, 0x37b4, 0x3090,
    0x12ac, 0x874, 0x24a4, 0x9f8, 0xac4, 0x13c8, 0xc54, 0x1eb8, 0xf08, 0xbe0, 0x844, 0x3fc, 0x2c8,
    0x1d4, 0x1d4, 0x24b8, 0x20c, 0x2740, 0x2188, 0x11ac, 0x9c, 0x4fc, 0x1d4, 0x1d4, 0x1048, 0x2b6c,
    0xb0, 0x3ed0, 0x1540, 0x202c, 0x1850, 0xbb8, 0x36a8, 0x458, 0x530, 0x16c4, 0x10a8, 0x2994,
    0x344c, 0x3c, 0x14ec, 0xf60, 0x156c, 0x94, 0x26f8, 0x1258, 0x11cc, 0x224, 0x38cc, 0x1d44,
    0x2318, 0x4ac, 0xe8c, 0x3120, 0x3e20, 0x82c, 0x1c0c, 0x2c4, 0x3728, 0x37c, 0x1d4, 0x2f84,
    0x1cb8, 0x1cc, 0x4c0, 0x224c, 0x8a4, 0x2994, 0x2d9c, 0x271c, 0x22f0, 0x3b70, 0xea0, 0xf1c,
    0x1e0, 0xbf0, 0x7b8, 0x110, 0x11a8, 0x3c, 0x2414, 0x10b8, 0x1e44, 0x11ac, 0x3774, 0x3e68,
    0x17b4, 0xd0, 0x64, 0x19a0, 0x1e28, 0x2150, 0xf38, 0x26b8, 0x1d1c, 0x3050, 0xebc, 0xbac,
    0x34f4, 0x193c, 0xbc0, 0x26f4, 0x20b4, 0xfb4, 0x58c, 0x3a0, 0xfb0, 0x1030, 0x928, 0xa4, 0x8dc,
    0x8f0, 0x908, 0x8d8, 0x924, 0xa70, 0xcfc, 0x3c70, 0x2350, 0xf58, 0x3874, 0x1544, 0x3b2c,
    0x2cd0, 0x3a68, 0x271c, 0xb6c, 0xb84, 0xb84, 0xb84, 0xb84, 0xb84, 0xb84, 0xb9c, 0xb9c, 0xe44,
    0xf34, 0x9e0, 0x3c48, 0x36ac, 0x18, 0x158c, 0xbc8, 0xdb8, 0x448, 0x120, 0x16b0, 0x1de8, 0x1698,
    0x288c,
];
const LENGTHS: [usize; 15] = [17, 16, 19, 18, 17, 18, 16, 17, 12, 13, 14, 14, 2, 4, 7];
const DIRECTIONS: [(u8, bool); 16] = [
    (4, false),
    (3, false),
    (2, false),
    (1, false),
    (0, false),
    (1, true),
    (2, true),
    (3, true),
    (4, false),
    (6, false),
    (2, false),
    (5, false),
    (0, false),
    (5, true),
    (2, true),
    (6, true),
];

fn invalid(detail: &str) -> Error {
    Error::Invalid(format!("area initializer: {detail}"))
}

pub(crate) fn tag(categories: &mut Vec<String>, category: &str) {
    categories.retain(|name| name != "unclassified-graphics");
    if !categories.iter().any(|name| name == category) {
        categories.push(category.into());
        categories.sort();
    }
}

pub(crate) fn link(record: &mut Record, kind: &str, target: Option<String>, reason: String) {
    record.dependencies.push(Dependency {
        kind: kind.into(),
        status: if target.is_some() {
            "conditional"
        } else {
            "unresolved"
        }
        .into(),
        target,
        reason,
    });
}

pub(crate) fn palette_contains(resource: &Resource, clut: u16) -> bool {
    let Some(bank) = &resource.palette_upload else {
        return false;
    };
    let x = usize::from(clut & 63) * 16;
    let y = usize::from(clut >> 6);
    let start = bank.vram_y * 256 + bank.vram_x_words;
    x < 256 && y < 512 && (start..start + bank.word_count).contains(&(y * 256 + x))
}

pub(crate) fn contains(resource: &Resource, x: usize, y: usize) -> bool {
    let Some(upload) = &resource.upload else {
        return false;
    };
    let (Some(u), Some(v)) = (x.checked_sub(upload.x_words), y.checked_sub(upload.y)) else {
        return false;
    };
    let chunk = v / 32 * upload.chunks_per_row + u / 32;
    x < 1024
        && y < 512
        && u / 32 < upload.chunks_per_row
        && chunk < upload.chunks
        && upload.position(chunk) == (x & !31, y & !31)
}

pub(crate) struct Operation<'a> {
    pub offset: usize,
    pub data: &'a [u8],
    pub guards: Vec<usize>,
}

fn operations(source: &[u8], area: u16) -> Result<Vec<Operation<'_>>> {
    let directory = usize::from(DIRECTORIES[usize::from(area)]);
    let start = source
        .get(directory..directory + 4)
        .ok_or_else(|| invalid("directory exceeds entry"))?;
    let mut offset = u32::from_le_bytes(start.try_into().unwrap())
        .checked_sub(0x801f2c00)
        .ok_or_else(|| invalid("start precedes load address"))? as usize;
    let mut result = Vec::new();
    let mut guards = Vec::new();
    let mut switches = Vec::new();
    let mut flags = Vec::new();
    let script = &source[..directory];
    loop {
        let op = *script
            .get(offset)
            .ok_or_else(|| invalid("missing terminator before directory"))?;
        let size = match op {
            0..=0xef => LENGTHS[usize::from(op >> 4)],
            0xf0 | 0xf1 => {
                flags.push(guards.len());
                guards.push(offset);
                3
            }
            0xfd => {
                guards.push(offset);
                1
            }
            0xfe => {
                guards.truncate(flags.pop().ok_or_else(|| invalid("unmatched branch end"))?);
                1
            }
            0xf4 => {
                switches.push(guards.len());
                guards.push(offset);
                2
            }
            0xf6 | 0xf7 => {
                guards.push(offset);
                if op == 0xf6 { 2 } else { 1 }
            }
            0xf8 => {
                guards.truncate(
                    switches
                        .last()
                        .ok_or_else(|| invalid("case outside switch"))?
                        + 1,
                );
                1
            }
            0xf5 => {
                guards.truncate(
                    switches
                        .pop()
                        .ok_or_else(|| invalid("unmatched switch end"))?,
                );
                1
            }
            0xf9 => 2,
            0xfa => 1,
            0xff if flags.is_empty() && switches.is_empty() => break,
            _ => return Err(invalid("unknown control or unbalanced guards")),
        };
        let data = script
            .get(offset..offset + size)
            .ok_or_else(|| invalid("truncated operation"))?;
        if matches!(op>>4,0..=5|7..=11|14) {
            result.push(Operation {
                offset,
                data,
                guards: guards.clone(),
            });
        }
        offset += size;
    }
    Ok(result)
}

fn selection(data: &[u8]) -> (u8, Vec<u8>, Option<bool>) {
    let handler = data[0] >> 4;
    let arg = data[0] & 15;
    let flags = data[match handler {
        0..=4 => 13,
        5 | 7 => 12,
        _ => 11,
    }];
    let (selectors, mirror) = if handler == 9 {
        (vec![0, 1], None)
    } else if handler == 8 || flags & 8 != 0 {
        (vec![arg], Some(flags & 16 != 0))
    } else {
        let (selector, mirror) = DIRECTIONS[usize::from(arg)];
        (vec![selector], Some(mirror))
    };
    (flags, selectors, mirror)
}

pub(crate) struct Cast {
    table: usize,
    pub bank: usize,
    definitions: sprite_definition::Document,
    pub resident: resident::Document,
}

impl Cast {
    fn bind_definitions(
        &self,
        image: &ArchiveImage,
        resources: &mut [Resource],
        records: &mut [Record],
    ) -> Result<()> {
        let atlas = crate::artwork::Atlas::read(image, resources, self.bank)?;
        for record in records.iter_mut().filter(|r| r.kind == "sprite-definition") {
            let d = self
                .definitions
                .definitions
                .iter()
                .find(|d| d.offset == record.offset)
                .ok_or_else(|| {
                    invalid("sprite definition locator does not match the decoded table")
                })?;
            let reset_clut = composition::clut(0, d.clut_selector, d.indexed_8bit);
            Self::bind_uploads(resources, record, d, reset_clut);
            for dependency in record
                .dependencies
                .iter()
                .filter(|e| matches!(e.kind.as_str(), "texture-source" | "palette"))
            {
                if let Some(target) = resources
                    .iter_mut()
                    .find(|r| Some(&r.id) == dependency.target.as_ref())
                {
                    target.uses.push(record.id.clone());
                }
            }
            record.binding = Some(Box::new(Binding::SpriteDefinition {
                definition: d.clone(),
                reset_clut,
                first_match: self.definitions.select(d.id) == Some(d),
                artwork_sha256: atlas
                    .as_ref()
                    .and_then(|sheet| sheet.signature(&self.resident, d, reset_clut)),
            }));
        }
        Ok(())
    }

    fn bind_uploads(
        resources: &[Resource],
        record: &mut Record,
        d: &sprite_definition::Definition,
        clut: u16,
    ) {
        let texture = resources.iter().find(|r| {
            contains(
                r,
                usize::from(d.page & 15) * 64,
                usize::from(d.page >> 4) * 256 + usize::from(d.v_base),
            )
        });
        link(
            record,
            "texture-source",
            texture.map(|r| r.id.clone()),
            "Same-archive upload at the definition page and V base. Part corrections, windows and residency remain conditional.".into(),
        );
        let palette = resources.iter().find(|r| palette_contains(r, clut));
        link(
            record,
            "palette",
            palette.map(|r| r.id.clone()),
            "CLUT start in the local staging copy with reset flags. Neighboring words and later mutations require draw evidence.".into(),
        );
    }

    pub(crate) fn associate(
        &self,
        resources: &[Resource],
        record: &mut Record,
        sprite_id: u16,
        selectors: &[u8],
    ) -> (Option<&sprite_definition::Definition>, Option<u16>) {
        let definition = self.definitions.select(sprite_id);
        let clut = definition.map(|d| composition::clut(0, d.clut_selector, d.indexed_8bit));
        link(
            record,
            "sprite-definition",
            definition.map(|d| {
                record::entry_id(&resources[self.table].id, "sprite-definition", d.offset)
            }),
            format!(
                "Stored ID {sprite_id} requires the first matching local definition at 0x800E3804 and successful actor allocation. Branch and entity state are conditional."
            ),
        );
        if let Some(d) = definition {
            let group = self.resident.groups.get(usize::from(d.group));
            link(
                record,
                "resident-group",
                group.map(|g|record::entry_id(&resources[self.bank].id,"resident-group",g.offset)),
                "The definition selects this group under the normal resident base. Its programs are candidate actions. The initial and later selectors need separate evidence.".into(),
            );
            for selector in selectors {
                let target = group
                    .and_then(|g| g.programs.get(usize::from(*selector)))
                    .map(|p| {
                        record::entry_id(&resources[self.bank].id, "animation-program", p.offset())
                    });
                link(
                    record,
                    "animation",
                    target,
                    format!(
                        "Requires resident group {} at 0x800D3800 and selector {selector} within its table. Later entity state may replace this choice.",
                        d.group
                    ),
                );
            }
            if let Some(clut) = clut {
                Self::bind_uploads(resources, record, d, clut);
            }
        } else {
            for kind in ["animation", "texture-source", "palette"] {
                link(
                    record,
                    kind,
                    None,
                    "Missing local definition. No inherited state assumed.".into(),
                );
            }
        }
        (definition, clut)
    }
}

pub(crate) fn annotate(
    image: &ArchiveImage,
    resources: &mut [Resource],
    records: &mut [Record],
) -> Result<Vec<Record>> {
    let Some(request) = resources
        .first()
        .and_then(|r| area::source_request(&r.source))
    else {
        return Ok(Vec::new());
    };
    surfaces(resources, records)?;
    crate::environment::associate(resources, records);
    let locate = |address| {
        resources
            .iter()
            .position(|r| r.emi_type == Some(0) && r.load_argument == Some(address))
            .ok_or_else(|| invalid("missing original source"))
    };
    let script = locate(0x801f2c00)?;
    let table = locate(0x800e3800)?;
    let bank = locate(0x800d3800)?;
    let encounter = locate(0x800e4000)?;
    let attributes = locate(0x80032000)?;
    let terrain = locate(0x80104000)?;
    let dimensions = image
        .entry(terrain)?
        .get(..2)
        .ok_or_else(|| invalid("missing area dimensions"))?;
    let cells = usize::from(dimensions[0]) * usize::from(dimensions[1]);
    if cells.div_ceil(2) > image.entry(attributes)?.len() {
        return Err(invalid("area attributes exceed allocation"));
    }
    let target = resources[terrain].id.clone();
    let grid = &mut resources[attributes];
    grid.kind = "area-attributes".into();
    grid.storage = "us-packed-nibbles".into();
    grid.decode = "partial-cell-attributes".into();
    grid.categories = vec!["area-terrain".into()];
    grid.evidence.extend([
        "BIN/ETC/GAME.EMI#0@0x801C6FD4:even-high-odd-low".into(),
        "BIN/ETC/GAME.EMI#0@0x801BD1A4,0x801C7560,0x801C7778:attribute-tests".into(),
    ]);
    grid.findings = vec!["This lookup tests map attributes. No texture interpretation is established for the remaining allocation.".into()];
    grid.dependencies.push(Dependency {
        kind: "area-dimensions".into(),
        status: "verified".into(),
        target: Some(target),
        reason: format!(
            "{} by {} cells. The low bit of y * width + x selects the nibble in each byte.",
            dimensions[0], dimensions[1]
        ),
    });
    let definitions = sprite_definition::decode(image.entry(table)?)?;
    let resident = resident::decode(image.entry(bank)?)?;
    let cast = Cast {
        table,
        bank,
        definitions,
        resident,
    };
    cast.bind_definitions(image, resources, records)?;
    let source = image.entry(script)?;
    let operations = operations(source, request.index)?;
    let parent = &mut resources[script];
    parent.kind = "area-initializer".into();
    parent.storage = "area-script".into();
    parent.decode = "actor-requests-verified".into();
    parent.evidence.extend([
        format!(
            "SLUS_004.22@0x8017F974:area-{}-directory+0x{:x}",
            request.index,
            DIRECTORIES[usize::from(request.index)]
        ),
        "BIN/ETC/GAME.EMI#0@0x8019FD70:initialization-pointer".into(),
        "BIN/ETC/GAME.EMI#0@0x801A3F3C,0x801A4400,0x801C8444:control-and-lengths".into(),
    ]);
    parent.findings = vec!["Scans stored actor requests on all branches. Conditions, allocation, other scripts and execution remain unresolved.".into()];
    crate::field::master_area(request.index, parent);
    let objects = crate::object::annotate(
        image,
        resources,
        script,
        request.index,
        usize::from(DIRECTORIES[usize::from(request.index)]),
        &operations,
    )?;
    let mut builder = Builder::new(&resources[script], source, CoordinateSpace::EntryPayload);
    for actor in operations {
        let handler = actor.data[0] >> 4;
        if matches!(handler, 10 | 11) {
            continue;
        }
        if handler == 14 {
            crate::controller::add(&mut builder, image, resources, &cast, request.index, actor)?;
            continue;
        }
        let sprite_id = u16::from_be_bytes([actor.data[1], actor.data[2]]);
        let (flags, selectors, mirror) = selection(actor.data);
        let id = builder.add(
            "area-actor",
            actor.offset,
            actor.data.len(),
            format!("area-{}/handler-{handler}/id-{sprite_id}", request.index),
        )?;
        let record = builder.record_mut(&id);
        record.pack = "preservation-only".into();
        record.evidence_status = "conditional".into();
        record.categories = vec![
            if handler >= 8 {
                "object-decoration"
            } else {
                "npc"
            }
            .into(),
        ];
        record.evidence.extend([
            "SLUS_004.22@0x8014DD3C:first-keyed-definition".into(),
            "SLUS_004.22@0x8014D878:resident-selector".into(),
            match handler {
                8 => "BIN/ETC/GAME.EMI#0@0x801A56E4:direct",
                9 => "BIN/ETC/GAME.EMI#0@0x801A76C8:state-dependent-0-or-1-or-hidden",
                _ if flags & 8 != 0 => "BIN/ETC/GAME.EMI#0@0x801A4964:direct",
                _ => "SLUS_004.22@0x8015BAC4:GAME-0x801C839C-direction-pairs",
            }
            .into(),
        ]);
        let (definition, clut) = cast.associate(resources, record, sprite_id, &selectors);
        let role_candidate =
            crate::field::role_candidate(request.index, sprite_id, actor.data, record);
        record.binding = Some(Box::new(Binding::AreaActor {
            role_candidate,
            area: request.index,
            handler,
            battle_position: (handler == 7).then(|| actor.data[16]),
            sprite_id,
            argument: actor.data[0] & 15,
            flags,
            selectors,
            mirror,
            guards: actor.guards,
            clut,
            page: definition.map(|d| d.page),
            v_base: definition.map(|d| d.v_base),
        }));
    }
    let mut result = builder.finish();
    let encounters = crate::encounter::figures(
        request.index,
        encounter,
        image.entry(encounter)?,
        resources,
        &cast,
        &mut result,
    )?;
    result.extend(encounters);
    propagate(resources, records, &result)?;
    let formations = crate::encounter::formations(
        request.index,
        &resources[encounter],
        image.entry(encounter)?,
        &mut result,
    )?;
    result.extend(formations);
    result.extend(objects);
    result.extend(crate::world::markers(
        request.index,
        script,
        source,
        resources,
        records,
    )?);
    Ok(result)
}

fn surfaces(resources: &mut [Resource], records: &mut [Record]) -> Result<()> {
    let metadata = resources
        .iter()
        .position(|r| r.area_surface.is_some())
        .ok_or_else(|| invalid("missing area metadata"))?;
    for record in records {
        let Some(Binding::Surface { page, clut, uv, .. }) = record.binding.as_deref() else {
            continue;
        };
        let texture = resources.iter().position(|r| {
            uv.iter().all(|[u, v]| {
                let x = usize::from(page & 15) * 64
                    + usize::from(*u) / if page & 128 == 0 { 4 } else { 2 };
                let y = usize::from((page >> 4) & 1) * 256 + usize::from(*v);
                contains(r, x, y)
            })
        });
        let palette = resources.iter().position(|r| palette_contains(r, *clut));
        for (kind, index, reason) in [
            (
                "texture-source",
                texture,
                "Normal page UV corners, before windows or later transfers.",
            ),
            (
                "palette",
                palette,
                "Staged CLUT start before palette animation and overwrites.",
            ),
        ] {
            link(
                record,
                kind,
                index.map(|i| resources[i].id.clone()),
                reason.into(),
            );
            for category in &record.categories {
                tag(&mut resources[metadata].categories, category);
                if let Some(i) = index {
                    tag(&mut resources[i].categories, category);
                }
            }
            if let Some(i) = index {
                resources[i].uses.push(record.id.clone());
            }
        }
    }
    Ok(())
}

fn propagate(resources: &mut [Resource], records: &mut [Record], actors: &[Record]) -> Result<()> {
    let physical: BTreeMap<_, _> = resources
        .iter()
        .enumerate()
        .map(|(i, r)| (r.id.clone(), i))
        .collect();
    let logical: BTreeMap<_, _> = records
        .iter()
        .enumerate()
        .map(|(i, r)| (r.id.clone(), i))
        .collect();
    propagate_requests(resources, records, actors, &physical, &logical)
}

pub(crate) fn propagate_requests(
    resources: &mut [Resource],
    records: &mut [Record],
    actors: &[Record],
    physical: &BTreeMap<String, usize>,
    logical: &BTreeMap<String, usize>,
) -> Result<()> {
    for actor in actors {
        let mut queue: Vec<_> = actor
            .dependencies
            .iter()
            .filter(|e| e.kind != "host-actor")
            .filter_map(|e| e.target.as_deref())
            .map(str::to_owned)
            .collect();
        let mut seen = BTreeSet::new();
        while let Some(target) = queue.pop() {
            if !seen.insert(target.clone()) {
                continue;
            }
            if let Some(&index) = physical.get(&target) {
                let resource = &mut resources[index];
                for category in &actor.categories {
                    tag(&mut resource.categories, category);
                }
                if resource.id != actor.parent {
                    resource.uses.push(actor.id.clone());
                }
            } else {
                let index = *logical
                    .get(&target)
                    .ok_or_else(|| invalid("missing request target"))?;
                let record = &mut records[index];
                for category in &actor.categories {
                    tag(&mut record.categories, category);
                }
                record.uses.push(actor.id.clone());
                queue.push(record.parent.clone());
                queue.extend(
                    record
                        .dependencies
                        .iter()
                        .filter(|edge| {
                            matches!(edge.kind.as_str(), "cell" | "metadata-cell")
                                || (record.kind == "resident-group" && edge.kind == "animation")
                                || (record.kind == "sprite-definition"
                                    && matches!(
                                        edge.kind.as_str(),
                                        "resident-group" | "texture-source" | "palette"
                                    ))
                        })
                        .filter_map(|edge| edge.target.clone()),
                );
            }
        }
    }
    Ok(())
}
