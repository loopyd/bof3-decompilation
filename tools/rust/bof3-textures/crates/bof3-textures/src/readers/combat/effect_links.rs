use std::collections::{BTreeMap, BTreeSet};

use crate::{
    Error, Result,
    catalog::record::{Binding, PrimitiveSource, Record},
    catalog::{Dependency, Resource},
    readers::combat::{
        effect_packet::{self, Indexed},
        effects::{self, spell},
        scene::tag,
    },
    readers::exploration::{residency::Load, vram::Pages},
};

fn invalid(name: &str) -> Error {
    Error::Invalid(format!("missing effect input for {name}"))
}

type Links = Vec<Dependency>;

fn add(links: &mut Links, kind: &str, id: &str, reason: &str) {
    let edge = Dependency::verified(kind, id, reason);
    if !links.contains(&edge) {
        links.push(edge)
    }
}

struct Archive {
    code: Option<usize>,
    pages: Pages,
    views: BTreeMap<String, &'static str>,
    indices: Vec<usize>,
}

impl Archive {
    fn new() -> Result<Self> {
        Ok(Self {
            code: None,
            pages: Pages::new(&[])?,
            views: BTreeMap::new(),
            indices: Vec::new(),
        })
    }
    fn install(&mut self, r: &Resource, i: usize) -> Result<()> {
        let kind = if r.upload.is_some() {
            "texture-source"
        } else if r.palette_upload.is_some() {
            "palette"
        } else if effects::is_bank(r) {
            "animation"
        } else {
            if r.kind == "effect-overlay" && self.code.replace(i).is_some() {
                return Err(invalid(&r.id));
            }
            return Ok(());
        };
        if r.transfer.as_ref().is_none_or(|t| t.admitted_with_flag_20)
            || self.views.insert(r.id.clone(), kind).is_some()
        {
            return Err(invalid(&r.id));
        }
        self.indices.push(i);
        self.pages.install(i, r, Load::Completed)
    }
    fn pair(&self, request: Indexed) -> Result<(usize, usize)> {
        let mut pages = self.pages.clone();
        let sheet = pages
            .rectangle(request.origin, request.extent)
            .ok_or_else(|| invalid("sampled words"))?;
        let count = 1 << request.bits;
        pages.stage(request.clut, count)?;
        let colors = pages
            .active(request.clut, count)
            .ok_or_else(|| invalid("staged colors"))?;
        Ok((sheet, colors))
    }
}

fn stored(
    resources: &[Resource],
    local: &Archive,
    r: &Record,
    n: u8,
    site: u32,
    source: &PrimitiveSource,
) -> Result<Links> {
    let mut links = Links::new();
    let active = if n == 223 {
        &[Some(0), Some(16)][..]
    } else {
        &[None][..]
    };
    for &x in active {
        let sample = effect_packet::indexed(n, site, source, x)?;
        let (texture, colors) = local.pair(sample).map_err(|_| invalid(&r.id))?;
        let rule = format!(
            "Completed loads in entry order. The UVs use words within {:?} + {:?} after the last write.",
            sample.origin, sample.extent
        );
        add(&mut links, "texture-source", &resources[texture].id, &rule);
        let reason = format!(
            "Stage {}-bit CLUT {:#06x} with the MAGIC{n:03} copy loop before the dirty upload.",
            sample.bits, sample.clut
        );
        add(&mut links, "palette", &resources[colors].id, &reason);
        if n == 223 {
            add(
                &mut links,
                "active-clut",
                &resources[colors].id,
                "0x801EF5BC selects X=0 for command 223. Command 224 takes the immediate at 0x801EF5C8. 0x801EFA84 reads +0xB and 0x801EFA94..0x801EFB28 select V=8+32*(tick&3).",
            );
        }
        let why = match n {
            53 | 110 | 220..=222 | 226 | 227 => {
                "U=0..32, V=128..160. The later 64-word strip replaces this part of the first upload."
            }
            66 if site == 0x801ef25c => {
                "V=224-16*((frame+strip)&7) through V+16 stays below the replacement in screen order."
            }
            66 => "U,V=0..32 use the later four chunks at (832,256).",
            67 => "V=252-3*(phase&63) through V+3 cannot touch the badge upload on rows 0..31.",
            114 => {
                "Both strips start at V>=64 (64+phase%188 and 64+12*(strip&15)). The prefix occupies rows 0..63."
            }
            _ => continue,
        };
        add(&mut links, "page-writer", &resources[texture].id, why);
        for &i in &local.indices {
            if i != texture && resources[i].upload.is_some() {
                add(
                    &mut links,
                    "texture-source",
                    &resources[i].id,
                    "Co-loaded page alternative excluded by the UV range or superseded by the later strip. See page-writer.",
                );
            }
        }
    }
    Ok(links)
}

fn permanent(resources: &[Resource], n: u8, site: u32, source: &PrimitiveSource) -> Result<Links> {
    let mut pages = Pages::new(&[])?;
    let mut links = vec![];
    let slots = |slot| {
        resources
            .iter()
            .enumerate()
            .filter(move |(_, r)| r.transfer.as_ref().is_some_and(|t| t.slot == slot))
    };
    for (i, r) in slots(609) {
        pages.install(i, r, Load::Completed)?;
    }
    let selectors = if n == 3 && site == 0x801f0474 {
        &[Some(32), Some(16), Some(96), Some(80)][..]
    } else {
        &[None][..]
    };
    for &x in selectors {
        let q = effect_packet::indexed(n, site, source, x)?;
        let sheet = pages
            .rectangle(q.origin, q.extent)
            .ok_or_else(|| invalid("resident page"))?;
        add(
            &mut links,
            "texture-source",
            &resources[sheet].id,
            "Earlier FIRST upload. The upper and lower 4-bit pages are distinct. Select the last completed writer at the packet coordinates.",
        );
        let clut = if n == 87 {
            let previous = pages
                .palette(q.clut, 16)
                .ok_or_else(|| invalid("initial row 506"))?;
            add(
                &mut links,
                "palette",
                &resources[previous].id,
                "Initial row 506. The handler supersedes these sixteen staged words.",
            );
            0x7800
        } else {
            q.clut
        };
        let bank = pages
            .palette(clut, 16)
            .ok_or_else(|| invalid("resident palette"))?;
        let why = match (n, site) {
            (87, _) => {
                "0x801EEFBC..0x801EF01C copies row 480 to 506, sets STP on words 1..15 and copies word zero unchanged."
            }
            (3, 0x801f0474) => {
                "0x801EEED0 masks the random result with 3. 0x801F04C8 takes X from 0x801F0AD4 on row 480."
            }
            _ => "Read the first sixteen staged words of row 480.",
        };
        add(&mut links, "palette", &resources[bank].id, why);
        if q.origin[1] == 256 {
            let mut restored = pages.clone();
            for (i, r) in slots(4) {
                restored.install(i, r, Load::Completed)?;
            }
            let later = restored
                .rectangle(q.origin, q.extent)
                .filter(|&id| id != sheet)
                .ok_or_else(|| invalid("battle return page"))?;
            add(
                &mut links,
                "texture-source",
                &resources[later].id,
                "BATL_RET entry 6 replaces the lower page on a completed return. A bypass retains its predecessor.",
            );
        }
    }
    Ok(links)
}

fn surfaces(records: &[Record]) -> Result<BTreeMap<u8, BTreeSet<String>>> {
    let mut areas = BTreeMap::<u8, BTreeSet<String>>::new();
    for r in records {
        if let Some(Binding::Surface { placement, .. }) = r.binding.as_deref()
            && let Some(f) = &placement.feature
            && matches!(f.kind, 0 | 0x22 | 0x27)
        {
            if r.dependencies.iter().any(|d| d.status != "verified") {
                return Err(invalid(&r.id));
            }
            areas.entry(f.kind).or_default().insert(r.parent.clone());
        }
    }
    Ok(areas)
}

fn badges(archives: &BTreeMap<u16, Archive>, resources: &[Resource], index: u8) -> Result<Links> {
    let mut links = vec![];
    for arc in archives.values() {
        let Some(i) = arc.code else { continue };
        let code = &resources[i];
        let n = spell(&code.source).ok_or_else(|| invalid(&code.id))?;
        if !effect_packet::badge_inputs(n).contains(&index) {
            continue;
        }
        let (image, palette) = arc.pair(Indexed {
            origin: [896, 256],
            extent: [44, 32],
            bits: 4,
            clut: 0x7e81,
        })?;
        let reason = match n {
            8 => {
                "Only command 7. 0x801F0230 otherwise returns 255 and 0x801F0040 skips the request."
            }
            13 => "0x801EEEE4 requests index 4 only after the status check succeeds.",
            38 | 67 | 83 => {
                "0x800AEEC8 allocates mode 1, handler 0x48. The supplied index survives success and becomes 8 on failure."
            }
            40 => "0x801EEE38 and 0x801EEE60 choose 3 or 8.",
            43 => "0x801EF210 and 0x801EF244 choose 0 or 8.",
            62 => "0x801EF1F0..0x801EF260 allocates indices 0 through 3 with staggered delays.",
            82 => "0x801EF3A0 selects 0..3 by command. 0x801EF2B8 uses 8 on failure.",
            88 => {
                "0x801EF34C selects 0..3 by command. 0x801EF244 adds four and 0x801EF290 supplies 8 on failure."
            }
            225 => {
                "0x801EF020 and 0x801EF150 use mode 1, handler 2. Each eligible position selects 4..6 or 8 on failure."
            }
            _ => return Err(invalid(&code.id)),
        };
        add(&mut links, "consumer-selection", &code.id, reason);
        add(
            &mut links,
            "texture-source",
            &resources[image].id,
            "0x800AE9C4 reads page 30 within the upper 32 rows after the transfer.",
        );
        add(
            &mut links,
            "palette",
            &resources[palette].id,
            "0x800AEAD4 and 0x800AEC60 select the second 16-word subpalette on row 506.",
        );
    }
    if links.is_empty() {
        return Err(invalid("badge table"));
    }
    Ok(links)
}

fn add_actor(n: u8, links: &mut Links, common: &str) -> bool {
    let why = match n {
        8 | 18 | 19 => {
            "0x801F1504, 0x801F160C, 0x801F1984 and 0x801F1A8C change the selected actor pose. Only the entry selected by the command runs."
        }
        17 => {
            "0x801EED74 copies the actor. 0x801EEEE4..0x801EEF1C adjust palette and flags. 0x801EF61C and 0x801EF69C advance the inherited program."
        }
        46 | 47 => {
            "0x801EF254 switches to the owner. 0x801EF278 selects program 2 and 0x801EF2B8 queues the owner."
        }
        54 => {
            "0x801EEEB8 skips absent positions. 0x801EEEFC requests facing+16 and the work slot copies that actor. 0x801EF3AC..0x801EF53C advance its program."
        }
        56 => {
            "0x801F03A8 and 0x801F03C4 request facing+16 for both actors. The restored poses reuse those actors' banks."
        }
        64 => {
            "0x801EF0EC allocates copies of the current party actor. 0x801F0CD0 selects before the replacement."
        }
        65 => {
            "0x801EED68 copies the actor, 0x801EF330 and 0x801EF39C tick its program. 0x801EF188 selects a message."
        }
        67 | 137 => {
            "0x801EEE68 or 0x801EEE18 reads the caster minus three with stride 0x118. Its clone uses the AREA sprite, program 3 and the shared forward loop."
        }
        81 | 116 => {
            "0x801EEE40 or 0x801EECF8 selects program 1 on the parent at +0x74. The stop consumer advances the same parent."
        }
        131 | 151 => {
            "Apply the form transfer, resident root and status rules of battle_load before selecting a pose."
        }
        _ => return false,
    };
    add(links, "actor-program", common, why);
    true
}

fn special(n: u8, links: &mut Links, exe: &str, game: &str) {
    match n {
        10 | 117 => add(
            links,
            "effect-disposition",
            game,
            "MAGIC010 at 0x801EECB4 and both MAGIC117 entries at 0x801EECC4 and 0x801EF0A0 start a palette effect on the current entity. GAME 0x8019651C saves its selector and 0x80196718 releases it. No new picture is requested.",
        ),
        216 => add(
            links,
            "effect-disposition",
            exe,
            "0x801EEE2C tests the item. 0x801EEE44 or 0x801EEF0C supplies text to 0x801DE8C0. 0x801EF060 displays the label through 0x801501E4. No local texture constructor.",
        ),
        _ => (),
    }
}

fn link_data(
    r: &mut Resource,
    arc: &Archive,
    handler: &str,
    consumers: &BTreeMap<String, BTreeSet<String>>,
) -> Result<()> {
    let mut links = vec![];
    let is_texture = r.upload.is_some();
    let kind = if is_texture {
        "texture-page"
    } else {
        "consumer-selection"
    };
    for (id, &role) in &arc.views {
        if id != &r.id {
            add(
                &mut links,
                role,
                id,
                "Same completed request. Use the linked draw or program for actual sampling. Flag 0x20 admits neither graphics entry.",
            );
        }
    }
    let reason = if let Some(draws) = consumers.get(&r.id) {
        for id in draws {
            add(
                &mut links,
                kind,
                id,
                "Follow the selected packet, program or status table. Apply later writes before sampling.",
            );
        }
        r.uses.extend(draws.iter().cloned());
        "The handler and linked records select these words or identify a superseding write."
    } else {
        "The archive contains this input. No packet, status table or resident animation selects it in this handler."
    };
    add(&mut links, kind, handler, reason);
    if is_texture && !links.iter().any(|d| d.kind == "palette") {
        return Err(invalid(&r.id));
    }
    Dependency::resolve(&mut r.dependencies, links, &r.id)?;
    r.evidence_status = "consumer-qualified".into();
    Ok(())
}

fn casting_poses(resources: &[Resource], records: &[Record]) -> Result<Links> {
    let mut poses = BTreeSet::new();
    for r in resources {
        if let Some(req) = &r.battle_request {
            for root in 0..req.roots.len() {
                if req.casting_base(root) == Some(56) {
                    for selector in 56..64 {
                        poses.insert((&r.id, root, selector));
                    }
                }
            }
        }
    }
    let mut links = Links::new();
    for r in records {
        if let Some(Binding::BattleSelection {
            root,
            selector,
            palette_slots,
            ..
        }) = r.binding.as_deref()
            && poses.remove(&(&r.parent, *root, *selector))
        {
            if palette_slots != &[0, 1] {
                return Err(invalid(&r.id));
            }
            links.push(Dependency::verified("animation",&r.id,
                "Active Rei root and facing before replacement. 0x801EFAF0 and 0x801EFCB0 request 56+facing. 0x801EFE28 and 0x801EFFD4 request 60+facing. 0x801F0CD0 keeps matching selectors, then advances to the first stop or jump before queueing."
            ));
        }
    }
    if !poses.is_empty() || links.len() != 16 * 8 {
        return Err(invalid("MAGIC064 casting poses"));
    }
    Ok(links)
}

pub(crate) fn associate(resources: &mut [Resource], records: &mut [Record]) -> Result<()> {
    let find = |path: &str, entry: Option<usize>| {
        resources
            .iter()
            .find(|r| r.source == path && r.entry == entry)
            .map(|r| r.id.clone())
            .ok_or_else(|| invalid(path))
    };
    let exe = find(crate::targets::sources::RELEASE, None)?;
    let game = find("BIN/ETC/GAME.EMI", Some(0))?;
    let common = find("BIN/BATTLE/BATTLE.EMI", Some(3))?;
    let areas = surfaces(records)?;
    let mut casting = Some(casting_poses(resources, records)?);
    let mut archives = BTreeMap::<u16, Archive>::new();
    for (i, r) in resources.iter().enumerate() {
        if let Some(slot) = effects::request(&r.source) {
            if r.transfer.as_ref().is_none_or(|t| t.slot != slot) {
                return Err(invalid(&r.id));
            }
            archives
                .entry(slot)
                .or_insert(Archive::new()?)
                .install(r, i)?;
        }
    }
    let mut handlers = BTreeMap::<String, Links>::new();
    let mut consumers = BTreeMap::<String, BTreeSet<String>>::new();
    let mut groups = 0;
    let mut badge_links = BTreeMap::<u8, Links>::new();
    for r in records {
        match r.binding.as_deref() {
            Some(Binding::EffectPrimitive {
                site,
                constructor,
                opcode,
                source,
            }) if spell(&r.source).is_some() => {
                let n = spell(&r.source).unwrap();
                let slot = effects::request(&r.source).ok_or_else(|| invalid(&r.id))?;
                let local = archives.get(&slot).ok_or_else(|| invalid(&r.id))?;
                if effects::opcode(*constructor) != Some(*opcode)
                    || *site as usize != 0x801eec00 + r.offset
                    || local.code.is_none_or(|i| resources[i].id != r.parent)
                {
                    return Err(invalid(&r.id));
                }
                let group = handlers.entry(r.parent.clone()).or_default();
                add(
                    group,
                    "effect-disposition",
                    &r.id,
                    "Packet emitted if the selected callback reaches this constructor.",
                );
                let mut links = match source {
                    PrimitiveSource::Untextured => vec![],
                    PrimitiveSource::Resident { .. } => permanent(resources, n, *site, source)?,
                    PrimitiveSource::SpellPage { .. } => {
                        stored(resources, local, r, n, *site, source)?
                    }
                    PrimitiveSource::AreaSurface => {
                        let kind = effect_packet::feature_kind(*site)?;
                        let owners = areas.get(&kind).ok_or_else(|| invalid(&r.id))?;
                        let why = format!(
                            "Only visible, enabled feature {kind:#04x} in the current area. MAGIC102 remaps 0, 0x21, 0x22, 0x27 to 0x28..0x2B at 0x801EF090 and restores them at 0x801EFDFC. 0x80155D18 dispatches via 0x8017F668. 0x80155560 reads the same surface word, UVs, page and CLUT."
                        );
                        owners
                            .iter()
                            .map(|id| Dependency::verified("area-surface", id, &why))
                            .collect()
                    }
                    PrimitiveSource::GeneratedPage {
                        position: [832, 256],
                        bits: 16,
                    } if (n, *site) == (64, 0x801f0f5c) => {
                        let mut links = casting.take().ok_or_else(|| invalid(&r.id))?;
                        add(
                            &mut links,
                            "generated-texture",
                            &r.parent,
                            "0x801EF970 clears 192x256 at (832,256). 0x801EF97C..0x801EFFEC place the visible clones at (32,64), (32,144), (128,64), (128,144). 0x801EF904 supplies mask entries 1..31. 0x801F13A4 selects four 80x72 SPRTs in order 1,0,3,2. The first pair fades out while the second fades in.",
                        );
                        add(
                            &mut links,
                            "offscreen-writer",
                            &exe,
                            "0x8014C64C checks +0x24 bit 3. The scissor covers the cleared region and the offset adds (832,16+240*(buffer^1)) before the draw offset. 0x8014CDF4 restores the ordinary viewport. 0x8014E5A0 appends packets in the selected bucket. Culled or rejected packets leave the previous word.",
                        );
                        add(
                            &mut links,
                            "active-clut",
                            &game,
                            "0x801EFB08 and 0x801EFE40 copy Rei palettes 0 and 1 to selectors 123 and 124. 0x80196B9C sets STP on words 1..31. Actor status bit 0x80 via BATTLE 0x801DDAB4 requests (-6,-10,0) in an allocated selector. GAME 0x8019625C clamps and preserves STP. The silhouettes share selector 125.",
                        );
                        links
                    }
                    PrimitiveSource::FramebufferCopy {
                        destination: [832, 256],
                        bits: 16,
                    } if (n, *site) == (109, 0x801ef498) => vec![
                        Dependency::verified(
                            "framebuffer",
                            &r.parent,
                            "0x801EEC80 bypasses target 0x80 for a party caster and target 0x40 for other casters. 0x801EEDC8 seeds a 4x4 copy at the old center. The next center at 0x801EF9D8 uses direction XOR 2 unless target bit 6 is set. 0x801EF25C copies 2r square from (x-r,y-r+240*buffer), r=4..84 by twos, holds for 65 more draws and contracts to 4.",
                        ),
                        Dependency::verified(
                            "copy-order",
                            &exe,
                            "0x8017ABDC builds GP0(80h). 0x8014E5A0 and 0x8017A8C8 append to bucket 3 before its draw mode and 128 black and textured pairs. Page 0x11D uses the last 16-bit writer, including earlier words outside the latest square. Only the copy mutates the scratch rectangle. Use current VRAM at each accepted copy, including rows outside the visible buffer.",
                        ),
                    ],
                    _ => return Err(invalid(&r.id)),
                };
                add(
                    &mut links,
                    "packet-constructor",
                    &exe,
                    &format!(
                        "SLUS {constructor:#010x} sets GPU opcode {opcode:#04x}. Preserve this instruction and edit the linked inputs."
                    ),
                );
                Dependency::resolve(&mut r.dependencies, links, &r.id)?;
                r.pack = if *source == PrimitiveSource::Untextured {
                    "fixed-untextured-constructor-verified"
                } else {
                    "linked-packet-inputs-verified"
                }
                .into();
                r.evidence_status = "consumer-qualified".into();
            }
            Some(Binding::EffectBadge { index, .. }) => {
                if let std::collections::btree_map::Entry::Vacant(entry) = badge_links.entry(*index)
                {
                    entry.insert(badges(&archives, resources, *index)?);
                }
                r.dependencies.extend_from_slice(&badge_links[index]);
                r.evidence_status = "consumer-qualified".into();
                groups += 1;
            }
            Some(Binding::BattleResident { group: 0, .. } | Binding::EffectResident { .. }) => {
                for d in &r.dependencies {
                    if let Some(target) = d.target.as_ref()
                        && target.contains("/BMAGIC/")
                        && d.kind == "consumer-selection"
                    {
                        add(
                            handlers.entry(target.clone()).or_default(),
                            "animation",
                            &r.id,
                            "Resident consumer. Resolve the base, selector, last uploaded words and staged palette on the group.",
                        );
                    }
                }
            }
            _ => continue,
        }
        for d in &r.dependencies {
            if matches!(d.kind.as_str(), "texture-source" | "palette")
                && let Some(id) = &d.target
            {
                consumers
                    .entry(id.clone())
                    .or_default()
                    .insert(r.id.clone());
            }
        }
    }
    if groups != 42 * 9 || archives.len() != 144 || casting.is_some() {
        return Err(invalid("effect directory"));
    }
    let form = archives
        .values()
        .filter_map(|a| a.code)
        .map(|i| &resources[i])
        .find(|r| spell(&r.source) == Some(131))
        .ok_or_else(|| invalid("MAGIC131"))?
        .id
        .clone();
    for (slot, arc) in archives {
        let handler = if let Some(i) = arc.code {
            let code = &mut resources[i];
            let n = spell(&code.source).ok_or_else(|| invalid(&code.id))?;
            let mut links = handlers.remove(&code.id).unwrap_or_default();
            let actor = add_actor(n, &mut links, &common);
            special(n, &mut links, &exe, &game);
            let first = links.first().ok_or_else(|| invalid(&code.id))?.clone();
            if !links.iter().any(|d| d.kind == "effect-disposition") {
                add(
                    &mut links,
                    "effect-disposition",
                    first.target.as_ref().unwrap(),
                    &first.reason,
                );
            }
            if actor || links.iter().any(|d| d.kind == "animation") {
                tag(&mut code.categories, "textured-effect");
            }
            if n == 216 {
                tag(&mut code.categories, "interface");
            }
            if matches!(n, 10 | 117) {
                tag(&mut code.categories, "procedural-effect");
            }
            for (id, &role) in &arc.views {
                add(
                    &mut links,
                    role,
                    id,
                    "Same request. Calls are conditional on the active handler, substate and work slot. A skipped or interrupted load establishes no new draw binding.",
                );
            }
            Dependency::resolve(&mut code.dependencies, links, &code.id)?;
            if code.graphics.is_empty() {
                code.pack = "linked-effect-inputs-verified".into();
            }
            code.decode = "effect-handler-verified".into();
            code.evidence_status = "consumer-qualified".into();
            code.evidence.push("0x801E5B9C selects the work handler by +5 from 0x801D0D1C. 0x800ADFBC calls the installed overlay only in the ready state. The work allocator can return 255.".into());
            code.id.clone()
        } else if slot <= 292 {
            form.clone()
        } else {
            return Err(invalid("missing effect code"));
        };
        for &i in &arc.indices {
            let data = &mut resources[i];
            if data.upload.is_some() || data.palette_upload.is_some() {
                link_data(data, &arc, &handler, &consumers)?;
                data.uses.sort();
                data.uses.dedup();
            }
        }
    }
    if !handlers.is_empty() {
        return Err(invalid("orphaned effect handler"));
    }
    Ok(())
}
