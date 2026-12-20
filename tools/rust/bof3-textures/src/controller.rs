use crate::{
    Error, Result, area,
    catalog::Resource,
    digest::sha256_hex,
    record::{Binding, Builder, Record},
    scene::{Operation, contains, link, palette_contains, tag},
};
use emi_ex_v2::image::ArchiveImage;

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
            0x380,
            "59bf79d50493f42f011d6553ddc4577dadf6cc1bc7fdbd14035750752da587b4",
        )
    } else {
        (
            0x374,
            "3fad08f4348544d1e0d2a5ab0b5c31871725881083662377df7b94ccf3a52f94",
        )
    };
    if sha256_hex(area::bytes(source, start, size)?) != expected {
        return Err(invalid());
    }
    let variant = u32::from(argument - 2);
    let mut words = vec![0xbb509100 | variant];
    if ocean {
        words.push(0xbb28a100 | variant);
    } else {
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
    let index = resources
        .iter()
        .position(|r| r.area_surface.is_some())
        .ok_or_else(invalid)?;
    let terrain = image.entry(index)?;
    link(
        record,
        "surface-coordinates",
        Some(resources[index].id.clone()),
        "SLUS_004.22@0x80155560 reads the local UV directory before generating the packet.".into(),
    );
    let mut surfaces = Vec::new();
    for word in words {
        let view = area::resolve(terrain, word)?;
        let texture = resources.iter().find(|r| {
            view.uv.iter().all(|[u, v]| {
                contains(
                    r,
                    usize::from(view.normal_page & 15) * 64 + usize::from(*u) / 4,
                    256 + usize::from(*v),
                )
            })
        });
        let palette = resources.iter().find(|r| palette_contains(r, view.clut));
        link(
            record,
            "texture-source",
            texture.map(|r| r.id.clone()),
            format!("0x{word:08x} normal page before later transfers."),
        );
        link(
            record,
            "palette",
            palette.map(|r| r.id.clone()),
            format!("0x{word:08x} original staging before later writes."),
        );
        surfaces.push((word, view));
    }
    for name in ["world-map", "animated-environment", "textured-effect"] {
        tag(&mut record.categories, name);
    }
    link(record,"scroll-phase",None,"Initial phase includes 0x80143E6C & 15. Gate 0x8014832E bit 2 advances the second coordinate, wrapping its integer part from above height+8 to -8. Generated packets have no fixed inverse.".into());
    Ok(surfaces)
}

pub(crate) fn add(
    builder: &mut Builder<'_>,
    image: &ArchiveImage,
    resources: &[Resource],
    cast: &crate::scene::Cast,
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
    if address >= 0x801d0c00 || callback.is_some() {
        let target = owner(resources, address).map(|i| resources[i].id.clone());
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
    if matches!(selector, 0 | 14 | 22 | 88 | 92) {
        tag(&mut record.categories, "world-map");
    }
    let mut surfaces = Vec::new();
    let mut step_q16 = None;
    if selector == 24 && matches!(argument, 2 | 3) {
        surfaces = scroll(record, image, resources, area, address, argument)?;
        step_q16 = Some(u32::from(argument) << 10);
    } else if selector == 23 {
        tag(&mut record.categories, "object-decoration");
        record.evidence.extend([
            "BIN/ETC/GAME.EMI#0@0x80196234,0x80196240:argument-to-entity+0x0B".into(),
            "BIN/ETC/GAME.EMI#0@0x8019B3B8,0x8019B3BC,0x8019B470:definition-and-program-0".into(),
        ]);
        cast.associate(resources, record, u16::from(argument), &[0]);
    } else if let Some((call, load)) = crate::lookup::regional_call(area, selector) {
        let script = owner(resources, call).ok_or_else(invalid)?;
        let offset = usize::try_from(load - 0x801f2c00).map_err(|_| invalid())?;
        link(record,"sprite-lookup",Some(crate::record::entry_id(&resources[script].id,"sprite-lookup",offset)),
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
        step_q16,
        surfaces,
    }));
    Ok(())
}
