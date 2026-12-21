use crate::{
    Error, Result,
    catalog::{Dependency, Resource},
    effects::{is_bank, spell},
    graphics::Field,
    palette::Clut,
    record::{Binding, Record},
    residency::{self, Routes},
    resident,
    vram::Pages,
};
use serde::{Deserialize, Serialize};
use std::collections::{BTreeMap, BTreeSet};

const START: u32 = 0x801eec00;
const PARTICLES: usize = (0x801ef9c0 - START) as usize;
const ORDER: [u8; 16] = [0, 2, 4, 6, 8, 4, 2, 6, 1, 3, 5, 7, 9, 3, 7, 7];

fn invalid(source: &str) -> Error {
    Error::Invalid(format!(
        "{source}: effect resident selector or sampled area has no source"
    ))
}

#[derive(Clone, Copy, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct Draw {
    pub site: u32,
    pub program: u8,
    pub page: u8,
    pub v_base: u8,
    pub flags: u8,
    pub selector: u8,
    pub mode: u8,
    pub variable_mirror: bool,
    pub blend: u8,
}

impl Draw {
    pub fn clut(self) -> Result<Clut> {
        Clut::entity(self.mode, self.selector, self.flags)
    }

    pub fn stage(self, spell: u8, stage: &mut crate::palette::Stage) -> Result<()> {
        if !plans(spell).0.contains(&self) {
            return Err(invalid("palette consumer"));
        }
        let Clut { origin, length } = self.clut()?;
        let marked = matches!(
            spell,
            38 | 45 | 53 | 105 | 110 | 113 | 115 | 130 | 219..=222 | 226 | 227
        );
        stage.restore(origin, origin, length, marked)?;
        if matches!(spell, 105 | 120) {
            stage.clear(origin)?;
        } else if marked && spell != 113 {
            stage.restore(origin, origin, 1, false)?;
        }
        Ok(())
    }

    pub fn entity(self, mirror: bool) -> [u8; 0x60] {
        let mut work = [0; 0x60];
        work[0x24..=0x28].copy_from_slice(&[
            self.flags,
            self.page,
            self.v_base,
            self.selector,
            self.mode,
        ]);
        work[0x2a] = u8::from(self.variable_mirror && mirror);
        work[0x4b] = self.program;
        work[0x5c] = self.blend;
        work
    }
}

pub fn particle(code: &[u8], index: u8) -> Result<u8> {
    code.get(PARTICLES..PARTICLES + 16)
        .and_then(|t| t.get(usize::from(index)))
        .copied()
        .filter(|&s| s < 10)
        .ok_or_else(|| invalid("MAGIC038"))
}

pub fn work_program(spell: u8, argument: u8, direction: u8) -> Result<Option<u8>> {
    let p = match spell {
        75 if argument < 7 => argument / 3,
        105 => 1 + (argument & 1),
        113 if argument < 6 => argument >> 1,
        120 if argument == 0 && direction < 4 => {
            if direction & 2 == 0 {
                0
            } else {
                3
            }
        }
        120 if argument == 1 => 1,
        120 if matches!(argument, 2 | 3) => return Ok(None),
        138 => argument.wrapping_sub(3) & 1,
        213 if argument < 7 => argument % 3,
        _ => return Err(invalid("work argument")),
    };
    Ok(Some(p))
}

fn plans(n: u8) -> (Vec<Draw>, &'static str) {
    let mut v = Vec::new();
    let mut push = |at, program, page, v_base, flags, selector, mode| {
        v.push(Draw {
            site: 0x80000000u32 | at,
            program,
            page,
            v_base,
            flags,
            selector,
            mode,
            variable_mirror: matches!(n, 113 | 114 | 120 | 131 | 154 | 225),
            blend: match n {
                38 | 105 | 113 | 130 => 1,
                45 if at == 0x1ef5c8 => 2,
                _ => 0,
            },
        })
    };
    let why = match n {
        4 | 5 | 29 | 49 | 133..=136 | 156 | 157 => {
            if matches!(n, 5 | 29 | 133..=136) {
                push(0x1efd30, 0, 29, 0, 0, 26, 1);
            } else {
                push(0x1efd30, 0, 29, 0, 4, 160, 0);
            }
            "0x801EF494 classifies the command including alias 155. Work byte 3 selects four or eight bits at 0x801EFC6C."
        }
        6 | 121..=123 => {
            "Bank loaded but no local resident switch or program request. The matching payload in MAGIC004 or MAGIC120 has its own identity."
        }
        38 => {
            for p in 0..10 {
                push(0x1ef384, p, 29, 0, 0, 32, 0);
            }
            "0x801EED0C assigns indices 0..15. The byte lookup at 0x801EF9C0 selects one of ten single-step programs."
        }
        45 | 57 => {
            let (a, b) = if n == 45 {
                (0x1ef0d0, 0x1ef5c8)
            } else {
                (0x1ef384, 0x1efa08)
            };
            for pc in [a, b] {
                push(pc, 0, 29, 0, 4, 160, 0);
            }
            "Both temporary switches initialize group zero program zero. The separate caller animation keeps its own work pointer."
        }
        53 => {
            push(0x1ef3b8, 0, 29, 0, 0, 26, 1);
            push(0x1ef55c, 1, 29, 0, 0, 26, 1);
            "The second request retains the first page and row. Both sequences stay above the overlapping transfer at Y=384."
        }
        75 | 213 => {
            for p in 0..3 {
                push(
                    if n == 75 { 0x1ef270 } else { 0x1ef768 },
                    p,
                    29,
                    0,
                    4,
                    160,
                    0,
                );
            }
            "Seven objects use the quotient by three in MAGIC075 and the remainder in MAGIC213."
        }
        105 => {
            for p in 1..=2 {
                push(0x1efb18, p, 29, 0, 4, 160, 0);
            }
            "0x801EFB0C chooses 1 plus a random low bit. The custom consumer at 0x801EFCF0 reads the resulting cell."
        }
        110 | 130 | 220..=222 | 226 | 227 => {
            let pc = match n {
                110 => 0x1ef618,
                130 => 0x1ef0bc,
                220 | 221 => 0x1ef184,
                222 => 0x1ef104,
                _ => 0x1ef2a0,
            };
            push(
                pc,
                0,
                29,
                0,
                if matches!(n, 110 | 130) { 128 } else { 0 },
                26,
                1,
            );
            "Fixed eight-bit selector 26. The program stays in the upper half of the page before the lower overlay."
        }
        113 => {
            for pc in [0x1f0a68, 0x1f0b20] {
                for p in 0..3 {
                    push(pc, p, 29, 0, 4, 160, 0);
                }
            }
            "0x801EF270 halves the six spawn indices. 0x801F0B0C alternates mirroring on reissue."
        }
        114 => {
            push(0x1f0e2c, 0, 29, 0, 0, 26, 1);
            "The later sheet replaces the first 64 rows. All requested cells use that replacement."
        }
        115 => {
            push(0x1ef23c, 0, 29, 0, 4, 160, 0);
            push(0x1ef774, 1, 29, 0, 4, 160, 0);
            "The two controller entries request programs 0 and 1 respectively."
        }
        120 => {
            for (pc, p) in [(0x1eff4c, 3), (0x1eff5c, 0), (0x1eff84, 1)] {
                push(pc, p, 29, 0, 4, 161, 0);
            }
            "Work byte 11 equal to zero selects 3 or 0 by direction bit 1. One selects 1. Two and three enter non-sprite states."
        }
        131 => {
            push(0x1efa1c, 0, 5, 0, 128, 2, 1);
            push(0x1efc30, 1, 5, 0, 128, 2, 1);
            "Slot 291 for form 7, 290 for form 8 and 292 otherwise. The countdown switches 0 to 1. Every fourth update 0x801EF774 copies nine colors to indices 33..41 and sets STP."
        }
        138 => {
            for p in 0..2 {
                push(0x1ef358, p, 30, 0, 132, 160, 0);
            }
            "The low bit of the target minus three selects the program. The other callback uses the shared battle bank."
        }
        154 | 173 => {
            push(
                if n == 154 { 0x1ef334 } else { 0x1f0608 },
                0,
                29,
                0,
                4,
                160,
                0,
            );
            "Group zero program zero samples the local four-bit sheet."
        }
        219 => {
            push(0x1ef34c, 0, 29, 192, 0, 2, 1);
            push(0x1ef58c, 1, 29, 0, 0, 26, 1);
            "The first program selects the lower replacement at Y=448 and CLUT row 482. The second clears V and switches to row 506."
        }
        225 => {
            push(0x1f00f4, 0, 29, 128, 0, 2, 1);
            "V=128 selects the 64-row replacement at Y=384 with CLUT row 482."
        }
        _ => "",
    };
    (v, why)
}

#[derive(Clone, Copy, Debug)]
pub struct KaizarCycle(u8);

impl Default for KaizarCycle {
    fn default() -> Self {
        Self(33)
    }
}

impl KaizarCycle {
    pub fn update(
        &mut self,
        frame: u32,
        active: u8,
        state: u8,
        stage: &mut crate::palette::Stage,
    ) -> Result<()> {
        if active != 0 && state != 0 && frame & 3 == 0 {
            stage.restore([usize::from(self.0), 482], [33, 482], 9, true)?;
            self.0 += 9;
            if self.0 >= 123 {
                self.0 = 33;
            }
        }
        Ok(())
    }
}

pub(crate) fn inspect(r: &mut Resource, bytes: &[u8]) -> Result<()> {
    if is_bank(r) {
        validate(r, bytes)?;
    }
    if r.load_argument != Some(START) {
        return Ok(());
    }
    let Some(n) = spell(&r.source) else {
        return Ok(());
    };
    let (draws, _) = plans(n);
    let code = crate::dispatch::Code::new(START, bytes)?;
    for draw in draws {
        if code.word(draw.site)? != 0x0c0535ae {
            return Err(invalid(&r.source));
        }
    }
    if n == 38 {
        if bytes.get(PARTICLES..PARTICLES + 16) != Some(&ORDER) {
            return Err(invalid(&r.source));
        }
        for i in 0..16 {
            r.graphics
                .choice(PARTICLES + i, Field::EffectProgram, 0..10);
        }
        r.pack = "particle-selectors-verified".into();
    }
    Ok(())
}

fn band(n: u8, p: u8) -> (u16, u16) {
    match (n, p) {
        (53 | 110 | 220..=222 | 226 | 227, _) => (0, 128),
        (114, _) => (0, 64),
        (131, _) => (0, 192),
        (219, 0) => (192, 64),
        (219, _) => (0, 192),
        (225, _) => (128, 64),
        _ => (0, 256),
    }
}

pub(crate) fn validate(r: &Resource, bytes: &[u8]) -> Result<()> {
    if !is_bank(r) {
        return Ok(());
    }
    let n = spell(&r.source).unwrap_or(131);
    let doc = resident::decode(bytes)?;
    let [group] = doc.groups.as_slice() else {
        return Err(invalid(&r.source));
    };
    let (draws, why) = plans(n);
    if why.is_empty() {
        return Err(invalid(&r.source));
    }
    for draw in draws {
        let seq = group
            .programs
            .get(usize::from(draw.program))
            .ok_or_else(|| invalid(&r.source))?
            .sequence()?;
        let program = crate::animation::decode(bytes, seq.offset, seq.end)?;
        let table = seq.offset + 2 + seq.steps.len() * 2;
        let (_, height) = band(n, draw.program);
        for &rel in program.cell_offsets() {
            let offset = table + usize::from(rel);
            let cell = doc
                .cells
                .binary_search_by_key(&offset, |c| c.offset)
                .map_err(|_| invalid(&r.source))?;
            for (i, part) in doc.cells[cell].parts.iter().enumerate() {
                let (w, h) = part.dimensions()?;
                if n == 131 && offset + 1 + i * 5 == 16453 {
                    if (part.u, part.v, w, h) != (40, 232, 8, 8) {
                        return Err(invalid(&r.source));
                    }
                } else if u16::from(part.v) + u16::from(h) > height {
                    return Err(Error::Invalid(format!(
                        "{} program {} leaves its uploaded rows at cell {offset}",
                        r.id, draw.program
                    )));
                }
            }
        }
    }
    Ok(())
}

fn sources(
    resources: &[Resource],
    indices: &[usize],
    draw: Draw,
    n: u8,
) -> Result<Vec<Dependency>> {
    let mut pages = Pages::new(&[])?;
    let load = |pages: &mut Pages| -> Result<()> {
        for &i in indices {
            pages.install(i, &resources[i], residency::Load::Completed)?;
        }
        Ok(())
    };
    load(&mut pages)?;
    let (v, height) = band(n, draw.program);
    let at = [
        usize::from(draw.page & 15) * 64,
        usize::from(draw.page & 16) * 16 + usize::from(v),
    ];
    let extent = [64 << draw.mode, usize::from(height)];
    let bad = || invalid(&format!("MAGIC{n:03} at {:#010x}", draw.site));
    let sheet = pages.rectangle(at, extent).ok_or_else(bad)?;
    let clut = draw.clut()?;
    let address = clut.address()?;
    pages.stage(address, clut.length)?;
    let palette = pages.active(address, clut.length).ok_or_else(bad)?;
    if v != u16::from(draw.v_base) || Some(palette) != pages.palette(address, clut.length) {
        return Err(bad());
    }
    let mut links = vec![
        Dependency::verified(
            "texture-source",
            &resources[sheet].id,
            &format!(
                "Page {} V={} after the last transfer to the sampled rows.",
                draw.page, v
            ),
        ),
        Dependency::verified(
            "palette",
            &resources[palette].id,
            &format!("Staged CLUT {address:#06x}, {} words.", clut.length),
        ),
    ];
    if (n, draw.program) == (131, 1) {
        for (slot, entry) in [(609, 7), (616, 10)] {
            let mut retained = Pages::new(&[])?;
            for (index, r) in resources
                .iter()
                .enumerate()
                .filter(|(_, r)| r.transfer.as_ref().is_some_and(|t| t.slot == slot))
            {
                retained.install(index, r, residency::Load::Completed)?;
            }
            load(&mut retained)?;
            let strip = retained.rectangle([340, 232], [4, 8]).ok_or_else(bad)?;
            if resources[strip].entry != Some(entry) {
                return Err(bad());
            }
            links.push(Dependency::verified("texture-source",&resources[strip].id,"Part +16453 in program 1 reads four words at X=340 on rows 232..239. The last FIRST or START upload survives the 192-row form load."));
        }
    }
    Ok(links)
}

pub(crate) fn associate(resources: &mut [Resource], records: &mut [Record]) -> Result<()> {
    let mut archives = BTreeMap::<String, Vec<usize>>::new();
    let mut banks = BTreeMap::new();
    for (i, r) in resources.iter().enumerate() {
        if crate::effects::request(&r.source).is_some() {
            archives.entry(r.source.clone()).or_default().push(i);
        }
        if is_bank(r) {
            banks.insert(r.id.clone(), i);
        }
    }
    let mut routes = Routes::default();
    let mut seen = BTreeSet::new();
    let mut uses = BTreeMap::<String, BTreeSet<String>>::new();
    for r in records
        .iter_mut()
        .filter(|r| r.kind == "resident-group" && banks.contains_key(&r.parent))
    {
        let bank = banks[&r.parent];
        let source = resources[bank].source.clone();
        let bad = || invalid(&source);
        let Some(Binding::ResidentGroup { program_offsets }) = r.binding.as_deref() else {
            return Err(bad());
        };
        if !seen.insert(bank) {
            return Err(bad());
        }
        let n = spell(&source).unwrap_or(131);
        let (draws, why) = plans(n);
        let local = &archives[&source];
        let code = archives
            .get(&format!("BIN/BMAGIC/MAGIC{n:03}.EMI"))
            .and_then(|entries| {
                entries
                    .iter()
                    .map(|&i| &resources[i])
                    .find(|c| c.load_argument == Some(START))
            })
            .ok_or_else(bad)?;
        let base = if n == 131 {
            residency::STREAM
        } else {
            residency::EFFECT
        };
        if why.is_empty() || code.callbacks.iter().any(|cb| cb.base == base) == draws.is_empty() {
            return Err(bad());
        }
        let mut links = vec![Dependency::verified("consumer-selection", &code.id, why)];
        let mut programs = BTreeMap::new();
        for &draw in &draws {
            if usize::from(draw.program) >= program_offsets.len() {
                return Err(bad());
            }
            let proof = sources(resources, local, draw, n)?;
            if let Some(old) = programs.insert(draw.program, proof.clone())
                && old != proof
            {
                return Err(bad());
            }
            for d in proof {
                if !links.contains(&d) {
                    links.push(d);
                }
            }
        }
        let mut stored = Vec::new();
        for &i in local {
            let entry = &resources[i];
            let kind = if entry.upload.is_some() {
                "texture-source"
            } else if entry.palette_upload.is_some() {
                "palette"
            } else {
                continue;
            };
            let edge = Dependency::verified(
                kind,
                &entry.id,
                "Stored together. No local resident command samples this input for this selection.",
            );
            if !links
                .iter()
                .any(|d| d.target == edge.target && d.kind == kind)
            {
                links.push(edge.clone());
            }
            stored.push(edge);
        }
        for d in &links {
            uses.entry(d.target.clone().ok_or_else(bad)?)
                .or_default()
                .insert(r.id.clone());
        }
        residency::link_sources(&mut resources[bank].dependencies, &links)?;
        routes.register(r, program_offsets, &links, |p| {
            Ok(programs.get(&p).unwrap_or(&stored).clone())
        })?;
        r.binding = Some(Box::new(Binding::EffectResident {
            program_offsets: program_offsets.clone(),
            draws,
        }));
    }
    if seen.len() != banks.len() {
        return Err(invalid("missing effect group"));
    }
    routes.apply(&banks, records)?;
    for r in resources {
        if let Some(links) = uses.remove(&r.id) {
            r.uses.extend(links);
            r.uses.sort();
            r.uses.dedup();
        }
    }
    if !uses.is_empty() {
        return Err(invalid("effect inputs"));
    }
    Ok(())
}
