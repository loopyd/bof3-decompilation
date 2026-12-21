use crate::{
    Error, Result,
    catalog::record::{Binding, Record},
    catalog::{Dependency, Resource},
    readers::combat::graphics::Field,
    readers::exploration::{
        area::{bytes, half},
        dispatch::Calls,
        vram::Pages,
    },
};

fn invalid() -> Error {
    Error::Invalid("invalid AREA copy table, state or page".into())
}

const BASE: usize = 0x2c00;
const FRAMES: [u16; 10] = [
    0x4000, 0x4020, 0x4040, 0x4060, 0x8000, 0x8020, 0x8040, 0x8060, 0xc000, 0xc020,
];
const BANDS: [u16; 4] = [0, 96, 144, 192];

pub(crate) fn inspect(area: u16, r: &mut Resource, code: &[u8]) -> Result<()> {
    let layout = &mut r.graphics;
    match area {
        42 | 48 => {
            let at = table(area)?;
            if bytes(code, at, 12)? != [1, 2, 3, 0, 1, 0, 0, 0, 4, 5, 6, 3]
                || area == 42 && bytes(code, 0x5358 - BASE, 5)? != [0, 64, 72, 80, 88]
            {
                return Err(invalid());
            }
            for k in [0, 1, 2, 4, 5, 8, 9, 10, 11] {
                layout.choice(at + k, Field::StripFrame, 0..=6);
            }
        }
        103 => {
            for (k, v) in FRAMES.iter().enumerate() {
                let at = 0x5a14 - BASE + 2 * k;
                if half(code, at)? != usize::from(*v) {
                    return Err(invalid());
                }
                layout.choice(at, Field::CopyFrame, FRAMES);
            }
        }
        173 => {
            let at = 0x4eec - BASE;
            if bytes(code, at, 8)? != [0, 144, 96, 144, 192, 144, 96, 144] {
                return Err(invalid());
            }
            for k in 0..8 {
                layout.choice(at + k, Field::BandY, BANDS);
            }
        }
        _ => (),
    }
    Ok(())
}

fn table(area: u16) -> Result<usize> {
    Ok(match area {
        42 => 0x534c,
        48 => 0x4e6c,
        _ => return Err(invalid()),
    } - BASE)
}

pub(crate) fn bind(resources: &[Resource], area: u16, calls: &Calls) -> Result<Dependency> {
    let (sites, why): (&[u32], _) = match area {
        42 => (
            &[0x801f3d6c],
            "Initial flag selects 0 or 3. Index +36 selects the destination from 0x801F5358. The three runs use 5,4,7 ticks. Copy 8 by 120 from X 456+8*frame to the chosen column at Y 352.",
        ),
        48 => (
            &[0x801f4234],
            "Index +36 selects X 576 or 640. Flag 13 can start only the first column at frame 3. Three runs at 0x801F4E6C use 5,4,7 ticks. Copy 8 by 120 from X+8*(frame+1) to X at Y 352.",
        ),
        103 => (
            &[0x801f48ac, 0x801f48ec, 0x801f492c, 0x801f4960, 0x801f4edc],
            "0x801F482C splits (368,416,16,32) using Q16 positions into four transfers to (608,256). Zero width or height disables a command. The 0x801F5A14 table selects 32 by 64 frames for (576,256) and (624,256). Preserve untouched rows and the preceding frame between updates.",
        ),
        173 => (
            &[0x801f335c],
            "Flag 80 clear reaches state 3 and copies (576,448,88,48) to (576,256) before state 4 updates the lower band. Set enters state 5 without priming and updates the upper band. Every sixth tick select a source row from 0x801F4EEC or 0x801F4EF0 respectively. Wrap at 24 and read the current page.",
        ),
        196 => (
            &[0x801f389c],
            "Read 16 by 32 from (424,320-(counter>>1)) to (408,288). The byte at +10 starts at zero and wraps at 64.",
        ),
        _ => return Err(invalid()),
    };
    let mut seen: Vec<_> = calls
        .external
        .iter()
        .filter(|c| c.target == 0x8017abdc)
        .map(|c| c.site)
        .collect();
    seen.sort_unstable();
    if seen != sites {
        return Err(invalid());
    }
    let pages = Pages::new(resources)?;
    let owner = pages
        .rectangle([320, 256], [512, 256])
        .ok_or_else(invalid)?;
    Ok(Dependency::verified(
        "page-writer",
        &resources[owner].id,
        &format!(
            "{why} SLUS 0x8017ABDC builds MoveImage. Apply admitted copies in submission order, including terrain transfers. A skipped command leaves the last completed writer."
        ),
    ))
}

pub(crate) fn link_chain(records: &mut [Record]) -> Result<()> {
    let mut controls = Vec::new();
    let mut copies = Vec::new();
    for (index, r) in records.iter().enumerate() {
        match r.binding.as_deref() {
            Some(Binding::AreaController { area: 103, .. })
                if r.dependencies.iter().any(|d| d.kind == "page-writer") =>
            {
                copies.push(index)
            }
            Some(Binding::Environment {
                opcode: 0x82,
                condition: Some(0x4001),
                period: Some(16),
                transfers,
                ..
            }) if transfers.len() == 4
                && transfers.iter().enumerate().all(|(n, t)| {
                    t.destination == [368, 416]
                        && t.source == [384 + 16 * n, 416]
                        && t.extent == [16, 32]
                        && usize::from(t.tick) == 4 * n + 3
                }) =>
            {
                controls.push(index)
            }
            _ => {}
        }
    }
    for index in copies {
        let control = controls
            .iter()
            .copied()
            .find(|&n| records[n].source == records[index].source)
            .ok_or_else(invalid)?;
        let target = records[control].id.clone();
        let user = records[index].id.clone();
        records[index].dependencies.push(Dependency::verified("scroll-source",&target,
   "When condition 0x4001 admits the transfer, the thresholds 3,7,11,15 select X 384,400,416,432 on row 416. The split scroll reads the last completed write at (368,416) or the uploaded words before the first transfer."));
        records[control].uses.push(user);
    }
    Ok(())
}
