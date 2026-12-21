use crate::{
    Error, Result,
    catalog::record::{Binding, PrimitiveSource, Record},
    catalog::{Dependency, Resource},
    readers::combat::graphics::Field,
    readers::exploration::{area::bytes, dispatch::Code},
};

const BASE: u32 = 0x801f6c00;
const STRIP: u32 = 0x801f829c;
const FAN: u32 = 0x801f8624;
const GHOST: u32 = 0x801f8148;

fn invalid() -> Error {
    Error::Invalid("unqualified scenario page or packet".into())
}

fn light(code: &[u8], pc: u32) -> Result<u8> {
    let instruction = bytes(code, (pc - BASE) as usize, 4)?;
    if instruction[1..] != [0, if pc == GHOST { 3 } else { 22 }, 0x24] {
        return Err(invalid());
    }
    Ok(instruction[0])
}

pub(crate) fn inspect(parent: &mut Resource, source: &[u8], n: u8) -> Result<()> {
    let (sites, params): (&[_], &[_]) = match n {
        8 => (
            &[
                (0x801f8170, 0x8017abdc),
                (0x801f81c0, 0x8017abdc),
                (0x801f859c, 0x801f8108),
                (0x801f7714, 0x801f8108),
                (0x801f85d8, 0x801f823c),
            ],
            &[(STRIP, Field::StripLight, 96), (FAN, Field::FanLight, 96)],
        ),
        15 => (
            &[
                (0x801f7bf4, 0x8017c1e4),
                (0x801f7c10, 0x8017aa6c),
                (0x801f7e14, 0x801f7ffc),
                (0x801f7e94, 0x801f81d8),
                (0x801f7fbc, 0x801f81d8),
            ],
            &[(GHOST, Field::GhostLight, 144)],
        ),
        _ => return Ok(()),
    };
    let code = Code::new(BASE, source)?;
    for &(site, target) in sites {
        if code.word(site)? != 0x0c000000 | ((target & 0x0fffffff) >> 2) {
            return Err(invalid());
        }
    }
    for &(pc, field, value) in params {
        if light(source, pc)? != value {
            return Err(invalid());
        }
        parent.graphics.choice((pc - BASE) as usize, field, 0..=255);
    }
    parent.pack = "scene-lighting-verified".into();
    Ok(())
}

pub(crate) fn associate(resources: &[Resource], records: &mut [Record]) -> Result<()> {
    let exe = resources
        .iter()
        .find(|r| r.source == crate::targets::sources::RELEASE)
        .ok_or_else(invalid)?;
    let game = resources
        .iter()
        .find(|r| r.source == "BIN/ETC/GAME.EMI" && r.entry == Some(0))
        .ok_or_else(invalid)?;
    let mut actors = Vec::new();
    for (area, offsets) in [
        (173, &[0x27d9, 0x27eb][..]),
        (174, &[0x2415, 0x2426, 0x243a, 0x244f, 0x262a]),
    ] {
        for &offset in offsets {
            let r = records
                .iter()
                .find(|r| {
                    r.offset == offset
                        && matches!(
                            r.binding.as_deref(),
                            Some(Binding::AreaActor{area:a,handler:0,sprite_id:756,..}) if *a==area
                        )
                })
                .ok_or_else(invalid)?;
            let route = if area == 173 {
                "AREA173 events 7 and 8 call 0x801F4ADC or 0x801F4BB0 via opcode 03. Both use (12,165)."
            } else {
                "AREA174 events 3..5 use 0x801F3D78 or 0x801F3E68 at (12+24*actor index,165). Callback 0x801F3F4C can start the fade out."
            };
            actors.push(Dependency::verified("offscreen-actor", &r.id, route));
        }
    }
    let mut seen = std::collections::BTreeSet::new();
    for r in records {
        let Some(Binding::EffectPrimitive {
            site,
            constructor: 0x8017a9e0,
            opcode: 0x3c,
            source:
                PrimitiveSource::ScenePage {
                    position: Some([832, 256]),
                    bits: 16,
                    blend,
                    clut: None,
                },
        }) = r.binding.as_deref()
        else {
            continue;
        };
        if site.checked_sub(BASE).map(|n| n as usize) != Some(r.offset) || !seen.insert(*site) {
            return Err(invalid());
        }
        let mut links = Vec::new();
        let reason = match (r.source.as_str(), *site, *blend) {
            ("BIN/SCENARIO/SCENA08.EMI", 0x801f8328 | 0x801f8428 | 0x801f8644 | 0x801f87c4, 0) => {
                for (source, route) in [
                    (
                        "BIN/WORLD00/AREA034.EMI",
                        "Event 6 at 0x801F2F74 calls DE 01 via 0x801AAA9C. Callback 0x801F2D1C installs state 6.",
                    ),
                    (
                        "BIN/WORLD02/AREA108.EMI",
                        "Actor script 22 at 0x801F5D08 calls DE 0B for state 10. CA 04 installs interaction callback 0x801F4414. On action 2, selector 12 at 0x801C84EC runs the area sequence. 0x801F55D0 sets scenario state 3. SCENA08 0x801FB404 installs state 0.",
                    ),
                ] {
                    let init = resources
                        .iter()
                        .find(|r| r.source == source && r.kind == "area-initializer")
                        .ok_or_else(invalid)?;
                    links.push(Dependency::verified("area-script", &init.id, route));
                }
                links.push(Dependency::verified("copy-order",&exe.id,"SLUS 0x8017ABDC builds GP0(80h). Bucket 2 appends both copies before GT4 via 0x8014E5A0. Preserve wrap and 16-bit words including STP. U=64 lies outside the 64-word destination. Read previous VRAM there and apply intervening writes before each fan."));
                links.push(Dependency::verified("effect-selector",&game.id,"GAME 0x8019A15C slot 0x51 dispatches SCENA08 0x801F707C. Initial states 0,6,10 select the routes at 0x801FE8A0. No allocation means no copy."));
                "0x801F8170 and 0x801F81C0 copy 64x128 each from (cx-64 or cx,cy-64+240*buffer) to (832,256 or 384). States 1..3 and 7..8 refresh before strips. States 4,5,9 reuse the last copy. State 10 copies once before its fan and state 11 reuses it."
            }
            ("BIN/SCENARIO/SCENA15.EMI", 0x801f8040 | 0x801f8214, 1) => {
                links.extend_from_slice(&actors);
                links.push(Dependency::verified("effect-selector",&game.id,"0x801A9310 calls the area callback. Allocation failure skips 0x9D. GAME 0x801991F8 queues actor references before controller dispatch. 0x801F83AC sets the position before consumption at 0x80199218."));
                links.push(Dependency::verified("copy-order",&exe.id,"Actor flag +24 bit 3 redirects through 0x8014C64C. Add 832 to X and 16+240*(buffer XOR 1) to Y before draw offset 240*buffer. Bucket 7 precedes 6. 0x8014BE6C orders by depth. Apply the actual preceding draws, retaining uncovered words on clip, queue failure or transparent texels."));
                "0x801F7AEC skips modes 1 and 3. Otherwise clear 24x48 at (832+x-12,384) once in the 192x256 scissor, then use the actor at (832+x,421). 0x801F8040 pulses and 0x801F8214 fades. Both sample (x-12,128)..(x+12,176) on page 0x13D, without a CLUT."
            }
            _ => return Err(invalid()),
        };
        links.push(Dependency::verified(
            "direct-color-source",
            &r.parent,
            reason,
        ));
        Dependency::resolve(&mut r.dependencies, links, &r.id)?;
        r.pack = "scene-inputs-verified".into();
        r.evidence_status = "consumer-qualified".into();
    }
    if seen.len() != 6 {
        return Err(invalid());
    }
    Ok(())
}
