use std::{
    collections::{BTreeMap, BTreeSet},
    ops::Range,
};

use crate::{
    Error, Result,
    battle::{Request, Route},
    catalog::{Dependency, Resource},
    loader::Destination,
    palette::{Clut, Stage},
    record::{Binding, Record},
    sprite_bank,
};

const BASE: u32 = 0x8003b800;
const LOGIC: u32 = 0x80096800;
const FORMS: u32 = 0x800b499c;

fn invalid(why: &str) -> Error {
    Error::Invalid(format!("unqualified battle bank: {why}"))
}

pub fn party(hint: u8, facing: u8, transformed: bool) -> Result<Option<u16>> {
    if hint >= 19 || facing >= 4 {
        return Err(invalid("party hint or facing"));
    }
    let side = u16::from(facing >> 1);
    Ok(if transformed {
        [7, 13, 14, 15]
            .iter()
            .position(|&h| h == hint)
            .map(|j| 513 + 4 * side + j as u16)
    } else {
        Some(475 + 19 * side + u16::from(hint))
    })
}

pub fn encounter(hint: u8, facing: u8, flags: u8) -> Result<Option<u16>> {
    if flags & 0x10 != 0 {
        return Ok(None);
    }
    party(hint & 127, facing, false)
}

pub fn rei(root: u8, facing: u8, transformed: bool) -> Result<u16> {
    if root >= 3 || facing >= 4 {
        return Err(invalid("Rei position"));
    }
    Ok(572 + 4 * u16::from(transformed) + 2 * u16::from(facing >> 1) + u16::from(root != 0))
}

pub fn dragon(logic: &[u8], form: u8, facing: u8, hint: u8) -> Result<Option<u16>> {
    if form >= 26 || facing >= 4 || hint >= 19 {
        return Err(invalid("form, facing or hint"));
    }
    let offset = (FORMS - LOGIC + 8 * u32::from(form) + 4 * u32::from(facing >> 1)) as usize;
    let pointer = u32::from_le_bytes(crate::area::bytes(logic, offset, 4)?.try_into().unwrap());
    if matches!(form, 10 | 19 | 20) {
        if pointer != 0 {
            return Err(invalid("reserved form"));
        }
        return Ok(None);
    }
    let index = if matches!(form, 3 | 11 | 13) {
        0
    } else {
        usize::from(hint)
    };
    let relative = pointer
        .checked_sub(LOGIC)
        .ok_or_else(|| invalid("form table pointer"))? as usize;
    let slot = u16::from_le_bytes(
        crate::area::bytes(logic, relative + 2 * index, 2)?
            .try_into()
            .unwrap(),
    );
    if index == 12 && slot == 0 {
        return Ok(None);
    }
    if !(521..=571).contains(&slot) && !(580..=595).contains(&slot) {
        return Err(invalid("form slot"));
    }
    Ok(Some(slot))
}

pub fn restore(facing: u8, status: u16, override_pose: bool) -> Result<Vec<u8>> {
    if facing >= 4 {
        return Err(invalid("restore facing"));
    }
    let mut selectors = vec![4 + facing];
    if status & 0x2080 != 0 {
        selectors.push(24 + facing)
    }
    if status & 0x800 != 0 {
        selectors.push(48 + facing)
    }
    if override_pose {
        selectors.push(28 + facing)
    }
    Ok(selectors)
}

#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Installed {
    pub slot: u16,
    pub root: usize,
    pub bytes: Range<u32>,
}

#[derive(Clone, Debug, Default, PartialEq, Eq)]
pub struct Banks {
    header: Option<[u32; 3]>,
    active: [Option<Installed>; 3],
}

fn intersection(a: &Range<u32>, b: &Range<u32>) -> Option<Range<u32>> {
    let span = a.start.max(b.start)..a.end.min(b.end);
    (!span.is_empty()).then_some(span)
}

fn destination(resource: &Resource) -> Result<Range<u32>> {
    let t = resource
        .transfer
        .as_ref()
        .ok_or_else(|| invalid("missing transfer"))?;
    match t.destination {
        Destination::Expanded { address, bytes, .. } | Destination::Ram { address, bytes } => {
            let end = address
                .checked_add(bytes)
                .ok_or_else(|| invalid("transfer overflow"))?;
            if bytes == 0 || resource.load_argument != Some(address) {
                return Err(invalid("RAM address"));
            }
            Ok(address..end)
        }
        _ => Err(invalid("non-RAM transfer")),
    }
}

fn check_range(r: &Resource, req: &Request, span: &Range<u32>) -> Result<()> {
    let t = r
        .transfer
        .as_ref()
        .ok_or_else(|| invalid("missing descriptor"))?;
    let header = matches!(req.route, Route::Party { .. });
    let start = if header { BASE + 12 } else { span.start };
    let count = if header { 3 } else { 1 };
    if span.start < BASE
        || span.end > LOGIC
        || req.slot != t.slot
        || req.lba != t.archive_lba
        || req.roots.len() != count
        || (header && span.start != BASE)
        || req.roots[0].start != start
        || req.roots.last().unwrap().end != span.end
        || req.roots.iter().any(|v| v.is_empty())
        || req
            .roots
            .windows(2)
            .any(|pair| pair[0].end != pair[1].start)
    {
        return Err(invalid("descriptor and root extents disagree"));
    }
    Ok(())
}

impl Banks {
    pub fn get(&self, root: usize) -> Option<&Installed> {
        self.active.get(root)?.as_ref()
    }

    pub fn transfer(&mut self, resource: &Resource, flags: u8, completed: bool) -> Result<()> {
        let t = resource
            .transfer
            .as_ref()
            .ok_or_else(|| invalid("missing transfer"))?;
        if !completed || flags & 0x20 != 0 && !t.admitted_with_flag_20 {
            return Ok(());
        }
        let write = destination(resource)?;
        let bank = resource.battle_request.as_ref();
        if let Some(req) = bank {
            check_range(resource, req, &write)?
        }
        if intersection(&(BASE..BASE + 12), &write).is_some() {
            self.header = None;
            self.active.fill(None);
        }
        for old in &mut self.active {
            if old
                .as_ref()
                .is_some_and(|o| intersection(&o.bytes, &write).is_some())
            {
                *old = None
            }
        }
        let Some(req) = bank else { return Ok(()) };
        if req.roots.len() == 3 {
            self.header = Some(std::array::from_fn(|i| req.roots[i].start));
        }
        if let Some(header) = self.header {
            for (root, bytes) in req.roots.iter().enumerate() {
                if let Some(i) = header.iter().position(|&a| a == bytes.start) {
                    self.active[i] = Some(Installed {
                        slot: req.slot,
                        root,
                        bytes: bytes.clone(),
                    })
                }
            }
        }
        Ok(())
    }
}

pub fn stage_palette(
    stage: &mut Stage,
    source: usize,
    root: &sprite_bank::Root,
    slot: usize,
    selector: u8,
) -> Result<Clut> {
    if !(120..=124).contains(&selector) {
        return Err(invalid("sprite palette destination"));
    }
    let entry = root
        .palettes
        .get(slot)
        .ok_or_else(|| invalid("palette slot"))?;
    let clut = Clut::entity(2, selector, 0)?;
    stage.install_sprite(source, entry, clut)?;
    Ok(clut)
}

#[derive(Default)]
pub(crate) struct Forms(BTreeMap<u16, BTreeSet<[u8; 3]>>);

impl Forms {
    pub(crate) fn read(logic: &[u8]) -> Result<Self> {
        let mut slots = Self::default();
        for form in 0..26 {
            for side in 0..2 {
                for hint in 0..19 {
                    if let Some(slot) = dragon(logic, form, side * 2, hint)? {
                        slots.0.entry(slot).or_default().insert([form, side, hint]);
                    }
                }
            }
        }
        Ok(slots)
    }

    fn check(&mut self, r: &Request) -> Result<()> {
        match &r.route {
            Route::Party {
                hint,
                side,
                transformed,
                ..
            } => {
                if party(*hint, *side * 2, *transformed)? != Some(r.slot) {
                    return Err(invalid("party slot"));
                }
            }
            Route::Rei {
                nonzero_root,
                side,
                transformed,
            } => {
                if rei(u8::from(*nonzero_root), *side * 2, *transformed)? != r.slot {
                    return Err(invalid("Rei slot"));
                }
            }
            Route::Transformation {
                forms,
                sides,
                hints,
            } => {
                let mut expected = BTreeSet::new();
                for &form in forms {
                    for &side in sides {
                        for hint in 0..19 {
                            if hints.as_ref().is_none_or(|rows| rows.contains(&hint)) {
                                expected.insert([form, side, hint]);
                            }
                        }
                    }
                }
                if self.0.remove(&r.slot) != Some(expected) {
                    return Err(invalid("form lookup"));
                }
            }
        }
        Ok(())
    }
}

fn overlap(req: &Request, party: &Request) -> Result<Option<String>> {
    let Route::Party { hint, roots, .. } = &party.route else {
        return Err(invalid("missing three-root party"));
    };
    let (root, why) = match &req.route {
        Route::Party { .. } => return Ok(None),
        Route::Rei { nonzero_root, .. } => {
            let Some(j) = roots.iter().position(|p| p.selector_id == 4) else {
                return Ok(None);
            };
            if (j != 0) != *nonzero_root {
                return Ok(None);
            }
            (j, "Rei root number at entity +0x2C")
        }
        Route::Transformation { hints: None, .. } => (
            0,
            "MAGIC151 0x801EF878 uses the first identifier in the hint row",
        ),
        Route::Transformation {
            hints: Some(rows), ..
        } => {
            if !rows.contains(hint) {
                return Ok(None);
            }
            let j = roots
                .iter()
                .position(|p| matches!(p.selector_id, 0 | 7))
                .ok_or_else(|| invalid("missing dragon actor"))?;
            (j, "the acting Ryu root")
        }
    };
    let write = &req.roots[0];
    let parts = party
        .roots
        .iter()
        .enumerate()
        .filter_map(|(i, old)| {
            let hit = intersection(old, write)?;
            Some(format!(
                "root {i} +{:#x}..+{:#x}",
                hit.start - old.start,
                hit.end - old.start
            ))
        })
        .collect::<Vec<_>>();
    if parts.is_empty() {
        return Err(invalid("replacement misses party bank"));
    }
    let result = if party.roots[root].start == write.start {
        "The matching address selects the replacement. Other intersecting roots lose their previous binding."
    } else {
        "The transfer starts elsewhere. This combination cannot supply the requested actor. Keep the overwrite separate from a draw."
    };
    Ok(Some(format!(
        "Hint {hint} uses {why} ({root}). Writes {}. {result}",
        parts.join(", ")
    )))
}

fn request_rule(req: &Request) -> &'static str {
    match &req.route {
        Route::Party {
            transformed: false, ..
        } => {
            "Use family 1 or 2 from facing bit 1. GAME 0x80197B84 skips on flag 0x10. BATTLE 0x801E7A70 and MAGIC131 0x801EF368 can restore the ordinary bank."
        }
        Route::Party {
            transformed: true, ..
        } => {
            "BATTLE 0x801E7B34 checks consecutive active records for bit 0 of +0x128. MAGIC131 0x801EF224 also requires actor 4. Only hints 7, 13, 14 and 15 have transformed replacements."
        }
        Route::Rei {
            transformed: true, ..
        } => {
            "MAGIC064 0x801EF344 uses root zero versus nonzero and facing below two versus at least two. 0x801EF480 waits before selecting the transformed pose."
        }
        Route::Rei {
            transformed: false, ..
        } => {
            "BATTLE 0x801E75C0 restores Rei by root number and facing, waits at 0x801E7640 and selects facing plus four."
        }
        Route::Transformation { hints: None, .. } => {
            "MAGIC151 0x801EF420 uses the first halfword for forms 3, 11 and 13. After completion 0x801EF87C reinstalls root zero."
        }
        Route::Transformation { forms, .. } if forms == &[25] => {
            "BATTLE 0x801E7AB0 takes the form 25 table when flag 0x8000 is clear, using the acting entity's facing and the current hint."
        }
        Route::Transformation { .. } => {
            "MAGIC151 0x801EF0CC or MAGIC131 0x801EF41C indexes the side pointer at 0x800B499C by form, then selects a halfword by hint. Null pointers and zero slots supply no graphics binding."
        }
    }
}
pub(crate) fn associate(
    resources: &mut [Resource],
    records: &mut [Record],
    forms: Option<Forms>,
) -> Result<()> {
    let mut forms = forms.ok_or_else(|| invalid("missing battle logic"))?;
    let mut parties = Vec::new();
    let mut slots = BTreeSet::new();
    let mut prefixes = BTreeMap::new();
    let mut banks = BTreeMap::new();
    let find = |path: &str, entry: Option<usize>| {
        resources
            .iter()
            .find(|r| r.source == path && r.entry == entry)
            .map(|s| s.id.clone())
            .ok_or_else(|| invalid("missing loader"))
    };
    let exe = find(crate::sources::RELEASE, None)?;
    let game = find("BIN/ETC/GAME.EMI", Some(0))?;
    let restore = find("BIN/BMAGIC/MAGIC131.EMI", Some(3))?;
    for r in resources.iter() {
        if r.kind == "battle-bank-prefix" {
            let t = r
                .transfer
                .as_ref()
                .ok_or_else(|| invalid("missing prefix"))?;
            if t.admitted_with_flag_20
                || destination(r)? != (BASE..BASE + 16384)
                || prefixes.insert(t.slot, r.id.clone()).is_some()
            {
                return Err(invalid("prefix range"));
            }
        }
        let Some(req) = &r.battle_request else {
            continue;
        };
        check_range(r, req, &destination(r)?)?;
        if !slots.insert(req.slot) || r.transfer.as_ref().unwrap().admitted_with_flag_20 {
            return Err(invalid("duplicate slot or premature transfer"));
        }
        forms.check(req)?;
        if req.roots.len() == 3 {
            parties.push((r.id.clone(), req.clone()))
        }
    }
    if !forms.0.is_empty()
        || slots.iter().copied().ne(475..=595)
        || parties.len() != 46
        || prefixes.len() != 44
    {
        return Err(invalid("incomplete party and replacement tables"));
    }
    for r in resources {
        let Some(req) = &r.battle_request else {
            continue;
        };
        if let Some(id) = prefixes.remove(&req.slot) {
            if !r.dependencies.iter().any(|d| {
                d.kind == "entry-order" && d.target.as_ref() == Some(&id) && d.status == "verified"
            }) || r.entry != Some(7)
            {
                return Err(invalid("prefix does not precede the bank"));
            }
        } else if req.roots.len() == 3 && !matches!(req.slot, 487 | 506) {
            return Err(invalid("missing entry-three clear"));
        }
        let rule = request_rule(req);
        let mut installed = false;
        for (id, base) in &parties {
            if let Some(desc) = overlap(req, base)? {
                installed |= base.roots.iter().any(|v| v.start == req.roots[0].start);
                r.dependencies
                    .push(Dependency::verified("root-overlap", id, &desc));
            }
        }
        if req.roots.len() == 1 && !installed {
            return Err(invalid("no matching party header"));
        }
        for edge in &mut r.dependencies {
            match edge.kind.as_str() {
                "encounter-load" if edge.target.as_ref() == Some(&game) => {
                    edge.reason
                        .push_str(" Flag 0x10 at 0x80146325 bypasses this request.");
                }
                "battle-loader" if edge.status == "conditional" && edge.target.is_some() => {
                    edge.reason = format!(
                        "Slot {} at LBA {}. {rule} Flag 0x20 skips the bank. A pending transfer does not install a new root.",
                        req.slot, req.lba
                    );
                }
                "root-installation" => {
                    edge.target = Some(game.clone());
                    edge.reason="The 12-byte table at 0x8003B800 survives a standalone transfer. Only an exact root start can supply this bank. A write into the middle invalidates the previous binding until restoration.".into();
                }
                "texture-page" => {
                    edge.target = Some(exe.clone());
                    edge.reason="0x8014DC08 takes image, program and mirror from a bounded triple at the installed root. Mask 2 of byte zero keeps the queued image unchanged. Otherwise 0x8014E6D0 writes the selected image in queue order. GAME 0x801C1334 uses page 5 and V=80*party slot.".into();
                }
                "battle-state" => {
                    edge.target = Some(restore.clone());
                    edge.reason="MAGIC131 waits at 0x801EF3D8 and 0x801EF49C. For each installed actor apply facing +4, then +24 for status 0x2080, +48 for 0x0800 and +28 for a nonzero 0x801DB524 result. A missing row cannot supply the pose. 0x8014D8D4 preserves the current pose on an equal selector.".into();
                }
                _ => continue,
            }
            edge.status = "verified".into();
        }
        r.dependencies.push(Dependency::verified("palette",&exe,"SLUS 0x80166C48 copies exactly 32 words to both 0x80035600 + 64*slot and its +0x4000 mirror and sets the dirty flag. The form byte 0x801463B9, cloned palettes and later writes can change the staged colors. Neighboring slots retain their own writers."));
        r.evidence_status = "consumer-qualified".into();
        r.evidence.push("GAME 0x801C1254 scans three identifiers and installs +0x4C from the matching header word. SLUS 0x8014D810 reinstalls a streamed entity. The caller must supply a matching identifier.".into());
        banks.insert(r.id.clone(), r.id.clone());
    }
    if !prefixes.is_empty() {
        return Err(invalid("unpaired clears"));
    }
    crate::party::bind_selections(records, &banks)?;
    for r in records {
        if let Some(Binding::BattleSelection { palette_slots, .. }) = r.binding.as_deref()
            && (!banks.contains_key(&r.parent)
                || r.dependencies
                    .iter()
                    .filter(|e| e.kind == "palette" && e.status == "verified" && e.target.is_some())
                    .count()
                    != palette_slots.len())
        {
            return Err(invalid("missing palette alternative"));
        }
    }
    Ok(())
}
