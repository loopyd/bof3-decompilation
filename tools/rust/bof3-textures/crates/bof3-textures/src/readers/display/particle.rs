use crate::{
    Error, Result,
    catalog::record::{Binding, PrimitiveSource, Record},
    catalog::{Dependency, Resource},
    readers::combat::graphics::Field,
    readers::exploration::{area::bytes, dispatch::Code},
};

const BASE: u32 = 0x801d0c00;
const STEP: u32 = 0x801d2348;
const POSE: u32 = 0x801d2f80;
const OVERLAY: &str = "BIN/SCENARIO/SCE15EF1.EMI";
const PARTY: &str = "BIN/PLCHAR/PL247.EMI";

fn invalid() -> Error {
    Error::Invalid("unqualified AREA174 particle input".into())
}

fn offset(pc: u32) -> usize {
    (pc - BASE) as usize
}

pub(crate) fn inspect(r: &mut Resource, src: &[u8]) -> Result<()> {
    if r.source != OVERLAY {
        return Ok(());
    }
    let code = Code::new(BASE, src)?;
    for (pc, word) in [
        (0x801d21c0, 0x0c065807),
        (0x801d220c, 0x0c053959),
        (0x801d2324, 0x24040050),
        (0x801d2344, 0x0c0535b7),
        (STEP, 0x24050024),
        (0x801d234c, 0x0c0534a4),
        (0x801d240c, 0x0c05edbd),
        (0x801d2e54, 0x0c065807),
        (0x801d2ea0, 0x0c053959),
        (0x801d2f7c, 0x0c0535ae),
        (POSE, 0x24040007),
        (0x801d2f84, 0x0c0534a4),
        (0x801d3044, 0x0c05edbd),
        (0x801d393c, 0x00280010),
        (0x801d3940, 0x00300020),
        (0x801d3944, 0x00640030),
        (0x801d3948, 0x00780060),
        (0x801d40ac, 0),
    ] {
        if code.word(pc)? != word {
            return Err(invalid());
        }
    }
    r.graphics
        .choice(offset(STEP), Field::ParticleCursor, (0..=36).step_by(2));
    r.graphics.choice(offset(POSE), Field::ParticlePose, 0..8);
    r.pack = "particle-inputs-verified".into();
    Ok(())
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Effect {
    Scatter,
    Gather,
}

impl Effect {
    fn input(self, src: &[u8]) -> Result<(usize, u8, usize, u8)> {
        let step = bytes(src, offset(STEP), 4)?;
        let pose = bytes(src, offset(POSE), 4)?;
        if step[1..] != [0, 5, 0x24]
            || pose[1..] != [0, 4, 0x24]
            || step[0] > 36
            || step[0] & 1 != 0
            || pose[0] > 7
        {
            return Err(invalid());
        }
        Ok(match self {
            Self::Scatter => (1, 80, usize::from(step[0] / 2), 121),
            Self::Gather => (0, pose[0], 0, 122),
        })
    }
}

pub(crate) fn bind(records: &mut [Record], draws: &[usize], code: &[u8]) -> Result<()> {
    for (site, effect) in [(0x801d2a54, Effect::Scatter), (0x801d35a8, Effect::Gather)] {
        let n=draws.iter().copied().find(|&n|matches!(records[n].binding.as_deref(),
            Some(Binding::EffectPrimitive{site:s,opcode:0x68,source:PrimitiveSource::Untextured,..}) if *s==site)).ok_or_else(invalid)?;
        let (root, selector, step, _) = effect.input(code)?;
        let (member, slot, offset, why) = match effect {
            Effect::Scatter => (
                4,
                1,
                0x2523,
                "AREA174 action 21 calls DE 0A at 0x801F58F4. Root 1 takes 0x801D2344. The root-zero 0x4D branch cannot run for party member 4 here.",
            ),
            Effect::Gather => (
                2,
                2,
                0x2533,
                "AREA174 action 22 calls DE 13 at 0x801F5950. Controller 0xA3 waits for 0x80146864 == 0x29 before allocation. 0x801D2F7C selects step zero.",
            ),
        };
        let actor = records
            .iter()
            .find(|r| {
                r.offset == offset
                    && matches!(r.binding.as_deref(),
            Some(Binding::AreaParty{area:174,identifier:i,slot:s,..}) if (*i,*s)==(member,slot))
            })
            .ok_or_else(invalid)?;
        let mut links = vec![Dependency::verified("particle-actor", &actor.id, why)];
        let selectors = if effect == Effect::Scatter {
            80..=80
        } else {
            0..=7
        };
        for k in selectors {
            let pose=records.iter().find(|r|r.source==PARTY && matches!(r.binding.as_deref(),
                Some(Binding::FieldSelection{root:a,party_id:Some(i),selector:s,..}) if (*a,*i,*s)==(root,member,k))).ok_or_else(invalid)?;
            links.push(Dependency::verified(if k==selector{"particle-pose"}else{"particle-pose-option"},&pose.id,&format!(
                "SCENA15 0x801FE464 loads 7,4,2. GAME 0x801C1254 chooses PL247 root {root}, party slot {slot} and palette 0. Selector {k:#04x}, step {step}. SLUS 0x8014DC08 queues (832,384), outside the readback."
            )));
        }
        if effect == Effect::Scatter {
            for (at, id, pc, program) in [
                (0x24f0, 772, 0x801f571du32, 0x1a3e),
                (0x2501, 775, 0x801f57dc, 0x0f24),
            ] {
                let resident = records
                    .iter()
                    .find(|r| {
                        r.offset == at
                            && matches!(r.binding.as_deref(),
                    Some(Binding::AreaActor{area:174,sprite_id:i,..}) if *i==id)
                    })
                    .ok_or_else(invalid)?;
                let animation = records
                    .iter()
                    .find(|r| {
                        r.source == resident.source
                            && r.kind == "animation-program"
                            && r.offset == program
                    })
                    .ok_or_else(invalid)?;
                links.push(Dependency::verified("particle-actor",&resident.id,&format!("AREA174 DE 0A at {pc:#010x} passes resident {id} to controller 0xA1. Copy the current cell, page, mirror and CLUT. No party upload.")));
                links.push(Dependency::verified("particle-program",&animation.id,"Action opcode 0E selects this program before DE 0A. The cell depends on the actor clock."));
            }
        }
        links.push(Dependency::verified("particle-readback",&records[n].parent,
            "Controllers 0xA1/0xA3 share 0x801D40AC. On success clear 128 by 256 at (832,256), queue a clone centered at (48,100) and wait two ticks. The queue retains pointers, so use the last slot contents and completed draws. A full queue skips the actor. Allocation failure skips both writes and decrements the existing timer modulo 256. Row 0 reads 32 by 48 at startup. Row 1 reads 96 by 120 after any success. StoreImage at 0x801D240C or 0x801D3044 captures the current page, including intervening writers. Scan two halves into ten-byte rows at 0x800EA200. Skip zero words. Alternate visible particles over 80 ticks."));
        records[n].dependencies.extend(links);
    }
    Ok(())
}
