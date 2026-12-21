use std::collections::{BTreeMap, BTreeSet};

use emi_ex_v2::image::ArchiveImage;

use crate::{
    Error, Result,
    catalog::record::{self, Binding, Builder, CoordinateSpace, Record},
    catalog::{Dependency, Resource},
    interchange::composition,
    readers::combat::{resident, sprite_definition},
    readers::exploration::area,
};

pub(crate) const DIRECTORIES: [u16; 200] = [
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
pub(crate) const LENGTHS: [u8; 15] = [17, 16, 19, 18, 17, 18, 16, 17, 12, 13, 14, 14, 2, 4, 7];
pub(crate) const DIRECTIONS: [(u8, bool); 16] = [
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
            0..=0xef => usize::from(LENGTHS[usize::from(op >> 4)]),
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
        if matches!(op >> 4, 0..=11 | 14) {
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

pub(crate) fn selection(data: &[u8]) -> (u8, Vec<u8>, Option<bool>) {
    let handler = data[0] >> 4;
    let arg = data[0] & 15;
    let flags = data[match handler {
        0..=4 => 13,
        5 | 7 => 12,
        _ => 11,
    }];
    let (selectors, mirror) = if handler == 9 {
        (
            if data[12] & 1 == 0 {
                vec![0, 1]
            } else {
                vec![0]
            },
            Some(flags & 16 != 0),
        )
    } else if handler == 8 || flags & 8 != 0 {
        (vec![arg], Some(flags & 16 != 0))
    } else {
        let (selector, mirror) = DIRECTIONS[usize::from(arg)];
        (vec![selector], Some(mirror))
    };
    (flags, selectors, mirror)
}

pub(crate) struct Cast {
    pub table: usize,
    pub bank: usize,
    pub definitions: sprite_definition::Document,
    pub resident: resident::Document,
}

impl Cast {
    fn bind_definitions(
        &self,
        image: &ArchiveImage,
        resources: &mut [Resource],
        records: &mut [Record],
    ) -> Result<()> {
        let atlas = crate::readers::exploration::artwork::Atlas::read(image, resources, self.bank)?;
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
    crate::readers::exploration::environment::associate(resources, records)?;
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
    surfaces(resources, records, image.entry(terrain)?)?;
    let dimensions = image
        .entry(terrain)?
        .get(..2)
        .ok_or_else(|| invalid("missing area dimensions"))?;
    let used_attribute_bytes =
        area::attribute_bytes(image.entry(attributes)?, [dimensions[0], dimensions[1]])?;
    let target = resources[terrain].id.clone();
    let grid = &mut resources[attributes];
    grid.kind = "area-attributes".into();
    grid.storage = "us-packed-nibbles".into();
    grid.decode = "gameplay-cell-attributes-verified".into();
    grid.pack = "fixed-gameplay-data-verified".into();
    grid.evidence_status = "consumer-qualified".into();
    grid.categories = vec!["area-terrain".into()];
    grid.evidence.extend([
        "BIN/ETC/GAME.EMI#0@0x801C6FD4:even-high-odd-low".into(),
        "BIN/ETC/GAME.EMI#0@0x801BD1A4,0x801C7560:entity-and-position-tests".into(),
        "BIN/ETC/GAME.EMI#0@0x801C76E0,0x801C7730,0x801C7778,0x801C779C,0x801C77B4,0x801C77E4:direction-tests".into(),
        "SLUS_004.22@0x80164028,0x80164064:decompressor-scratch".into(),
    ]);
    grid.findings = vec![format!(
        "GAME reads {} bytes at 0x80032000 for movement tests. Out-of-bounds positions return zero. Preserve all 5000 bytes including zero padding. Type 1 loads reuse scratch at 0x800327A0.",
        used_attribute_bytes
    )];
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
    parent.findings = vec!["Traverse both flag branches and each switch case. A failed guard skips its block. Actor allocation stops at slot 30. A full controller list returns 255 without creating an entity.".into()];
    crate::readers::exploration::masters::configure(request.index, parent, source)?;
    crate::readers::exploration::controller_copy::inspect(request.index, parent, source)?;
    crate::readers::exploration::controller_surface::inspect(request.index, parent, source)?;
    crate::readers::exploration::controller_texture::inspect(
        request.index,
        source,
        resources,
        script,
    )?;
    let parent = &mut resources[script];
    if request.index == 189 {
        if crate::digest::sha256_hex(area::bytes(source, 0xe64, 0x1f0)?)
            != "0d995c8640e29a9cfc1e75267eebca5571aecd3d9a595f69382a88e7f3a7081a"
        {
            return Err(invalid("unqualified day cycle"));
        }
        parent.graphics.fade_table = Some(0x3654);
    }
    let mut objects = crate::readers::exploration::object::annotate(
        image,
        resources,
        script,
        request.index,
        usize::from(DIRECTORIES[usize::from(request.index)]),
        &operations,
    )?;
    let mut builder = Builder::new(&resources[script], source, CoordinateSpace::EntryPayload);
    crate::readers::exploration::embedded::directory(&mut builder, source, request.index)?;
    if let Some(offset) = resources[script].graphics.fade_table {
        let pages = crate::readers::exploration::vram::Pages::new(resources)?;
        let a = pages
            .palette(484 << 6, 256)
            .ok_or_else(|| invalid("missing fade source"))?;
        if pages.palette(485 << 6, 256) != Some(a) {
            return Err(invalid("incomplete day cycle palette"));
        }
        let id = builder.add("area-day-fade", offset, 48, "phase-912-to-959".into())?;
        let r = builder.record_mut(&id);
        tag(&mut r.categories, "animated-environment");
        link(r,"palette",Some(resources[a].id.clone()),"Rows 4 and 5. Signed RGB changes at phases 432..479 and 912..959. Hold between transitions.".into());
    }
    for actor in operations {
        let handler = actor.data[0] >> 4;
        if handler == 6 {
            crate::readers::exploration::actors::party(&mut builder, request.index, actor)?;
            continue;
        }
        if matches!(handler, 10 | 11) {
            continue;
        }
        if handler == 14 {
            crate::readers::exploration::controller::add(
                &mut builder,
                image,
                resources,
                &cast,
                request.index,
                actor,
            )?;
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
        let startup = crate::readers::exploration::actors::initial(
            &cast,
            image.entry(bank)?,
            resources,
            record,
            source,
            &selectors,
        )?;
        let role = crate::readers::exploration::masters::fairy(request.index, sprite_id, record);
        record.binding = Some(Box::new(Binding::AreaActor {
            role,
            startup,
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
    let info = resources[bank]
        .resident_animation
        .as_mut()
        .ok_or_else(|| invalid("missing animation metadata"))?;
    for actor in &result {
        if let Some(Binding::AreaActor {
            startup: Some(read),
            ..
        }) = actor.binding.as_deref()
        {
            info.retain(read);
        }
    }
    crate::readers::exploration::actors::choices(
        resources,
        script,
        &cast,
        records,
        &mut result,
        source,
    )?;
    for r in &result {
        for target in r
            .dependencies
            .iter()
            .filter(|d| d.kind == "mesh")
            .filter_map(|d| d.target.as_ref())
        {
            let mesh = objects
                .iter_mut()
                .find(|m| m.id == *target)
                .ok_or_else(|| invalid("missing controller mesh"))?;
            mesh.uses.push(r.id.clone());
        }
    }
    let encounters = crate::readers::combat::encounter::figures(
        request.index,
        encounter,
        image.entry(encounter)?,
        resources,
        &cast,
        &mut result,
        source,
    )?;
    result.extend(encounters);
    propagate(resources, records, &result)?;
    let formations = crate::readers::combat::encounter::formations(
        request.index,
        &resources[encounter],
        image.entry(encounter)?,
        &mut result,
    )?;
    result.extend(formations);
    result.extend(objects);
    crate::readers::exploration::masters::bind(
        &resources[script],
        request.index,
        usize::from(DIRECTORIES[usize::from(request.index)]),
        source,
        resources,
        &mut result,
    )?;
    resources[script].dependencies.extend(result.iter().filter(|r| r.kind == "master-interaction").map(|r| Dependency {
        kind: "master-appearance".into(),
        target: Some(r.id.clone()),
        status: "verified".into(),
        reason: "The local dialogue directory selects this interaction. Follow its guard and actor, placement or controller for the visible source.".into(),
    }));
    result.extend(crate::readers::exploration::world::markers(
        request.index,
        script,
        source,
        resources,
        records,
    )?);
    controller_coordinates(
        &mut result,
        records,
        &mut resources[terrain],
        image.entry(terrain)?,
    )?;
    Ok(result)
}

fn controller_coordinates(
    result: &mut Vec<Record>,
    records: &mut [Record],
    parent: &mut Resource,
    bytes: &[u8],
) -> Result<()> {
    if !result.iter().any(|r| {
        matches!(
            r.binding.as_deref(),
            Some(Binding::AreaController { surfaces,.. }) if !surfaces.is_empty()
        )
    }) {
        return Ok(());
    }
    let mut builder = Builder::new(parent, bytes, CoordinateSpace::EntryPayload);
    let mut extra = BTreeSet::new();
    let mut by_span = records
        .iter_mut()
        .filter(|r| {
            r.parent == parent.id
                && matches!(
                    r.kind.as_str(),
                    "surface-coordinate" | "surface-coordinate-pair"
                )
        })
        .map(|r| ((r.offset, r.size), r))
        .collect::<BTreeMap<_, _>>();
    for record in result.iter_mut() {
        let Some(Binding::AreaController { surfaces, .. }) = record.binding.as_deref() else {
            continue;
        };
        for (word, view) in surfaces {
            let Some(span) = &view.coordinate_read else {
                continue;
            };
            let id = if let Some(owner) = by_span.get_mut(&(span.offset, span.size)) {
                owner.uses.push(record.id.clone());
                owner.id.clone()
            } else {
                extra.insert(span.clone());
                builder.add(
                    record::coordinate_kind(span),
                    span.offset,
                    span.size,
                    record.id.clone(),
                )?
            };
            record.dependencies.push(Dependency {
                kind: "surface-coordinates".into(),
                target: Some(id),
                status: "verified".into(),
                reason: format!("0x80155560 reads the local UVs for 0x{word:08X}."),
            });
        }
    }
    result.extend(builder.finish());
    let info = parent
        .area_surface
        .as_mut()
        .ok_or_else(|| invalid("missing controller terrain"))?;
    info.coordinate_spans.extend(extra);
    info.coordinate_spans.sort();
    info.encode(bytes, &info.decode(bytes)?)?;
    Ok(())
}

pub(crate) fn surface_sources(
    pages: &crate::readers::exploration::vram::Pages,
    page: u16,
    alternate: u16,
    clut: u16,
) -> Result<[usize; 2]> {
    let normalized = (alternate & 15) | ((alternate & 32) >> 1) | ((alternate & 0x780) >> 2);
    if normalized != page || page >= 256 {
        return Err(invalid("inconsistent indexed terrain pages"));
    }
    let texture = pages
        .page(page)
        .ok_or_else(|| invalid("incomplete resident terrain page"))?;
    let colors = if page & 128 == 0 { 16 } else { 256 };
    let palette = pages
        .palette(clut, colors)
        .ok_or_else(|| invalid("incomplete resident terrain CLUT"))?;
    Ok([texture, palette])
}

fn decoration_sources(
    pages: &crate::readers::exploration::vram::Pages,
    bytes: &[u8],
    draw: &crate::readers::exploration::decoration::Draw,
) -> Result<Option<[usize; 2]>> {
    use crate::readers::exploration::decoration::Draw;
    match draw {
        Draw::Strips { clut, .. } => surface_sources(pages, 0x1b, 0x2b, *clut).map(Some),
        Draw::Packed { words } => {
            let mut owner = None;
            for &word in words {
                let view = area::resolve(bytes, word)?;
                let pair =
                    surface_sources(pages, view.normal_page, view.alternate_page, view.clut)?;
                if owner.replace(pair).is_some_and(|p| p != pair) {
                    return Err(invalid("different decoration owners"));
                }
            }
            Ok(owner)
        }
        _ => Ok(None),
    }
}

pub(crate) fn check_surface(
    bytes: &[u8],
    document: &area::Document,
    resources: &[Resource],
) -> Result<()> {
    let pages = crate::readers::exploration::vram::Pages::new(resources)?;
    for record in &document.records {
        let view = area::resolve(bytes, record.word)?;
        surface_sources(&pages, view.normal_page, view.alternate_page, view.clut)?;
    }
    for d in &document.decorations {
        decoration_sources(&pages, bytes, &d.draw(bytes)?)?;
    }
    Ok(())
}

fn surfaces(resources: &mut [Resource], records: &mut [Record], bytes: &[u8]) -> Result<()> {
    let metadata = resources
        .iter()
        .position(|r| r.area_surface.is_some())
        .ok_or_else(|| invalid("missing area metadata"))?;
    let pages = crate::readers::exploration::vram::Pages::new(resources)?;
    let mut local = None;
    for record in records {
        let selected = match record.binding.as_deref() {
            Some(Binding::Surface {
                page,
                alternate_page,
                clut,
                ..
            }) => surface_sources(&pages, *page, *alternate_page, *clut)?,
            Some(Binding::Decoration { draw, .. }) => {
                match decoration_sources(&pages, bytes, draw)? {
                    Some(v) => v,
                    None => continue,
                }
            }
            _ => continue,
        };
        if local
            .replace(selected)
            .is_some_and(|previous| previous != selected)
        {
            return Err(invalid(
                "terrain page or CLUT owner changes within the archive",
            ));
        }
        for ((kind, reason), i) in [
            (
                "texture-source",
                "All UVs, both page encodings, after normal AREA upload.",
            ),
            (
                "palette",
                "Full indexed CLUT in the AREA source rows before animation.",
            ),
        ]
        .into_iter()
        .zip(selected)
        {
            link(record, kind, Some(resources[i].id.clone()), reason.into());
            for category in &record.categories {
                tag(&mut resources[metadata].categories, category);
                tag(&mut resources[i].categories, category);
            }
            resources[i].uses.push(record.id.clone());
        }
    }
    if let Some([texture, palette]) = local {
        for (kind, i, reason) in [
            (
                "surface-texels",
                texture,
                "Both page encodings select the same VRAM words. Each UV after window masking stays on this page. A restricted or bypassed load keeps the previous page. Apply admitted 0x82 transfers in control order before sampling.",
            ),
            (
                "surface-palette",
                palette,
                "Normal load stages the selected rows. Use the last dirty upload, including enabled fades, palette refresh and 0x80 copies. Other loads keep incoming rows.",
            ),
        ] {
            let id = resources[i].id.clone();
            let edge = resources[metadata]
                .dependencies
                .iter_mut()
                .find(|e| e.kind == kind)
                .ok_or_else(|| invalid("missing terrain dependency"))?;
            edge.target = Some(id);
            edge.reason = reason.into();
        }
    }
    Ok(())
}

fn surface_writers(
    archive: &mut [Resource],
    grid: usize,
    image: usize,
    palette: usize,
) -> Result<()> {
    use crate::readers::exploration::{residency::Load, vram::Pages};
    let source = &archive[grid];
    let info = source
        .area_surface
        .as_ref()
        .ok_or_else(|| invalid("missing surface grid"))?;
    let request = info
        .request
        .as_ref()
        .ok_or_else(|| invalid("missing area request"))?;
    let sheets = &archive[image];
    let bank = &archive[palette];
    let rows = bank
        .palette_upload
        .as_ref()
        .ok_or_else(|| invalid("missing surface palette"))?
        .word_count
        / 256;
    if info.selected_records == 0
        || rows == 0
        || [source, sheets, bank].iter().any(|r| {
            r.transfer
                .as_ref()
                .is_none_or(|t| t.slot != request.slot || t.admitted_with_flag_20)
        })
    {
        return Err(invalid("terrain entry outside its normal AREA request"));
    }
    let mut pages = Pages::new(&[])?;
    for mode in [
        Load::Completed,
        Load::Bypassed,
        Load::AudioOnly,
        Load::Interrupted,
    ] {
        for (i, r) in archive.iter().enumerate() {
            pages.install(i, r, mode)?;
        }
        let known = mode != Load::Interrupted;
        if pages.rectangle([320, 256], [512, 256]) != known.then_some(image) {
            return Err(invalid("terrain upload ownership"));
        }
        for row in 0..rows {
            let clut = ((483 + row) << 6) as u16;
            if mode == Load::Completed {
                pages.stage(clut, 256)?;
            }
            if pages.palette(clut, 256) != known.then_some(palette)
                || pages.active(clut, 256) != Some(palette)
            {
                return Err(invalid("terrain stage ownership"));
            }
        }
    }
    let map = source.id.clone();
    let color = bank.id.clone();
    let stage = "Use the last completed stage. Frame controls, day or battle fades and palette refresh can replace individual colors before the next draw.";
    let page = "Use the last complete sheet at (320,256). Resolve each floor, wall, feature or replacement word with its coordinates and active 0x82 transfers.";
    let previous = "A bypass keeps both incoming owners. Flag 0x20 skips the terrain and color entries. An interrupted write invalidates its destination and never publishes a new palette stage.";
    for (i, links) in [
        (
            image,
            vec![
                Dependency::verified("texture-page", &map, page),
                Dependency::verified("palette", &color, stage),
            ],
        ),
        (
            palette,
            vec![Dependency::verified("consumer-selection", &map, stage)],
        ),
    ] {
        let r = &mut archive[i];
        r.evidence.extend([
            "GAME#0@0x8019FB80,0x8019FBFC:area-request-and-stage".into(),
            "SLUS_004.22@0x80155560,0x801557B4,0x8017B2B4:terrain-page-and-palette".into(),
        ]);
        r.uses.push(map.clone());
        let mut links = links;
        links.push(Dependency::verified("retained-terrain", &map, previous));
        Dependency::resolve(&mut r.dependencies, links, &r.id)?;
    }
    Ok(())
}

pub(crate) fn qualify_surfaces(resources: &mut [Resource], records: &mut [Record]) -> Result<()> {
    let mut regions = BTreeMap::new();
    let mut scripts = BTreeMap::new();
    let executable = resources
        .iter()
        .find(|r| r.source == crate::targets::sources::RELEASE)
        .ok_or_else(|| invalid("missing executable for terrain"))?
        .id
        .clone();
    for archive in resources.chunk_by_mut(|a, b| a.source == b.source) {
        let Some(metadata) = archive.iter().position(|r| r.area_surface.is_some()) else {
            continue;
        };
        let area = archive[metadata].area_surface.as_ref().unwrap();
        let rows = area
            .request
            .as_ref()
            .and_then(|r| r.staged_rows.as_deref())
            .ok_or_else(|| invalid("missing AREA stage"))?;
        let owner = |kind: &str| {
            archive[metadata]
                .dependencies
                .iter()
                .find(|d| d.kind == kind)
                .and_then(|d| d.target.as_ref())
                .and_then(|id| archive.iter().position(|r| r.id == *id))
                .ok_or_else(|| invalid("missing terrain owner"))
        };
        let image = owner("surface-texels")?;
        let palette = owner("surface-palette")?;
        let texture = &archive[image];
        let colors = &archive[palette];
        let bank = colors
            .palette_upload
            .as_ref()
            .ok_or_else(|| invalid("terrain palette unavailable"))?;
        if bank.vram_x_words!=0 || bank.vram_y!=483
            || !bank.word_count.is_multiple_of(256)
            || !(0..bank.word_count/256).all(|i|matches!(rows.get(3+i),Some(area::PaletteRow::Entry{entry,offset}) if Some(*entry)==colors.entry && *offset==i*512))
            || !texture.transfer.as_ref().is_some_and(|t|matches!(t.destination,crate::readers::exploration::loader::Destination::Vram{skipped:0,..}))
        {
            return Err(invalid("incomplete normal terrain transfer"));
        }
        regions.insert(
            archive[metadata].id.clone(),
            (texture.id.clone(), colors.id.clone(), area.selected_records),
        );
        let script = archive
            .iter()
            .find(|r| r.kind == "area-initializer")
            .ok_or_else(|| invalid("missing scroll initializer"))?;
        for r in archive
            .iter()
            .filter(|r| r.kind == "area-initializer" || r.kind == "object-geometry")
        {
            scripts.insert(r.id.clone(), archive[metadata].id.clone());
        }
        let mut fades = Vec::new();
        if area.request.as_ref().unwrap().index == 148 {
            fades.push(Dependency{
                kind:"palette-fade".into(),
                target:Some(script.id.clone()),
                status:"verified".into(),
                reason:"0x801F4024 toggles bit 0x6A at 0x80144F28. Set fades rows 10..12 by (-6,-4,-4), clear restores only 10..11. Then disable frame transfers.".into()
            });
        }
        let grid = &mut archive[metadata];
        grid.dependencies.extend(fades);
        grid.dependencies.push(Dependency{
            kind:"palette-fade".into(),
            target:Some(executable.clone()),
            status:"verified".into(),
            reason:"0x80155AF8 skips when 0x80146871 bit 0 is set. Otherwise apply the signed battle delta to rows 3..14 then refresh 0x80 controls.".into(),
        });
        grid.evidence.extend([
            "SLUS_004.22@0x801557B4,0x8017B2B4:corresponding-page-layouts".into(),
            "SLUS_004.22@0x80157F98,0x80158400:initial-cell-replacement".into(),
            "SLUS_004.22@0x8014AB38,0x8014E22C:palette-upload-before-draw".into(),
            "SLUS_004.22@0x80155CC4,0x801576FC,0x8015447C:feature-dispatch-switch-reset".into(),
        ]);
        for edge in &mut grid.dependencies {
            if matches!(edge.kind.as_str(), "surface-texels" | "surface-palette") {
                edge.status = "verified".into();
            } else if edge.kind == "surface-consumers" {
                edge.target = Some(executable.clone());
                edge.status = "verified".into();
                edge.reason="Allocate nonzero floor indices and height-selected walls. Feature commands use visible ring cells. Switches may replace a grid word and update an allocated packet independently.".into();
            }
        }
        surface_writers(archive, metadata, image, palette)?;
    }
    for r in records {
        let scroll = matches!(
            r.binding.as_deref(),
            Some(Binding::AreaController {
                step_q16: Some(_),
                ..
            })
        );
        let owner = scripts.get(&r.parent).unwrap_or(&r.parent);
        let Some((texture, colors, remaining)) = regions.get_mut(owner) else {
            continue;
        };
        match r.binding.as_deref() {
            Some(
                Binding::Surface { .. }
                | Binding::ObjectQuad { .. }
                | Binding::WorldMarker { .. }
                | Binding::Decoration {
                    draw:
                        crate::readers::exploration::decoration::Draw::Strips { .. }
                        | crate::readers::exploration::decoration::Draw::Packed { .. },
                    ..
                }
                | Binding::AreaController {
                    step_q16: Some(_), ..
                },
            ) => {
                if scroll {
                    for edge in &mut r.dependencies {
                        if matches!(edge.kind.as_str(), "controller-code" | "scroll-phase") {
                            if edge.target.as_ref() != Some(&r.parent) {
                                return Err(invalid("incorrect scroll callback"));
                            }
                            edge.status = "verified".into();
                        }
                    }
                } else if r.kind == "surface-word" {
                    *remaining = remaining
                        .checked_sub(1)
                        .ok_or_else(|| invalid("extra terrain word"))?;
                }
                let source_kind = if r.kind == "object-quad" {
                    "texture"
                } else {
                    "texture-source"
                };
                for (kind, target) in [(source_kind, &*texture), ("palette", &*colors)] {
                    let mut found = false;
                    for edge in r.dependencies.iter_mut().filter(|d| d.kind == kind) {
                        if edge.target.as_ref() != Some(target) {
                            return Err(invalid("conflicting surface source"));
                        }
                        edge.status = "verified".into();
                        found = true;
                    }
                    if !found {
                        return Err(invalid("missing surface source"));
                    }
                }
            }
            Some(Binding::AreaController {
                selector: 48 | 92, ..
            }) => {
                for edge in &mut r.dependencies {
                    if edge.kind == "mesh" && edge.target.is_some()
                        || edge.kind == "controller-code" && edge.target.as_ref() == Some(&r.parent)
                    {
                        edge.status = "verified".into();
                    }
                }
            }
            None if r.kind == "area-day-fade" => {
                for edge in &mut r.dependencies {
                    if edge.kind == "palette" && edge.target.as_ref() == Some(&*colors) {
                        edge.status = "verified".into();
                    }
                }
            }
            Some(Binding::Environment {
                period: Some(_), ..
            }) => {
                for edge in &mut r.dependencies {
                    if matches!(
                        edge.kind.as_str(),
                        "texture-source" | "palette" | "previous-frame" | "competing-transfer"
                    ) && edge.target.is_some()
                    {
                        edge.status = "verified".into();
                    }
                }
            }
            _ => {}
        }
    }
    if regions.values().any(|(_, _, n)| *n != 0) {
        return Err(invalid("incomplete surface alternatives"));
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
            .filter(|e| !matches!(e.kind.as_str(), "host-actor" | "mesh"))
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
