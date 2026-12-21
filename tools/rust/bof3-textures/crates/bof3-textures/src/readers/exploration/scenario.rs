use crate::{
    Error, Result,
    catalog::record::{Binding, PrimitiveSource, Record},
    catalog::{Dependency, Resource},
    readers::combat::effects,
    readers::exploration::dispatch::{Calls, Code},
};
use std::collections::{BTreeMap, BTreeSet};

const GAME: u32 = 0x80195800;
const BASE: u32 = 0x801f6c00;
const FIELD: u32 = 0x801d0c00;
const AREA49: u32 = 0x80117000;
const SELECTORS: u32 = 0x801c7c70;
const CALLBACKS: u32 = 0x801c8454;

fn invalid(what: impl std::fmt::Display) -> Error {
    Error::Invalid(format!("unqualified scenario dispatch at {what}"))
}

fn selectors(slot: u16) -> &'static [u8] {
    match slot {
        661 => &[1, 7, 8, 9, 0xb, 0x10],
        662 => &[0x11, 0x12, 0x1c],
        664 => &[0x14, 0x21, 0x22, 0x23, 0x24, 0x25, 0x36, 0x3c],
        665 => &[0x29, 0x2c, 0x2e],
        666 => &[0x26, 0x27],
        668 => &[0x49],
        669 => &[0x50, 0x51, 0x52, 0x57, 0x5f, 0x60],
        670 => &[0x6d],
        671 => &[0x5d, 0x5e],
        672 => &[0x77, 0xb1],
        673 => &[0x77, 0xba],
        674 => &[0x75, 0x85, 0x86],
        676 => &[0x1d, 0x89, 0x9d, 0x9e, 0x9f, 0xa4],
        656 => &[0x69],
        657 => &[0x9c],
        658 => &[0xa0, 0xa1, 0xa2, 0xa3],
        659 => &[0xa7, 0xa8, 0xa9, 0xaa],
        660 => &[0xab, 0xac, 0xad, 0xae, 0xaf, 0xb0],
        732 => &[0x6c, 0x6e],
        _ => &[],
    }
}

fn indirect(code: &mut Code<'_>, slot: u16) -> Result<()> {
    let (pc, table) = match slot {
        656 => (0x801d0c58, 0x801d0c04),
        662 => (0x801fd46c, 0x801fe308),
        663 => (0x801fd0ac, 0x801fe304),
        668 => (0x801f8674, 0x801fddf0),
        669 => (0x801f8c94, 0x801fe8fc),
        732 => (0x801174b8, 0x80118194),
        _ => return Ok(()),
    };
    code.indirect(pc, table)
}

fn packet_sites(calls: &Calls) -> BTreeSet<u32> {
    calls
        .external
        .iter()
        .filter_map(|c| effects::opcode(c.target).map(|_| c.site))
        .collect()
}

#[derive(Default)]
struct Routes {
    draws: BTreeMap<u32, Vec<String>>,
    roots: Vec<String>,
    external: BTreeMap<u32, u32>,
}

impl Routes {
    fn visit(&mut self, code: &Code<'_>, pc: u32, source: String) -> Result<()> {
        let calls = code.calls(pc)?;
        let sites = packet_sites(&calls);
        let states = calls
            .tables
            .iter()
            .find(|t| t.site == pc + 44 || (pc == 0x801d0c10 && t.site == pc + 72));
        let mut branches = BTreeMap::<u32, Vec<String>>::new();
        if let Some(table) = states {
            for (n, &address) in table.targets.iter().enumerate() {
                for site in packet_sites(&code.calls(address)?) {
                    branches.entry(site).or_default().push(n.to_string());
                }
            }
        }
        for site in &sites {
            let gate = branches
                .get(site)
                .map(|v| format!(" in states {}", v.join(",")))
                .unwrap_or_default();
            self.draws
                .entry(*site)
                .or_default()
                .push(format!("{source} at {pc:#010x}{gate}"));
        }
        self.roots.push(format!(
            "{source}={pc:#010x} ({} calls, {} tables, {} packets)",
            calls.external.len(),
            calls.tables.len(),
            sites.len()
        ));
        for c in calls.external {
            self.external.insert(c.site, c.target);
        }
        Ok(())
    }

    fn scenario(&mut self, code: &mut Code<'_>, game: &Code<'_>, slot: u16) -> Result<()> {
        let index = u32::from(slot - 661);
        let directory = game.word(CALLBACKS + 4 * index)?;
        code.boundary(directory);
        let setup = game.word(0x801cd4c0 + 4 * index)?;
        let restore = game.word(0x801cd510 + 4 * index)?;
        code.boundary(setup);
        if restore != 0 {
            code.boundary(restore);
        }
        let mut address = setup;
        let mut group = setup;
        let mut role = "party setup";
        while let Ok(pc) = code.word(address) {
            if code.word(pc).is_err() {
                break;
            }
            if address == restore {
                group = address;
                role = "party restore";
            }
            self.visit(code, pc, format!("{role} {}", (address - group) / 4))?;
            address += 4;
        }
        if address == setup || (restore != 0 && (restore <= setup || group != restore)) {
            return Err(invalid(slot));
        }
        for (j, role) in [
            "stage",
            "actor event",
            "callback +8",
            "callback +12",
            "optional",
        ]
        .iter()
        .enumerate()
        {
            let pc = code.word(directory + 4 * j as u32)?;
            if pc == 0 && j == 4 {
                self.roots.push("optional=absent".into());
            } else {
                self.visit(code, pc, (*role).into())?;
            }
        }
        Ok(())
    }

    fn controllers(&mut self, code: &Code<'_>, game: &Code<'_>, slot: u16) -> Result<()> {
        for &key in selectors(slot) {
            self.visit(
                code,
                game.word(SELECTORS + 4 * u32::from(key))?,
                format!("selector {key:#04x}"),
            )?;
        }
        let indexed: &[u8] = match slot {
            662 => &[1],
            732 => &[20, 30],
            _ => &[],
        };
        for &argument in indexed {
            if game.word(SELECTORS + 4 * 0x18)? != 0x8019f98c {
                return Err(invalid(slot));
            }
            let pc = game.word(0x801c81dc + 4 * u32::from(argument))?;
            self.visit(code, pc, format!("selector 0x18 argument {argument}"))?;
        }
        Ok(())
    }
}

struct Overlay {
    id: String,
    base: u32,
    source: Vec<u8>,
}

impl Overlay {
    fn code(&self) -> Result<Code<'_>> {
        Code::new(self.base, &self.source)
    }
}

#[derive(Default)]
pub(crate) struct Sources(BTreeMap<String, Vec<u8>>);

impl Sources {
    pub(crate) fn read(&mut self, r: &Resource, payload: &[u8]) {
        if matches!(
            r.load_argument,
            Some(0x801f2c00 | GAME | BASE | FIELD | AREA49)
        ) {
            self.0.insert(r.id.clone(), payload.to_vec());
        }
    }

    pub(crate) fn qualify(
        mut self,
        resources: &mut [Resource],
        records: &mut [Record],
    ) -> Result<()> {
        let mut programs = Overlays::default();
        for r in resources.iter() {
            if let Some(bytes) = self.0.remove(&r.id) {
                programs.bind(r, bytes)?;
            }
        }
        programs.qualify(resources, records)
    }
}

#[derive(Default)]
struct Overlays {
    programs: BTreeMap<u16, Overlay>,
    areas: BTreeMap<u16, Overlay>,
}

fn address(slot: u16) -> Option<(u32, u32)> {
    match slot {
        610 => Some((GAME, 30)),
        656..=660 => Some((FIELD, u32::from(slot) - 375)),
        661..=676 | 679 | 680 => Some((BASE, u32::from(slot) - 400)),
        732 => Some((AREA49, 0x104)),
        _ => None,
    }
}

impl Overlays {
    fn bind(&mut self, r: &Resource, payload: Vec<u8>) -> Result<()> {
        let Some(t) = &r.transfer else { return Ok(()) };
        let slot = t.slot;
        let (map, key, base, header) =
            if (683..=882).contains(&slot) && r.load_argument == Some(0x801f2c00) {
                (
                    &mut self.areas,
                    slot - 683,
                    0x801f2c00,
                    u32::from(slot) - 631,
                )
            } else if let Some((base, h)) = address(slot)
                && r.entry == Some(if slot == 732 { 13 } else { 0 })
            {
                (&mut self.programs, slot, base, h)
            } else {
                return Ok(());
            };
        if r.load_argument != Some(base)
            || payload.get(..4) != Some(&header.to_le_bytes())
            || map
                .insert(
                    key,
                    Overlay {
                        id: r.id.clone(),
                        base,
                        source: payload,
                    },
                )
                .is_some()
        {
            return Err(invalid(&r.id));
        }
        Ok(())
    }

    fn program(&self, slot: u16) -> Result<&Overlay> {
        self.programs.get(&slot).ok_or_else(|| invalid(slot))
    }

    fn area(&self, n: u16) -> Result<&Overlay> {
        self.areas.get(&n).ok_or_else(|| invalid(n))
    }

    fn loader(&self, r: &Resource, slot: u16, game: &Code<'_>) -> Result<Vec<Dependency>> {
        let mut links = vec![Dependency::verified(
            "effect-dispatch",
            &self.program(610)?.id,
            "0x8019A0E4 scans the 20 active slots. 0x8019A15C calls the word at 0x801C7C70+4*selector. A disabled or unallocated slot emits nothing. Use only the overlay installed at that address.",
        )];
        if let Some((expected, path, site)) = effects::scene_overlay(&r.source) {
            let n = if slot == 656 { 671 } else { 676 };
            let driver = self.program(n)?;
            let code = driver.code()?;
            let (operand, wait) = match slot {
                656 => (site + 4, 0x801f8d00),
                657 => (site + 4, 0x801fb054),
                658 => (site + 4, 0x801fb904),
                659 => (0x801fcc08, 0x801fcc38),
                660 => (site + 4, 0x801fd0b4),
                _ => return Err(invalid(slot)),
            };
            if slot != expected
                || code.word(site)? != 0x0c0587f7
                || code.word(operand)? != 0x24040000 | u32::from(slot)
                || code.word(wait)? != 0x0c058b40
            {
                return Err(invalid(slot));
            }
            links.push(Dependency::verified("field-effect-loader",&driver.id,
                &format!("{path} requests slot {slot} at {site:#010x}. Check completion at {wait:#010x}. The shared 0x801D0C00 region belongs to this handler only after that request completes and until replaced.")));
        } else if slot == 732 {
            links.push(Dependency::verified("area-residency",&self.area(49)?.id,
                "AREA049 slot 732 installs entry 13 at 0x80117000. The initializer can allocate selector 0x6C. Selector 0x18 arguments 20 and 30 reach 0x80117A30 and 0x80117BF4. The latter tests the flag before spawning 0x6E and 0x6D independently."));
        } else {
            let directory = game.word(CALLBACKS + 4 * u32::from(slot - 661))?;
            links.push(Dependency::verified("scenario-loader",&self.program(610)?.id,
                &format!("GAME 0x801A7814 requests slot {slot}. On completion the scenario byte indexes 0x801C8454. The directory at {directory:#010x} dispatches stage, actor event, +8, +12 and optional +16. Actor byte +7A=255 skips events. Mask 0x4000 uses the common handler. Zero results at +8 and +12 and the null +16 slot take their defaults.")));
        }
        Ok(links)
    }

    fn setup(
        &self,
        slot: u16,
        game: &Code<'_>,
        routes: &Routes,
        resources: &[Resource],
        links: &mut Vec<Dependency>,
    ) -> Result<()> {
        if matches!(slot, 679 | 680) {
            let site = if slot == 679 { 0x801f6d18 } else { 0x801f6d7c };
            if routes.external.get(&site) != Some(&0x80166e88) {
                return Err(invalid(slot));
            }
            for (name, entry) in [("BIN/PLCHAR/PL034.EMI", 3), ("BIN/PLCHAR/PLP034.EMI", 0)] {
                let asset = resources
                    .iter()
                    .find(|r| r.source == name && r.entry == Some(entry))
                    .ok_or_else(|| invalid(name))?;
                links.push(Dependency::verified("party-request",&asset.id,
                    "Party setup 0 calls 0x80166E88 with identifiers 0,3,4 and mode 0. Reuse the resident selection or complete PLP034 then PL034. The actor callback and restore path do not request this bank."));
            }
        }
        if slot == 680 {
            let area = self.area(27)?;
            let actor = game.word(SELECTORS + 4 * 0x2f)?;
            let calls = area.code()?.calls(actor)?;
            if actor != 0x801f2c30
                || !calls
                    .external
                    .iter()
                    .any(|c| c.site == 0x801f2f6c && c.target == 0x8017aa94)
                || calls
                    .external
                    .iter()
                    .any(|c| effects::opcode(c.target).is_some_and(|op| op & 4 != 0))
            {
                return Err(invalid(slot));
            }
            links.push(Dependency::verified("area-residency",&area.id,
                "0x801F6CA4 tests 0x80145AA8 bit 3 before allocation. Selector 0x2F is the AREA027 line effect registered at 0x801F3758. Its callback reaches 0x801F2F6C with no texture. Do not interpret another area's bytes at the same address as this callback."));
        }
        Ok(())
    }

    fn area_links(&self, slot: u16, links: &mut Vec<Dependency>) -> Result<()> {
        let installs: &[(u16, u32, u8)] = match slot {
            661 => &[(1, 0x2d70, 0xb), (25, 0x2c88, 0xb)],
            662 => &[(10, 0x2d24, 0x1c)],
            664 => &[(39, 0x2da0, 0x36), (71, 0x2c78, 0x3c), (71, 0x2d68, 0x25)],
            666 => &[(81, 0x2cdc, 0x27)],
            669 => &[
                (32, 0x3b08, 0x50),
                (32, 0x3e5c, 0x50),
                (34, 0x2d80, 0x51),
                (108, 0x4e4c, 0x51),
            ],
            673 => &[(121, 0x2e08, 0xba)],
            674 => &[(144, 0x3bf8, 0x85)],
            676 => &[
                (173, 0x4b28, 0x9d),
                (173, 0x4bf0, 0x9d),
                (174, 0x3dc8, 0x9d),
                (174, 0x3eb4, 0x9d),
            ],
            658 => &[
                (174, 0x448c, 0xa1),
                (174, 0x4308, 0xa2),
                (174, 0x4718, 0xa2),
                (174, 0x4e20, 0xa3),
            ],
            659 => &[(198, 0x38e4, 0xa7)],
            660 => &[(198, 0x3484, 0xac)],
            732 => &[(49, 0x3664, 0x6c)],
            _ => &[],
        };
        for &(idx, offset, selector) in installs {
            let a = self.area(idx)?;
            let pc = 0x801f0000 + offset;
            check_store(&a.code()?, pc, selector)?;
            links.push(Dependency::verified("area-script",&a.id,&format!("AREA{idx:03} {pc:#010x} installs selector {selector:#04x} on successful allocation. Dispatch requires the matching loaded code.")));
        }
        Ok(())
    }

    fn actor_events(
        &self,
        game: &Code<'_>,
        routes: &mut Routes,
        code: &Code<'_>,
        records: &mut [Record],
        links: &mut Vec<Dependency>,
    ) -> Result<()> {
        if game.word(0x80195df8)? != 0x801aaa64
            || game.word(0x801aaa9c)? != 0x0040f809
            || code.word(0x801fd7c4)? != 0x0c0535ae
            || code.word(0x801fd82c)? != 0x0c065807
        {
            return Err(invalid("SCENA10 actor event"));
        }
        let events = self.program(671)?;
        let mut matched = BTreeSet::new();
        for (area, action, first) in [(75u16, 13u8, 8u32), (86, 1, 0)] {
            let map = self.area(area)?;
            let directory = 0x801f2c00
                + u32::from(crate::readers::combat::scene::DIRECTORIES[usize::from(area)]);
            let script = map.code()?;
            let commands = script.word(script.word(directory + 16)? + 4 * u32::from(action))?;
            let table = script.word(directory + 60)? + 4 * first;
            for (n, pc) in [(0, 0x801fd734), (1, 0x801fd814)] {
                if script.word(table + 4 * n)? != pc
                    || script.word(commands + 4 * n)? & 0xffff != 0xde | (first + n) << 8
                {
                    return Err(invalid(table));
                }
                routes.visit(
                    code,
                    pc,
                    format!("AREA{area:03} action {action}, DE {}", first + n),
                )?;
            }
            links.push(Dependency::verified("area-script",&map.id,&format!("AREA{area:03} action {action} at {commands:#010x}. GAME 0x801AAA9C indexes directory +60 at {table:#010x}. 0x801FD814 retries by rewinding two bytes if allocation returns 255. Otherwise install 0x5D.")));
            let groups = records
                .iter()
                .filter_map(|r| {
                    let Binding::ResidentGroup { program_offsets } = r.binding.as_deref()? else {
                        return None;
                    };
                    if crate::readers::exploration::area::source_request(&r.source)?.index != area {
                        return None;
                    }
                    Some((r.id.clone(), (r.parent.clone(), program_offsets.clone())))
                })
                .collect::<BTreeMap<_, _>>();
            for actor in records
                .iter_mut()
                .filter(|r| r.parent == map.id && r.kind == "area-actor")
            {
                let op = crate::readers::exploration::area::bytes(
                    &map.source,
                    actor.offset,
                    actor.size,
                )?;
                if op[0] >> 4 != 0 || op.get(16) != Some(&action) {
                    continue;
                }
                let (n, row) =
                    crate::readers::exploration::area::bytes(&events.source, 0xe894 - 0x6c00, 96)?
                        .as_chunks::<6>()
                        .0
                        .iter()
                        .enumerate()
                        .find(|(_, row)| {
                            u16::from_le_bytes([row[2], row[3]])
                                == u16::from_be_bytes([op[6], op[7]])
                                && u16::from_le_bytes([row[4], row[5]])
                                    == u16::from_be_bytes([op[8], op[9]])
                        })
                        .ok_or_else(|| invalid(&actor.id))?;
                if row[0] as usize != n || !matched.insert(n) {
                    return Err(invalid(n));
                }
                let key = actor
                    .dependencies
                    .iter()
                    .find(|d| d.kind == "resident-group")
                    .and_then(|d| d.target.as_ref())
                    .ok_or_else(|| invalid(&actor.id))?;
                let (bank, offsets) = groups.get(key).ok_or_else(|| invalid(key))?;
                let selector = row[1];
                let offset = *offsets
                    .get(usize::from(selector))
                    .ok_or_else(|| invalid(key))?;
                actor.dependencies.push(Dependency::verified("event-script",&events.id,&format!("0x801FD734 matches coordinates in row {n} at 0x801FE894. If flag {} is set, clear the active byte. Otherwise select {selector} and clear +0x2A.",row[0]+32)));
                actor.dependencies.push(Dependency::verified("animation",&crate::catalog::record::entry_id(bank,"animation-program",offset),&format!("0x801FD7C4 selects {selector} on the visible event branch, after the initial program.")));
            }
        }
        if matched.len() != 16 {
            return Err(invalid("SCENA10 coordinates"));
        }
        Ok(())
    }

    fn qualify(self, resources: &mut [Resource], records: &mut [Record]) -> Result<()> {
        let game = self.program(610)?.code()?;
        for pc in [
            0x8019a15c, 0x8019f9b8, 0x801a7858, 0x801a78d4, 0x801a7954, 0x801a79e4, 0x801a7a84,
            0x801c1e24, 0x801c1e70,
        ] {
            if game.word(pc)? != 0x0040f809 {
                return Err(invalid(pc));
            }
        }
        if game.word(0x801a7814)? != 0x0c0587f7 || game.word(0x801a7818)? != 0x24840295 {
            return Err(invalid("GAME loader"));
        }
        let exe = resources
            .iter()
            .find(|r| r.source == crate::targets::sources::RELEASE)
            .ok_or_else(|| invalid("SLUS"))?
            .id
            .clone();
        let mut draws = BTreeMap::<String, Vec<usize>>::new();
        let mut controllers = BTreeMap::<u16, Vec<Dependency>>::new();
        for (n, r) in records.iter().enumerate() {
            match r.binding.as_deref() {
                Some(Binding::EffectPrimitive { .. }) => {
                    draws.entry(r.parent.clone()).or_default().push(n)
                }
                Some(Binding::AreaController {
                    area,
                    selector,
                    argument,
                    ..
                }) => {
                    let slot = match (*area, *selector, *argument) {
                        (23, 0x18, 1) => 662,
                        (49, 0x18, 20 | 30) => 732,
                        (131 | 132, 0xb1, _) => 672,
                        _ => continue,
                    };
                    controllers.entry(slot).or_default().push(Dependency::verified("area-controller",&r.id,"The guarded controller placement must execute and obtain a free slot before dispatch."));
                }
                _ => (),
            }
        }
        for slot in (656..=676).chain([679, 680, 732]) {
            let overlay = self.program(slot)?;
            let mut code = overlay.code()?;
            indirect(&mut code, slot)?;
            let mut routes = Routes::default();
            let index = resources
                .iter()
                .position(|r| r.id == overlay.id)
                .ok_or_else(|| invalid(slot))?;
            let mut links = self.loader(&resources[index], slot, &game)?;
            if overlay.base == BASE {
                routes.scenario(&mut code, &game, slot)?;
            }
            routes.controllers(&code, &game, slot)?;
            if slot == 671 {
                self.actor_events(&game, &mut routes, &code, records, &mut links)?;
            }
            spawn(&code, &mut routes, slot)?;
            self.setup(slot, &game, &routes, resources, &mut links)?;
            self.area_links(slot, &mut links)?;
            if let Some(v) = controllers.remove(&slot) {
                links.extend(v)
            }
            if let Some(draws) = draws.get(&overlay.id) {
                if slot == 658 {
                    crate::readers::display::particle::bind(records, draws, &overlay.source)?;
                }
                for &n in draws {
                    crate::readers::combat::scene_packet::bind(
                        resources,
                        &mut records[n],
                        &overlay.source,
                    )?;
                }
            }
            let r = &mut resources[index];
            crate::readers::combat::scene::tag(&mut r.categories, "field-control");
            if matches!(slot, 679 | 680) {
                crate::readers::combat::scene::tag(&mut r.categories, "field-character");
            }
            if slot == 670 {
                links.push(Dependency::verified("effect-installer",&self.program(732)?.id,"AREA049 entry 13 at 0x80117D84 installs 0x6D only when the second allocation succeeds. SCENA09 supplies its function at 0x801F735C."));
            }
            if slot == 668 {
                if packet_sites(&code.calls(0x801f8804)?) != BTreeSet::from([0x801f885c])
                    || routes.draws.contains_key(&0x801f885c)
                {
                    return Err(invalid(slot));
                }
                routes.draws.insert(0x801f885c,vec!["isolated rectangle helper 0x801F8804. No US call, pointer or registered callback in this overlay reaches it".into()]);
            }
            if slot == 672 {
                let choices = code.switch(0x801f7648)?;
                if choices.targets.get(10) != Some(&0x801f767c)
                    || game.word(SELECTORS + 4 * 0x77)? != 0x801f7174
                {
                    return Err(invalid(slot));
                }
                r.evidence.push("AREA136 case 10 at 0x801F767C can install 0x77 in state 1. In SCENA11 the target 0x801F7174 is a delay-slot store followed by the 0x801F7178 state update. The SCENA12 draw table at that address is absent. AREA131/132 use 0xB1 at 0x801F70B4.".into());
            }
            for n in draws.remove(&r.id).unwrap_or_default() {
                let record = &mut records[n];
                let Some(Binding::EffectPrimitive {
                    site,
                    constructor,
                    opcode,
                    source,
                }) = record.binding.as_deref()
                else {
                    return Err(invalid(slot));
                };
                let owners = routes
                    .draws
                    .remove(site)
                    .ok_or_else(|| invalid(format!("{slot}/{site:#010x}")))?;
                if effects::opcode(*constructor) != Some(*opcode)
                    || code.word(*site)? != 0x0c000000 | ((*constructor & 0x0fffffff) >> 2)
                {
                    return Err(invalid(*site));
                }
                record.dependencies.push(Dependency::verified(
                    "packet-dispatch",
                    &r.id,
                    &format!(
                        "{}. Other states bypass this site. Keep the original constructor.",
                        owners.join(" or ")
                    ),
                ));
                if matches!(source, PrimitiveSource::Untextured) {
                    if slot == 658 && matches!(*site, 0x801d2a54 | 0x801d35a8) {
                        record.dependencies.push(Dependency::verified("primitive-constructor",&exe,"SLUS 0x8017AA30 emits an untextured TILE_1. Color comes from the linked GPU readback. Edit the input pose or source graphics. The tile has no independent inverse."));
                        record.pack = "particle-inputs-verified".into();
                        record.evidence_status = "consumer-qualified".into();
                        continue;
                    }
                    record.dependencies.push(Dependency::verified("primitive-constructor",&exe,&format!("SLUS {constructor:#010x} creates untextured opcode {opcode:#04x}. The geometry and colors come from code. No texel or CLUT inverse.")));
                    record.pack = "fixed-primitive-verified".into();
                    record.evidence_status = "consumer-qualified".into();
                }
            }
            if !routes.draws.is_empty() {
                return Err(invalid(format!("unrecorded packets at slot {slot}")));
            }
            Dependency::resolve(&mut r.dependencies, links, &r.id)?;
            r.evidence.extend(routes.roots);
            r.decode = "scenario-dispatch-verified".into();
            if r.pack == "preservation-only" {
                r.pack = "fixed-dispatch-verified".into()
            }
            r.evidence_status = "consumer-qualified".into();
            r.findings=vec!["The executable and callback tables are fixed. Follow linked packets and graphics inputs for edits. Each listed route is conditional on residency, selector and state.".into()];
        }
        Ok(())
    }
}

fn installations(slot: u16) -> &'static [(u32, u32, u8)] {
    match slot {
        661 => &[(0x9314, 0x9380, 0x10)],
        662 => &[(0x84d0, 0x853c, 0x12), (0x8910, 0x897c, 0x11)],
        664 => &[
            (0x7e8c, 0x7ee0, 0x21),
            (0x8394, 0x83d4, 0x24),
            (0x93a4, 0x9410, 0x14),
            (0x9444, 0x94b0, 0x14),
            (0x94e4, 0x9550, 0x14),
            (0xb508, 0xb578, 0x22),
            (0xbcc4, 0xbd30, 0x23),
            (0xc0c0, 0xc12c, 0x25),
        ],
        665 => &[
            (0x85b4, 0x8614, 0x2e),
            (0x8778, 0x87e8, 0x29),
            (0x9624, 0x9690, 0x2c),
        ],
        666 => &[(0x757c, 0x75bc, 0x26)],
        668 => &[(0xd61c, 0xd65c, 0x49)],
        669 => &[
            (0xac80, 0xacd8, 0x52),
            (0xad28, 0xad70, 0x52),
            (0xb39c, 0xb404, 0x51),
            (0xbb1c, 0xbb5c, 0x57),
            (0xbebc, 0xbf00, 0x5f),
            (0xd308, 0xd350, 0x5f),
            (0xd7ec, 0xd834, 0x5f),
            (0xd910, 0xd958, 0x60),
        ],
        671 => &[
            (0x90e4, 0x912c, 0x69),
            (0x9e14, 0x9e80, 0x5d),
            (0xa114, 0xa180, 0x5e),
            (0xa290, 0xa2fc, 0x5d),
            (0xd82c, 0xd8b4, 0x5d),
        ],
        672 => &[(0x767c, 0x76bc, 0x77)],
        673 => &[
            (0x82c8, 0x8308, 0x77),
            (0x83d0, 0x8410, 0x77),
            (0x8488, 0x84c8, 0x77),
            (0x972c, 0x976c, 0x77),
            (0x9a64, 0x9aa4, 0x77),
        ],
        674 => &[
            (0x87b0, 0x881c, 0x75),
            (0x88bc, 0x8928, 0x75),
            (0x89a0, 0x8a0c, 0x75),
            (0xaec8, 0xaf34, 0x86),
        ],
        676 => &[
            (0xa37c, 0xa3c0, 0xaf),
            (0xa57c, 0xa5bc, 0xab),
            (0xa5c0, 0xa600, 0xb0),
            (0xa6e0, 0xa748, 0x89),
            (0xb078, 0xb0e4, 0x9c),
            (0xb928, 0xb994, 0xa0),
            (0xb9d4, 0xba40, 0x9f),
            (0xc268, 0xc2d4, 0xa4),
            (0xc36c, 0xc3dc, 0x1d),
            (0xcc8c, 0xccd0, 0xa9),
            (0xce48, 0xce8c, 0xa8),
            (0xcf44, 0xcf88, 0xaa),
            (0xd0d8, 0xd11c, 0xab),
            (0xd3e8, 0xd42c, 0xad),
            (0xd49c, 0xd4e0, 0xae),
            (0xdc9c, 0xdd00, 0x9e),
        ],
        _ => &[],
    }
}

fn spawn(code: &Code<'_>, routes: &mut Routes, slot: u16) -> Result<()> {
    for &(allocation, assign, selector) in installations(slot) {
        let call = 0x801f0000 + allocation;
        let pc = 0x801f0000 + assign;
        if routes.external.get(&call) != Some(&0x8019601c) {
            return Err(invalid(format!("allocator at {call:#010x}")));
        }
        check_store(code, pc, selector)?;
        routes.roots.push(format!("{call:#010x} allocates for selector {selector:#04x} at {pc:#010x}. Only the successful branch installs it."));
    }
    match slot {
        661 => routes.roots.push("Slots 0x01, 0x07, 0x08 and 0x09 have dispatch entries but no matching US install in the loaded scripts. Keep their conditional packet definitions separate from active writes.".into()),
        656 => {
            if code.word(0x801d0c90)? != 0x24130069
                || code.word(0x801d0d58)? != 0xa0333fcd
                || [0x801d0ca4,0x801d0d0c,0x801d0d98].iter().any(|pc| routes.external.get(pc)!=Some(&0x8019601c)) {
                return Err(invalid(slot));
            }
            check_store(code,0x801d0ce0,0x69)?;
            check_store(code,0x801d0de4,0x69)?;
            routes.roots.push("0x801D0CE0, 0x801D0D58 and 0x801D0DE4 spawn work for 0x69. The two loops each request four child slots. Unlike the script allocator these writes assume free slots. The byte at +1 selects the state.".into());
        }
        732 => {
            for (call,pc,k) in [(0x80117c9c,0x80117cdc,0x6e),(0x80117d44,0x80117d84,0x6d)] {
                if routes.external.get(&call)!=Some(&0x8019601c) {return Err(invalid(call));}
                check_store(code,pc,k)?;
            }
        }
        _=>()
    }
    Ok(())
}

fn check_store(code: &Code<'_>, pc: u32, selector: u8) -> Result<()> {
    let store = code.word(pc)?;
    let constant = 0x24000000 | (store & 0x1f0000) | u32::from(selector);
    if store >> 26 != 40
        || !matches!(store as u16, 5 | 0x3fcd)
        || !(1..=22).any(|i| code.word(pc - 4 * i).ok() == Some(constant))
    {
        return Err(invalid(format!("selector {selector:#04x} at {pc:#010x}")));
    }
    Ok(())
}
