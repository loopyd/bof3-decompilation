use crate::{
    Error, Result,
    catalog::record::{Binding, Builder, Record},
    catalog::{Dependency, Resource},
    digest::sha256_hex,
    readers::combat::scene::{Operation, link, tag},
    readers::exploration::{area, dispatch::Code},
};
use emi_ex_v2::image::ArchiveImage;
use std::collections::BTreeMap;

const SECONDARY: [u32; 105] = [
    0x8019f9d0, 0x801f7d04, 0x8019a370, 0x8019a370, 0x801f3120, 0x801f4cdc, 0x801f2c04, 0x801f2c04,
    0x801f31ac, 0x801f2c04, 0x801f37b0, 0x801f35fc, 0x801f3944, 0x801f3d60, 0x801f2c1c, 0x801f3014,
    0x801f2e98, 0x801f2c04, 0x801f2c04, 0x801f33b4, 0x80117a30, 0x801f2c04, 0x801f3448, 0x801f3bd0,
    0x801f4f00, 0x801f2c04, 0x801f52f8, 0x801f3f34, 0x801f2c04, 0x801f3264, 0x80117bf4, 0x801f5608,
    0x801f3a78, 0x801f2c04, 0x801f2c18, 0x801f30ec, 0x801f3b5c, 0x801f2c04, 0x801f2c5c, 0x801f3a8c,
    0x801f2c34, 0x801f2c88, 0x801f3be8, 0x801f2c5c, 0x801f33e0, 0x801f2c04, 0x801f2c04, 0x801f2c04,
    0x801f2c04, 0x801f2c04, 0x801f2c04, 0x801f2c04, 0x801f2c04, 0x801f2c04, 0x801f33d8, 0x801f3418,
    0x801f3418, 0x801f35d8, 0x801f3d6c, 0x801f2c04, 0x801f44f8, 0x801f2c14, 0x801f3440, 0x801f49d4,
    0x801f2c04, 0x801f2c48, 0x801f32dc, 0x801f3ff8, 0x801f343c, 0x801f31ec, 0x801f6390, 0x801f35f4,
    0x801f35e0, 0x801f3764, 0x801f44b0, 0x801f39bc, 0x801f39bc, 0x801f3be0, 0x801f3678, 0x801f3c10,
    0x801f410c, 0x801f2ce8, 0x801f3118, 0x801f3234, 0x801f3404, 0x801f3628, 0x801f358c, 0x801f3afc,
    0x801f3d08, 0x801f2c04, 0x801f2c48, 0x801f3380, 0x801f3b94, 0x801f344c, 0x801f4254, 0x801f3cb0,
    0x801f532c, 0x801f2c04, 0x801f2c04, 0x801f2c04, 0x801f3a38, 0x801f2c04, 0x801f38c0, 0x801f3474,
    0x801f31b0,
];

fn handler(selector: u8) -> Option<u32> {
    Some(match selector {
        0x0 => 0x8019a210,
        0xe => 0x8019a258,
        0x16 => 0x8019a2a0,
        0x58 => 0x8019a2e8,
        0x5c => 0x8019a330,
        0x17 => 0x8019b364,
        0x30 => 0x8019cb94,
        0x70 => 0x8019f840,
        0x18 => 0x8019f98c,
        0x2 => 0x801d0c98,
        0x3 => 0x801d1b10,
        0x5 => 0x801d20c8,
        0xc => 0x801d2bf0,
        0xd => 0x801d3358,
        0xf => 0x801d35cc,
        0x1a => 0x801d42a0,
        0x2a | 0x65 | 0x6f => 0x801f2c04,
        0x8a => 0x801f2c38,
        0x3e => 0x801f2c90,
        0x5b => 0x801f2ca0,
        0xb5 => 0x801f2d18,
        0xb4 => 0x801f2d90,
        0xb8 => 0x801f2ea0,
        0xb6 => 0x801f2fd0,
        0x56 => 0x801f3064,
        0x42 => 0x801f389c,
        0xb7 => 0x801f3c98,
        0xb2 => 0x801f3e14,
        0xb3 => 0x801f3f04,
        0x7e => 0x801f427c,
        0xb1 => 0x801f70b4,
        _ => return None,
    })
}

pub(crate) fn regional(area: u16, slot: usize) -> Option<u32> {
    let offsets = match area {
        16 => [0x2ec, 0x19cc, 0x1578, 0x81c, 0x1b68],
        33 => [0x220, 0x1900, 0x14ac, 0x750, 0x1a9c],
        45 => [0x2ec, 0x19cc, 0x1578, 0x81c, 0x1b68],
        65 => [0x324, 0x1a04, 0x15b0, 0x854, 0x1ba0],
        87 => [0x320, 0x19fc, 0x15a8, 0x850, 0x1b98],
        88 => [0xe50, 0x252c, 0x20d8, 0x1380, 0x26c8],
        104 => [0x3b0, 0x0, 0x0, 0x8e0, 0x1638],
        115 => [0x2f0, 0x19cc, 0x1578, 0x820, 0x1b68],
        121 => [0x304, 0x19e0, 0x158c, 0x834, 0x1b7c],
        151 => [0x25c, 0x1938, 0x14e4, 0x78c, 0x1ad4],
        152 => [0x1b0, 0x188c, 0x1438, 0x6e0, 0x1a28],
        _ => return None,
    };
    let offset = offsets[slot];
    (offset != 0).then_some(0x801f2c00 + offset)
}

fn callback(area: u16, selector: u8, argument: u8) -> Option<u32> {
    match selector {
        0 => regional(area, 0),
        14 => regional(area, 1),
        22 => regional(area, 2),
        88 => regional(area, 3),
        92 => Some(if area == 104 { 0x801f53d4 } else { 0x801f5918 }),
        112 => Some(match area {
            49 => 0x801f2dcc,
            117 => 0x801f41d8,
            118 => 0x801f4cd0,
            169 => 0x801f3628,
            171 => 0x801f3868,
            _ => return None,
        }),
        24 if matches!(argument, 2 | 3) => regional(area, 4),
        24 => SECONDARY.get(usize::from(argument)).copied(),
        _ => None,
    }
}

fn invalid() -> Error {
    Error::Invalid("unqualified area controller or scroll data".into())
}

fn owner(resources: &[Resource], address: u32) -> Option<usize> {
    resources.iter().position(|r| {
        r.emi_type == Some(0)
            && r.load_argument
                .and_then(|base| address.checked_sub(base))
                .is_some_and(|delta| u64::from(delta) + 4 <= r.size)
    })
}

fn scroll(
    record: &mut Record,
    image: &ArchiveImage,
    resources: &[Resource],
    area: u16,
    address: u32,
    argument: u8,
) -> Result<Vec<(u32, area::View)>> {
    let script = owner(resources, address).ok_or_else(invalid)?;
    let source = image.entry(script)?;
    let start = address.checked_sub(0x801f2c00).ok_or_else(invalid)? as usize;
    let ocean = matches!(area, 104 | 121);
    let (size, expected) = if ocean {
        (
            0x384,
            "b1ae657339ee10344edc97aa2401094f666c14af89dc7b7dd7c03d6db824161f",
        )
    } else {
        (
            0x614,
            "ae7ea8278ec6abd93467e0ab1f0cdcdad8263caaa89706aa34ea3532c679d74d",
        )
    };
    let mut code = area::bytes(source, start, size)?.to_vec();
    let variant = u32::from(argument - 2);
    let mut words = vec![0xbb509100 | variant];
    if ocean {
        words.insert(0, 0xbb28a100 | variant);
    } else {
        let base = area::half(source, start + 0x388)?;
        for instruction in code[0x374..0x564].as_chunks_mut::<4>().0 {
            if instruction[3] == 0x90 {
                let relative = area::half(instruction, 0)?
                    .checked_sub(base)
                    .ok_or_else(invalid)?;
                if !matches!(relative, 0 | 4 | 8) {
                    return Err(invalid());
                }
                instruction[..2].copy_from_slice(&(relative as u16).to_le_bytes());
            }
        }
        let metrics = area::half(source, start + 0x388)?
            .checked_sub(0x2c00)
            .ok_or_else(invalid)?;
        let i = variant as usize;
        let data = area::bytes(source, metrics, 10)?;
        if data != [0, 80, 0, 0, 160, 192, 0, 0, 10, 12] {
            return Err(invalid());
        }
        record.evidence.push(format!(
            "entry+0x{metrics:x}:scroll-u-{}-v-{}-step-{}",
            data[i],
            data[i + 4],
            data[i + 8]
        ));
    }
    if sha256_hex(&code) != expected {
        return Err(invalid());
    }
    let index = resources
        .iter()
        .position(|r| r.area_surface.is_some())
        .ok_or_else(invalid)?;
    let terrain = image.entry(index)?;
    let mut surfaces = Vec::new();
    let pages = crate::readers::exploration::vram::Pages::new(resources)?;
    for word in words {
        let view = area::resolve(terrain, word)?;
        let texture = pages.page(view.normal_page).ok_or_else(invalid)?;
        let palette = pages.palette(view.clut, 16).ok_or_else(invalid)?;
        link(
            record,
            "texture-source",
            Some(resources[texture].id.clone()),
            format!("0x{word:08x} normal page before later transfers."),
        );
        link(
            record,
            "palette",
            Some(resources[palette].id.clone()),
            format!("0x{word:08x} original staging before later writes."),
        );
        surfaces.push((word, view));
    }
    for name in ["world-map", "animated-environment", "textured-effect"] {
        tag(&mut record.categories, name);
    }
    if !ocean {
        for (kind, slot) in [
            ("texture-source", pages.page(0x5b)),
            ("palette", pages.palette(0x78cb, 16)),
        ] {
            link(record,kind,Some(resources[slot.ok_or_else(invalid)?].id.clone()),"A visible nonzero ring tile uses the fractional UV overlay at page 0x5B and CLUT 0x78CB.".into());
        }
    }
    link(
        record,
        "scroll-phase",
        Some(resources[script].id.clone()),
        format!(
            "0x{address:08x} adds timer & 15 once. Bit 2 of 0x8014832E advances Y by argument << 10. Above height + 8, only the integer half resets to -8. Draw if either camera distance is under 26."
        ),
    );
    Ok(surfaces)
}

pub(crate) fn add(
    builder: &mut Builder<'_>,
    image: &ArchiveImage,
    resources: &[Resource],
    cast: &crate::readers::combat::scene::Cast,
    area: u16,
    op: Operation<'_>,
) -> Result<()> {
    let &[0xe0, selector, xf, x, yf, y, argument] = op.data else {
        return Err(invalid());
    };
    let handler = handler(selector).ok_or_else(invalid)?;
    let id = builder.add(
        "area-controller",
        op.offset,
        7,
        format!("area-{area}/controller-{selector}/argument-{argument}"),
    )?;
    let record = builder.record_mut(&id);
    record.pack = "preservation-only".into();
    record.categories = vec!["unclassified-graphics".into()];
    record.evidence_status = "conditional".into();
    record
        .evidence
        .push("BIN/ETC/GAME.EMI#0@0x801C7C70:twenty-slots-stride-116".into());
    let callback = callback(area, selector, argument);
    if selector == 24 {
        record
            .evidence
            .push("BIN/ETC/GAME.EMI#0@0x8019F98C,0x801C81DC:secondary-dispatch".into());
    }
    let address = callback.unwrap_or(handler);
    if scenario(area, selector, argument).is_some() {
        let script = owner(resources, 0x801f2c00).ok_or_else(invalid)?;
        let source = image.entry(script)?;
        let guard = |n: usize, bytes: &[u8]| {
            op.guards
                .get(n)
                .is_some_and(|&p| source.get(p..).is_some_and(|v| v.starts_with(bytes)))
        };
        let valid = match area {
            23 => guard(0, &[0xf0, 0, 1]),
            131 | 132 => guard(0, &[0xf4, 0]) && guard(1, &[0xf6, 11]),
            _ => false,
        };
        if !valid {
            return Err(invalid());
        }
        record.evidence.push(
            "BIN/ETC/GAME.EMI#0@0x801A4194,0x801A458C:SLUS-0x8015B61C-tests-0x80146870".into(),
        );
    }
    let mut calls = None;
    if address >= 0x801d0c00 || callback.is_some() {
        let mut target = None;
        if let Some(index) = owner(resources, address) {
            let resource = &resources[index];
            let code = Code::new(
                resource.load_argument.ok_or_else(invalid)?,
                image.entry(index)?,
            )?;
            calls = Some(code.calls(address)?);
            target = Some(resource.id.clone());
        }
        link(
            record,
            "controller-code",
            target,
            format!(
                "0x{address:08x} if this operation obtains a free slot and reaches the stored branch."
            ),
        );
    }
    if matches!(area, 30 | 89 | 129) {
        tag(&mut record.categories, "minigame");
    }
    if let Some(calls) = &calls
        && calls.external.iter().any(|c| c.target == 0x8017abdc)
    {
        record
            .dependencies
            .push(crate::readers::exploration::controller_copy::bind(
                resources, area, calls,
            )?);
    }
    if matches!(selector, 0 | 14 | 22 | 88 | 92) {
        tag(&mut record.categories, "world-map");
    }
    let mut surfaces = Vec::new();
    let mut surface_reads = Vec::new();
    if let Some(calls) = &calls
        && address >= 0x801f2c00
    {
        let index = owner(resources, address).ok_or_else(invalid)?;
        let code = image.entry(index)?;
        let mut count = crate::readers::exploration::controller_texture::bind(
            area, code, calls, resources, record,
        )?;
        if calls.external.iter().any(|c| c.target == 0x80155560)
            && !(selector == 24 && matches!(argument, 2 | 3))
            && !matches!(selector, 48 | 88 | 92)
            && (area, selector, argument) != (143, 24, 69)
        {
            let terrain = resources
                .iter()
                .position(|r| r.area_surface.is_some())
                .ok_or_else(invalid)?;
            let input = crate::readers::exploration::controller_surface::Input {
                area,
                code,
                position: [x, y],
                argument,
            };
            let draws = input.bind(calls, image.entry(terrain)?, resources, record)?;
            count += draws.count;
            surfaces = draws.views;
            surface_reads = draws.reads;
        }
        let textured = calls
            .external
            .iter()
            .filter(|c| {
                matches!(
                    crate::readers::combat::effects::opcode(c.target),
                    Some(0x24 | 0x2c | 0x34 | 0x3c | 0x64 | 0x74 | 0x7c)
                )
            })
            .count();
        if count > 0 && count != textured {
            return Err(invalid());
        }
        if count > 0 || !surfaces.is_empty() {
            record.dependencies.push(Dependency::verified("controller-sampling",&resources[index].id,"The recorded draws and updates have page, palette and UV bindings. A failed guard skips submission. Before drawing, apply the last admitted texture and palette writes."));
        }
    }
    let mut step_q16 = None;
    if selector == 24 && matches!(argument, 2 | 3) {
        surfaces = scroll(record, image, resources, area, address, argument)?;
        step_q16 = Some(u32::from(argument) << 10);
    } else if selector == 48 || selector == 92 && matches!(area, 104 | 121) {
        let mesh = if selector == 48 { argument } else { 1 };
        let parent = resources
            .iter()
            .find(|r| r.kind == "area-initializer")
            .ok_or_else(invalid)?;
        let at = parent
            .graphics
            .meshes
            .get(usize::from(mesh))
            .ok_or_else(invalid)?;
        tag(&mut record.categories, "object-decoration");
        record.evidence.push(
            match (selector, area) {
                (48, _) => {
                    "BIN/ETC/GAME.EMI#0@0x8019CB94,0x801C8154,0x8019CC1C:state-zero-entity-0B"
                }
                (_, 104) => {
                    "BIN/WORLD02/AREA104.EMI#14@0x801F53D4,0x801F6B18,0x801F57DC:state-zero-mesh-1"
                }
                _ => {
                    "BIN/WORLD03/AREA121.EMI#14@0x801F5918,0x801F68A4,0x801F5D20:state-zero-mesh-1"
                }
            }
            .into(),
        );
        link(record,"mesh",Some(crate::catalog::record::entry_id(&parent.id,"object-mesh",*at)),"After controller allocation state zero selects the AREA directory mesh. The no-slot branch installs nothing.".into());
    } else if selector == 23 {
        tag(&mut record.categories, "object-decoration");
        record.evidence.extend([
            "BIN/ETC/GAME.EMI#0@0x80196234,0x80196240:argument-to-entity+0x0B".into(),
            "BIN/ETC/GAME.EMI#0@0x8019B3B8,0x8019B3BC,0x8019B470:definition-and-program-0".into(),
        ]);
        cast.associate(resources, record, u16::from(argument), &[0]);
    } else if let Some((call, load)) =
        crate::readers::exploration::lookup::regional_call(area, selector)
    {
        let script = owner(resources, call).ok_or_else(invalid)?;
        let offset = usize::try_from(load - 0x801f2c00).map_err(|_| invalid())?;
        link(record,"sprite-lookup",Some(crate::catalog::record::entry_id(&resources[script].id,"sprite-lookup",offset)),
            "Only if the regional callback reaches the definition lookup with the local table active.".into());
    } else {
        link(record,"controller-draw",None,"The controller dispatch alone does not establish a texture read or an untextured draw.".into());
    }
    let position =
        |integer: u8, half: u8| (u32::from(integer) << 16) | (u32::from(half != 0) << 15);
    record.binding = Some(Box::new(Binding::AreaController {
        area,
        selector,
        argument,
        position_q16: [position(x, xf), position(y, yf)],
        guards: op.guards,
        handler,
        callback,
        calls,
        step_q16,
        surface_reads,
        surfaces,
    }));
    Ok(())
}

fn scenario(area: u16, selector: u8, argument: u8) -> Option<u16> {
    match (area, selector, argument) {
        (23, 24, 1) => Some(1),
        (131 | 132, 177, 0) => Some(11),
        _ => None,
    }
}

fn dispatch(
    game: &Code<'_>,
    area: u16,
    selector: u8,
    argument: u8,
    handler: u32,
    entry: u32,
) -> Result<String> {
    let row = 0x801c7c70 + 4 * u32::from(selector);
    if game.word(row)? != handler {
        return Err(invalid());
    }
    let mut reason = format!(
        "GAME 0x8019617C returns 255 on a full list and skips installation. Otherwise slot * 116 receives the argument at +11. Table {row:#010x} selects {handler:#010x}."
    );
    if selector == 24 {
        let second = 0x801c81dc + 4 * u32::from(argument);
        if game.word(0x801c81dc)? != 0x8019f9d0
            || game.word(second)? != *SECONDARY.get(usize::from(argument)).ok_or_else(invalid)?
        {
            return Err(invalid());
        }
        reason.push_str(&format!(" State zero copies +11 to +1 and clears +2. Secondary row {second:#010x} is used on the next dispatch."));
    }
    let region = match (selector, argument) {
        (0, _) => Some(0),
        (14, _) => Some(1),
        (22, _) => Some(2),
        (88, _) => Some(3),
        (24, 2 | 3) => Some(4),
        _ => None,
    };
    if let Some(slot) = region {
        let mut found = None;
        for i in 0..11 {
            let p = 0x801c7f5c + 28 * i;
            if game.word(p + 24)? == u32::from(area) && found.replace(p + 4 * slot).is_some() {
                return Err(invalid());
            }
        }
        let p = found.ok_or_else(invalid)?;
        if game.word(p)? != entry {
            return Err(invalid());
        }
        reason.push_str(&format!(" Area {area} selects regional pointer {p:#010x}."));
    }
    if selector == 112 {
        let p = match area {
            49 => 0x8019f86c,
            117 => 0x8019f884,
            118 => 0x8019f89c,
            169 => 0x8019f8b4,
            171 => 0x8019f8cc,
            _ => return Err(invalid()),
        };
        if game.word(p)? != 0x0c000000 | ((entry >> 2) & 0x3ffffff) {
            return Err(invalid());
        }
        reason.push_str(" Bit 0x400 at 0x8014625A bypasses the regional callback and party mask.");
    }
    Ok(reason)
}

#[derive(Default)]
pub(crate) struct Shared {
    overlays: BTreeMap<u16, (String, Vec<u8>)>,
}

impl Shared {
    pub fn read(&mut self, r: &Resource, payload: &[u8]) -> Result<()> {
        if r.entry != Some(0) {
            return Ok(());
        }
        let (slot, base) = match r.source.as_str() {
            "BIN/ETC/GAME.EMI" => (610, 0x80195800),
            "BIN/SCENARIO/SCENA01.EMI" => (662, 0x801f6c00),
            "BIN/SCENARIO/SCENA11.EMI" => (672, 0x801f6c00),
            _ => return Ok(()),
        };
        if r.load_argument != Some(base)
            || self
                .overlays
                .insert(slot, (r.id.clone(), payload.to_vec()))
                .is_some()
        {
            return Err(invalid());
        }
        Ok(())
    }

    pub fn qualify(self, resources: &mut [Resource], records: &mut [Record]) -> Result<()> {
        crate::readers::exploration::controller_copy::link_chain(records)?;
        let mut owners = BTreeMap::new();
        for (i, r) in resources.iter().enumerate() {
            if r.emi_type == Some(0)
                && let Some(t) = &r.transfer
                && let crate::readers::exploration::loader::Destination::Ram { address, bytes } =
                    t.destination
            {
                owners.insert(r.id.clone(), (i, t.slot, address, bytes));
            }
        }
        let (game_id, bytes) = self.overlays.get(&610).ok_or_else(invalid)?;
        let game = Code::new(0x80195800, bytes)?;
        for (pair, (program, mirror)) in area::bytes(bytes, 0x801c839c - 0x80195800, 32)?
            .as_chunks::<2>()
            .0
            .iter()
            .zip(crate::readers::combat::scene::DIRECTIONS)
        {
            if *pair != [program, u8::from(mirror)] {
                return Err(invalid());
            }
        }
        let mut lookups = BTreeMap::new();
        for r in records.iter() {
            if let Some(Binding::SpriteLookup { call, .. }) = r.binding.as_deref() {
                lookups
                    .entry((r.parent.clone(), *call))
                    .or_insert_with(Vec::new)
                    .push(r.id.clone());
            }
        }
        for r in records {
            let Some(Binding::AreaController {
                area,
                selector,
                argument,
                handler,
                callback,
                calls,
                ..
            }) = r.binding.as_deref_mut()
            else {
                continue;
            };
            let (area, selector, argument) = (*area, *selector, *argument);
            let entry = callback.unwrap_or(*handler);
            let dispatch = dispatch(&game, area, selector, argument, *handler, entry)?;
            r.dependencies.push(Dependency::verified(
                "controller-dispatch",
                game_id,
                &dispatch,
            ));
            let request = area::source_request(&r.source).ok_or_else(invalid)?;
            if request.index != area {
                return Err(invalid());
            }
            let code = r
                .dependencies
                .iter()
                .position(|d| d.kind == "controller-code");
            let (id, slot, condition) = if let Some(n) = scenario(area, selector, argument) {
                let (id, bytes) = self.overlays.get(&(661 + n)).ok_or_else(invalid)?;
                *calls = Some(Code::new(0x801f6c00, bytes)?.calls(entry)?);
                (
                    id.clone(),
                    661 + n,
                    "After the 0x80146870 guard and completion of the scenario transfer at GAME 0x801A778C.",
                )
            } else if matches!(selector, 23 | 48) {
                *calls = Some(game.calls_in(entry, 0x8019a194..0x801a0000)?);
                (
                    game_id.clone(),
                    610,
                    "GAME handles the argument in the allocated entity.",
                )
            } else {
                let id = code
                    .and_then(|i| r.dependencies[i].target.clone())
                    .ok_or_else(invalid)?;
                (
                    id,
                    request.slot,
                    "With the selected AREA transfer complete and its overlay still active.",
                )
            };
            let &(owner, loaded, base, len) = owners.get(&id).ok_or_else(invalid)?;
            if slot != loaded || entry < base || (entry - base) + 4 > len {
                return Err(invalid());
            }
            let edge = Dependency::verified(
                "controller-code",
                &id,
                &format!("Entry {entry:#010x}. {condition}"),
            );
            if let Some(i) = code {
                r.dependencies[i] = edge
            } else {
                r.dependencies.push(edge)
            }
            let calls = calls.as_ref().ok_or_else(invalid)?;
            let mut packets = std::collections::BTreeSet::new();
            for &crate::readers::exploration::dispatch::DirectCall { site: pc, target } in
                &calls.external
            {
                if let Some(op) = crate::readers::combat::effects::opcode(target) {
                    packets.insert(op);
                    tag(
                        &mut r.categories,
                        if op & 4 != 0 && op < 0x80 && !(0x40..0x60).contains(&op) {
                            "textured-effect"
                        } else {
                            "procedural-effect"
                        },
                    );
                }
                if target == 0x8014dd3c
                    && let Some(ids) = lookups.get(&(id.clone(), pc))
                {
                    for lookup in ids {
                        if let Some(dep) = r.dependencies.iter_mut().find(|d| {
                            d.kind == "sprite-lookup" && d.target.as_ref() == Some(lookup)
                        }) {
                            dep.status = "verified".into();
                        } else {
                            r.dependencies.push(Dependency::verified("sprite-lookup",lookup,&format!("The controller reaches the definition search at {pc:#010x} on this branch.")));
                        }
                    }
                }
            }
            let reaches = |address| calls.external.iter().any(|c| c.target == address);
            if reaches(0x8014dd3c) || selector == 112 {
                tag(&mut r.categories, "object-decoration");
            }
            if reaches(0x80155560) {
                tag(&mut r.categories, "area-terrain");
            }
            if reaches(0x8017abdc) {
                let target = r
                    .dependencies
                    .iter()
                    .find(|d| d.kind == "page-writer" && d.status == "verified")
                    .and_then(|d| d.target.as_ref())
                    .ok_or_else(invalid)?;
                let texture = resources
                    .iter_mut()
                    .find(|v| v.id == *target)
                    .ok_or_else(invalid)?;
                tag(&mut texture.categories, "animated-environment");
                texture.uses.push(r.id.clone());
            }
            if (area, selector, argument) == (49, 24, 30) {
                if base != 0x80117000
                    || !calls
                        .external
                        .iter()
                        .any(|p| p.site == 0x80117fac && p.target == 0x8017a9b8)
                {
                    return Err(invalid());
                }
                r.dependencies.push(Dependency::verified("controller-sampling",
                    &crate::catalog::record::entry_id(&id,"effect-primitive",0xfac),
                    "The callback at 0x80117BF4 reaches the AREA049 packet at 0x80117FAC. Use the linked scene CLUT and window when the flag and allocation guards admit the draw."));
            }
            if packets
                .iter()
                .any(|p| matches!(p, 0x24 | 0x2c | 0x34 | 0x3c | 0x64 | 0x74 | 0x7c))
                && !matches!(selector, 48 | 88 | 92)
                && !(selector == 24 && matches!(argument, 2 | 3))
                && !matches!((area, selector, argument), (143, 24, 69))
                && !r
                    .dependencies
                    .iter()
                    .any(|d| d.kind == "controller-sampling" && d.status == "verified")
            {
                r.dependencies.push(Dependency{kind:"controller-sampling".into(),target:None,status:"unresolved".into(),reason:"The reachable textured primitives require their source words, page and palette at submission.".into()});
            }
            if reaches(0x8017abdc)
                || reaches(0x80166c48)
                || reaches(0x80166cb0)
                || matches!(
                    (area, selector, argument),
                    (49, 24, 20) | (77, 24, 5 | 31) | (198, 24, 101)
                )
            {
                tag(&mut r.categories, "animated-environment");
            }
            if let Some(edge) = r
                .dependencies
                .iter_mut()
                .find(|d| d.kind == "controller-draw")
            {
                let reason = if packets.is_empty() {
                    "No direct primitive constructor in this callback. The linked code records its state writes and external calls.".to_owned()
                } else {
                    format!(
                        "Reachable GPU opcodes {packets:02X?} under the recorded branches. A rejected initializer submits no packet."
                    )
                };
                *edge = Dependency::verified("controller-draw", &id, &reason);
            }
            if r.categories.iter().any(|c| c == "unclassified-graphics") {
                tag(&mut r.categories, "field-control")
            }
            r.evidence_status = "consumer-qualified".into();
            for category in &r.categories {
                tag(&mut resources[owner].categories, category);
            }
            resources[owner].uses.push(r.id.clone());
        }
        for r in resources {
            if r.kind == "area-initializer" {
                tag(&mut r.categories, "field-control");
            }
            r.uses.sort();
            r.uses.dedup();
        }
        Ok(())
    }
}
