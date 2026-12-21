use std::collections::{BTreeMap, BTreeSet};

use crate::{
    Error, Result,
    catalog::{Dependency, Resource},
    palette::Clut,
    record::{Binding, Record},
    residency::{self, Load},
    vram::Pages,
};

pub(crate) const BANK: &str = "2cd03f3e11d86c2de1fdcc3b3c996eece1c02c45957f71a94362ac95e8959934";
pub(crate) const COMMON: &str = "f25ef137618bc024a6aec98c2c4d9a571c6f23884762fb4567406e6552b383c1";
pub(crate) const MENU: &str = "77d963c56e3ba6b1619323e3007c25d70300e855ac9f4b088ddce2604f92e140";
const STRIKE: [u8; 16] = [0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 7, 8, 8];
const COLORS: [u8; 8] = [0, 1, 1, 2, 3, 4, 5, 5];
const SYMBOL: [u8; 16] = [
    255, 255, 255, 5, 4, 255, 3, 255, 255, 255, 255, 255, 255, 255, 255, 255,
];

fn invalid() -> Error {
    Error::Invalid("battle resident selection exceeds its source or callback".into())
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Selection {
    pub group: u8,
    pub program: u8,
    pub mirrored: bool,
    pub flags: u8,
    pub page: u8,
    pub v_base: u8,
    pub selector: u8,
    pub mode: u8,
    sort: u8,
}

impl Selection {
    pub fn entity(self) -> [u8; 0x60] {
        let mut work = [0; 0x60];
        work[0x24..=0x2c].copy_from_slice(&[
            self.flags,
            self.page,
            self.v_base,
            self.selector,
            self.mode,
            self.sort,
            u8::from(self.mirrored),
            0,
            self.group,
        ]);
        work[0x4b] = self.program;
        work
    }

    pub fn clut(self) -> Result<Clut> {
        Clut::entity(self.mode, self.selector, self.flags)
    }
}

pub fn strike(kind: u8, direction: u8) -> Result<Selection> {
    let color = COLORS.get(usize::from(kind)).ok_or_else(invalid)?;
    if direction >= 4 {
        return Err(invalid());
    }
    Ok(Selection {
        group: 0,
        sort: 0,
        program: STRIKE[usize::from(kind * 2 + (direction >> 1))],
        mirrored: if kind == 6 {
            direction & 1 != 0
        } else {
            matches!(direction, 1 | 2)
        },
        flags: 0x84,
        page: 0x1d,
        v_base: 0,
        selector: 0xb0 + color,
        mode: 0,
    })
}

pub fn status(mask: u16, previous: u8) -> Result<Option<(u8, Selection)>> {
    if !matches!(previous, 0 | 3 | 4 | 6) {
        return Err(invalid());
    }
    let bit = (1..16)
        .map(|step| (previous + step) & 15)
        .find(|&bit| mask & 0x58 & (1 << bit) != 0)
        .unwrap_or(previous);
    let program = SYMBOL[usize::from(bit)];
    Ok((program != 255).then_some((
        bit,
        Selection {
            group: 1,
            sort: 2,
            program,
            mirrored: false,
            flags: 0x80,
            page: 5,
            v_base: 240,
            selector: 255,
            mode: 0,
        },
    )))
}

fn menu(program: u8) -> Selection {
    Selection {
        group: 2,
        sort: 1,
        program,
        mirrored: false,
        flags: 0x80,
        page: 0x1e,
        v_base: 0,
        selector: 27,
        mode: 1,
    }
}

pub fn grid(unlocked: u32, row: u8, column: u8) -> Result<Option<Selection>> {
    if row >= 3 || column >= 6 {
        return Err(invalid());
    }
    let id = 6 * row + column;
    Ok((unlocked & (1 << id) != 0).then_some(menu(id)))
}

pub fn history(id: u8) -> Result<Option<Selection>> {
    match id {
        0..=17 => Ok(Some(menu(id))),
        255 => Ok(None),
        _ => Err(invalid()),
    }
}

pub fn confirmation(value: u8) -> Selection {
    menu(if value == 255 { 19 } else { 18 })
}

pub(crate) fn validate_cells(cells: &[crate::cell::Cell]) -> Result<()> {
    for cell in cells {
        for part in &cell.parts {
            let (w, h) = part.dimensions()?;
            let fits = match cell.offset {
                12..1792 => true,
                1792..2736 => u16::from(part.v) + u16::from(h) <= 16,
                2736..3692 => u16::from(part.u) + u16::from(w) <= 128,
                _ => false,
            };
            if !fits {
                return Err(Error::Invalid(format!(
                    "cell at {} leaves the battle strip or dragon sheet",
                    cell.offset
                )));
            }
        }
    }
    Ok(())
}

pub(crate) fn check_tables(code: &[u8]) -> Result<()> {
    if code.get(0x1a894..0x1a8a4) != Some(&SYMBOL)
        || code.get(0x1a8a4..0x1a8ac) != Some(&COLORS)
        || code.get(0x1a8b0..0x1a8c0) != Some(&STRIKE)
    {
        return Err(invalid());
    }
    Ok(())
}

type Archives = BTreeMap<u16, Vec<usize>>;

fn load(
    resources: &[Resource],
    archives: &Archives,
    slot: u16,
    mode: Load,
    pages: &mut Pages,
) -> Result<()> {
    for &i in archives.get(&slot).ok_or_else(invalid)? {
        pages.install(i, &resources[i], mode)?;
    }
    Ok(())
}

fn entry(resources: &[Resource], archives: &Archives, slot: u16, number: usize) -> Result<usize> {
    archives
        .get(&slot)
        .and_then(|rows| {
            rows.iter()
                .copied()
                .find(|&i| resources[i].entry == Some(number))
        })
        .ok_or_else(invalid)
}

fn callbacks(
    resources: &[Resource],
    archives: &Archives,
    slot: u16,
    digest: &str,
    calls: &[u32],
) -> Result<usize> {
    archives
        .get(&slot)
        .and_then(|rows| {
            rows.iter().copied().find(|&i| {
                let r = &resources[i];
                r.sha256 == digest
                    && r.callbacks
                        .iter()
                        .filter(|cb| cb.base == residency::BATTLE)
                        .map(|cb| cb.call)
                        .eq(calls.iter().copied())
            })
        })
        .ok_or_else(invalid)
}

#[derive(Default)]
struct Inputs {
    linked: [Vec<Dependency>; 3],
}

impl Inputs {
    fn add(&mut self, group: usize, kind: &str, source: &Resource, why: &str) {
        self.linked[group].push(Dependency::verified(kind, &source.id, why));
    }

    fn prove(resources: &[Resource], archives: &Archives, bank: usize) -> Result<Self> {
        let mut inputs = Self::default();
        let slot = resources[bank].transfer.as_ref().ok_or_else(invalid)?.slot;
        let common = callbacks(resources, archives, slot, COMMON, &[0x801e6774, 0x801e6d00])?;
        let menu = callbacks(
            resources,
            archives,
            slot,
            MENU,
            &[0x800ad2c4, 0x800ad6f4, 0x800ada24, 0x800add1c],
        )?;
        inputs.add(0,"consumer-selection",&resources[common],"0x800ABA0C/BB90 set type and direction. 0x801E6834 mirrors, 0x801EB4A4 selects one of six CLUTs and 0x801EB4B0 selects the program. 0x801E68F4 ticks.");
        inputs.add(1,"consumer-selection",&resources[common],"0x801E8FA8 scans the 0x58 mask cyclically from the next bit. 0x801EB494 maps 3/4/6 to 5/4/3. Zero on entry skips the request. An unchanged bit keeps its cursor at 0x801E70BC.");
        inputs.add(2,"consumer-selection",&resources[menu],"0x800B02B8 scans the unlocked 3 by 6 grid. 0x800ADB24 and 0x800ADE1C skip 255 in the two history arrays. 0x800AD7E8 and 0x800AD8E0/FC select static confirmations.");
        for (s, digest, site, why) in [
            (
                295,
                "7a29d3925e9e0b194ac676141fe15268fc42e94e38ca5a48c84a82f360fde5bd",
                0x801efb30,
                "MAGIC003 uses paired indices at 0x801F00B8 and direction lookup 0x801F0B04 at 0x801EFCC4.",
            ),
            (
                309,
                "fd51ebffdf921758b4cea4f08b7aa804a25bceccd13dc609b5cd3579023ac53e",
                0x801efb44,
                "MAGIC020 requests indices 0..7 at 0x801EF1D8 and maps directions through 0x801EFEC4 at 0x801EFCDC.",
            ),
            (
                325,
                "b5f37d4c2f43a6a3e64347bda756c0beab6f20ebcd0425a6e1bb9d1aaf6af9e2",
                0x801eef38,
                "MAGIC052 uses program 5, page 29 and CLUT 0x7EC4 at 0x801EF040.",
            ),
            (
                403,
                "ab7bdc553e7d5f60617260967a9e64509dc057141ac64ee6a53e36776b8c6474",
                0x801ef584,
                "MAGIC138 uses program 5 at 0x801EF654 after switching from the local bank to the battle bank.",
            ),
        ] {
            let code = callbacks(resources, archives, s, digest, &[site])?;
            inputs.add(0, "consumer-selection", &resources[code], why);
        }
        let at = |slot, number| entry(resources, archives, slot, number);
        let mut pages = Pages::new(&[])?;
        let install = |pages: &mut Pages, s, mode| load(resources, archives, s, mode, pages);
        for (s, e) in [(609, 7), (616, 10)] {
            install(&mut pages, s, Load::Completed)?;
            let strip = at(s, e)?;
            if pages.rectangle([320, 240], [64, 16]) != Some(strip) {
                return Err(invalid());
            }
            inputs.add(1,"texture-source",&resources[strip],"0x801E6EC8 selects page 5 and V=240. The last FIRST or START strip wins. A skipped load retains its predecessor.");
        }
        install(&mut pages, slot, Load::Completed)?;
        let local = |address| {
            archives[&slot]
                .iter()
                .copied()
                .find(|&i| resources[i].load_argument == Some(address))
                .ok_or_else(invalid)
        };
        let hit = local(0x80036e00)?;
        let symbol = local(0x800357e0)?;
        let previous = local(0x1a080200)?;
        pages.stage(0x7bcf, 16)?;
        pages.stage(0x7e80, 256)?;
        pages.stage(0x7ec0, 256)?;
        if pages.active(0x7bcf, 16) != Some(symbol)
            || pages.active(0x7ec0, 256) != Some(hit)
            || pages.page(0x1d) != Some(previous)
            || pages.rectangle([320, 240], [64, 16]) != Some(at(616, 10)?)
        {
            return Err(invalid());
        }
        inputs.add(0,"palette",&resources[hit],"0x801D1668 restores row 27 before the dirty upload at 0x8014E22C. Only subpalettes 0..5 are selected.");
        inputs.add(
            1,
            "palette",
            &resources[symbol],
            "0x801D1634 copies 16 words at (240,495). The dirty upload supplies CLUT 0x7BCF.",
        );
        inputs.add(0,"prior-page",&resources[previous],"The opening sheet owns (832,256) until the strike upload replaces it. A restricted or skipped request leaves it intact.");
        for mode in [
            Load::Bypassed,
            Load::AudioOnly,
            Load::Interrupted,
            Load::Completed,
        ] {
            let mut branch = pages.clone();
            install(&mut branch, 5, mode)?;
            let expected = match mode {
                Load::Completed => Some(at(5, 3)?),
                Load::Interrupted => None,
                _ => Some(previous),
            };
            if branch.page(0x1d) != expected || branch.active(0x7ec0, 256) != Some(hit) {
                return Err(invalid());
            }
        }
        inputs.add(0,"texture-source",&resources[at(5,3)?],"0x801D270C, 0x801D28B0 or 0x8009B594 requests slot 5. A completed graphics load replaces page 0x1D and retains row 507.");
        install(&mut pages, 0, Load::Completed)?;
        pages.stage(0x7e80, 256)?;
        pages.stage(0x7ec0, 256)?;
        if pages.rectangle([896, 256], [64, 256]) != Some(at(0, 0)?)
            || pages.page(0x1d) != Some(at(0, 2)?)
            || pages.active(0x7ec0, 256) != Some(at(0, 1)?)
        {
            return Err(invalid());
        }
        inputs.add(2,"texture-source",&resources[at(0,0)?],"0x800A4714 requests slot 0. The stone cells address the first 128 texels per row from X=896.");
        inputs.add(
            2,
            "palette",
            &resources[at(0, 1)?],
            "After the wait at 0x800A474C, 0x800A4764 restores the 256-color menu row.",
        );
        install(&mut pages, 3, Load::Completed)?;
        pages.stage(0x7ec0, 256)?;
        if pages.rectangle([896, 256], [64, 256]) != Some(at(3, 0)?)
            || pages.page(0x1d) != Some(at(0, 2)?)
            || pages.active(0x7ec0, 256) != Some(at(3, 1)?)
        {
            return Err(invalid());
        }
        inputs.add(
            0,
            "prior-page",
            &resources[at(0, 2)?],
            "The menu icons at X=832 survive slot 3. A later strike upload must replace them.",
        );
        inputs.add(2,"replacement",&resources[at(3,0)?],"Slot 3 replaces X=896 on menu exit. This invalidates stone draws without supplying X=832.");
        inputs.add(
            0,
            "palette",
            &resources[at(3, 1)?],
            "0x800A4BCC or 0x800A590C restores row 27 after the slot 3 wait.",
        );
        install(&mut pages, 4, Load::Completed)?;
        pages.stage(0x7e80, 256)?;
        if pages.page(0x1d) != Some(at(4, 3)?)
            || pages.active(0x7ec0, 256) != Some(at(3, 1)?)
            || pages.active(0x7bcf, 16) != Some(symbol)
            || pages.palette(0x7ec0, 256) != Some(at(4, 4)?)
            || pages.palette(0x7bcf, 16) != Some(at(4, 5)?)
        {
            return Err(invalid());
        }
        inputs.add(
            0,
            "texture-source",
            &resources[at(4, 3)?],
            "Slot 4 completes at 0x801D3F74 and restores the strike sheet at X=832.",
        );
        for (group, number) in [(0, 4), (1, 5)] {
            inputs.add(group,"palette-base",&resources[at(4,number)?],"Slot 4 replaces the base words. 0x801D3FD4 restores only row 26, so this CLUT retains its previous active owner until explicitly copied.");
        }
        Ok(inputs)
    }
}

fn validate_selection(group: u8, selectors: &[u8], cluts: &[u16]) -> Result<()> {
    let mut programs = BTreeSet::new();
    let mut colors = BTreeSet::new();
    let mut check = |draw: Selection| -> Result<()> {
        if draw.group != group {
            return Err(invalid());
        }
        programs.insert(draw.program);
        colors.insert(draw.clut()?.address()?);
        Ok(())
    };
    match group {
        0 => {
            for kind in 0..8 {
                for direction in 0..4 {
                    check(strike(kind, direction)?)?;
                }
            }
        }
        1 => {
            for previous in [0, 3, 4, 6] {
                for mask in [0, 8, 16, 24, 64, 72, 80, 88] {
                    if let Some((_, draw)) = status(mask, previous)? {
                        check(draw)?;
                    }
                }
            }
        }
        2 => {
            for id in 0..18 {
                let draw = grid(1 << id, id / 6, id % 6)?.ok_or_else(invalid)?;
                if history(id)? != Some(draw) || grid(0, id / 6, id % 6)?.is_some() {
                    return Err(invalid());
                }
                check(draw)?;
            }
            if history(255)?.is_some() {
                return Err(invalid());
            }
            check(confirmation(255))?;
            check(confirmation(0))?;
        }
        _ => return Err(invalid()),
    }
    if !programs.iter().eq(selectors) || !colors.iter().eq(cluts) {
        return Err(invalid());
    }
    Ok(())
}

fn writer_links(
    writers: &mut BTreeMap<String, Vec<Dependency>>,
    group: &Record,
    links: &[Dependency],
    returned_palette: &str,
) -> Result<()> {
    for edge in links {
        let source = edge.target.as_ref().ok_or_else(invalid)?;
        let kind = match edge.kind.as_str() {
            "palette" | "palette-base" => "consumer-selection",
            "texture-source" | "prior-page" | "replacement" => "texture-page",
            _ => continue,
        };
        let back = writers.entry(source.clone()).or_default();
        back.push(Dependency::verified(kind, &group.id, &edge.reason));
        if kind != "texture-page" {
            continue;
        }
        if edge.kind == "replacement" {
            back.push(Dependency::verified("palette",returned_palette,
                "Slot 3 restores row 507 but replaces only the menu sheet at X=896. It ends the stone draw and supplies no strike texels at X=832."));
            continue;
        }
        for bank in links
            .iter()
            .filter(|d| matches!(d.kind.as_str(), "palette" | "palette-base"))
        {
            let id = bank.target.as_ref().ok_or_else(invalid)?;
            let why = if bank.kind == "palette-base" {
                "Slot 4 changes the base bank only. Until a copy publishes it, use the previous active CLUT."
            } else if edge.kind == "prior-page" {
                "If the strike load is skipped, X=832 retains this page. A draw still uses the active row 507."
            } else {
                &bank.reason
            };
            back.push(Dependency::verified("palette", id, why));
        }
    }
    Ok(())
}

pub(crate) fn associate(resources: &mut [Resource], records: &mut [Record]) -> Result<()> {
    let mut archives = Archives::new();
    let mut banks = BTreeMap::new();
    for (i, r) in resources.iter().enumerate() {
        if let Some(t) = &r.transfer {
            archives.entry(t.slot).or_default().push(i);
        }
        if r.sha256 == BANK {
            banks.insert(r.id.clone(), i);
        }
    }
    let mut proofs = BTreeMap::new();
    for (id, &i) in &banks {
        let proof = Inputs::prove(resources, &archives, i)?;
        let r = &mut resources[i];
        residency::link_sources(
            &mut r.dependencies,
            &proof.linked.iter().flatten().cloned().collect::<Vec<_>>(),
        )?;
        proofs.insert(id.clone(), proof);
    }
    let mut groups = BTreeSet::new();
    let mut uses = BTreeMap::<String, BTreeSet<String>>::new();
    let returned_palette = resources[entry(resources, &archives, 3, 1)?].id.clone();
    let mut writers = BTreeMap::new();
    let mut routes = residency::Routes::default();
    for r in records.iter() {
        if !banks.contains_key(&r.parent) {
            continue;
        }
        if let Some(Binding::BattleResident {
            group,
            program_offsets,
            selectors,
            cluts,
            ..
        }) = r.binding.as_deref()
        {
            validate_selection(*group, selectors, cluts)?;
            if program_offsets.len() != [9, 8, 20][usize::from(*group)]
                || !groups.insert((r.parent.clone(), *group))
            {
                return Err(invalid());
            }
            let links = &proofs[&r.parent].linked[usize::from(*group)];
            writer_links(&mut writers, r, links, &returned_palette)?;
            for d in links {
                uses.entry(d.target.clone().ok_or_else(invalid)?)
                    .or_default()
                    .insert(r.id.clone());
            }
            routes.register(r,program_offsets,links,|selector|{
                let mut dependencies=links.iter().filter(|d|matches!(d.kind.as_str(),"texture-source"|"palette"|"palette-base")).cloned().collect::<Vec<_>>();
                for d in &mut dependencies {
                    if !selectors.contains(&selector){
                        d.reason="Stored status artwork only. The mask 0x58 never requests this program or its cells.".into();
                    }else if d.kind!="palette-base"{
                        d.reason=format!("Group {group} draw input if current at submission. See the group for load order.");
                    }
                }
                Ok(dependencies)
            })?;
        }
    }
    if groups.len() != banks.len() * 3 {
        return Err(invalid());
    }
    routes.apply(&banks, records)?;
    for r in resources {
        if let Some(links) = writers.remove(&r.id) {
            Dependency::resolve(&mut r.dependencies, links, &r.id)?;
        }
        if let Some(consumers) = uses.remove(&r.id) {
            r.uses.extend(consumers);
            r.uses.sort();
            r.uses.dedup();
        }
    }
    if !uses.is_empty() || !writers.is_empty() {
        return Err(invalid());
    }
    Ok(())
}
