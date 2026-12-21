use crate::{
    Error, Result,
    catalog::{Dependency, Resource},
    record::{Binding, Record},
    sprite_bank,
    stream_family::{self, PartyRecord, SELECTORS},
};
use serde::{Deserialize, Serialize};
use std::collections::{BTreeMap, BTreeSet};

const OVERLAY: u32 = 0x801ce400;
const BANK: u32 = 0x8003b800;
const GAME: &str = "BIN/ETC/GAME.EMI";
const RESET: [u8; 16] = [
    0x14, 0x80, 2, 0x3c, 0x50, 0x62, 0x42, 0x8c, 8, 0, 0xe0, 3, 0x2b, 1, 0x40, 0xa0,
];

fn invalid(reason: &str) -> Error {
    Error::Invalid(format!("field party: {reason}"))
}

fn word(bytes: &[u8], at: usize) -> Result<u32> {
    Ok(u32::from_le_bytes(
        crate::area::bytes(bytes, at, 4)?.try_into().unwrap(),
    ))
}

#[derive(Clone, Debug, PartialEq, Eq, Serialize, Deserialize)]
#[serde(deny_unknown_fields)]
pub struct Handlers {
    pub dispatcher: u32,
    pub states: Vec<u32>,
}

impl Handlers {
    pub fn select(&self, state: u8) -> Result<Option<u32>> {
        if self.states.is_empty() {
            return Ok(None);
        }
        self.states
            .get(usize::from(state))
            .copied()
            .map(Some)
            .ok_or_else(|| invalid("state exceeds the callback table"))
    }
}

#[derive(Clone, Debug, PartialEq, Eq, Serialize, Deserialize)]
#[serde(deny_unknown_fields)]
pub struct Controller {
    pub hint: u8,
    pub dispatchers: [u32; 2],
    pub roles: Vec<[Handlers; 2]>,
    pub fixed_calls: Vec<usize>,
}

fn local(pc: u32) -> Result<usize> {
    let i = pc
        .checked_sub(OVERLAY)
        .ok_or_else(|| invalid("controller pointer before overlay"))?;
    if !i.is_multiple_of(4) {
        return Err(invalid("unaligned callback"));
    }
    Ok(i as usize)
}

fn table(bytes: &[u8], offset: usize, load: u32) -> Result<usize> {
    let row = crate::area::bytes(bytes, offset, 68)?;
    if word(row, 0)? != 0x3c021f80
        || word(row, 4)? != 0x8c420044
        || word(row, 16)? != load
        || word(row, 24)? != 0x00021080
        || word(row, 28)? != 0x3c01801d
        || word(row, 32)? != 0x00220821
        || word(row, 36)? >> 16 != 0x8c22
        || word(row, 44)? != 0x0040f809
    {
        return Err(invalid("unexpected controller dispatcher"));
    }
    local(0x801d0000u32.wrapping_add_signed(i32::from(word(row, 36)? as i16)))
}

fn handlers(
    bytes: &[u8],
    dispatcher: u32,
    start: &mut usize,
    n: usize,
    limit: usize,
) -> Result<Handlers> {
    let at = local(dispatcher)?;
    if at >= limit {
        return Err(invalid("callback outside resident code"));
    }
    if n == 0 {
        if crate::area::bytes(bytes, at, 16)? != RESET {
            return Err(invalid("invalid controller release"));
        }
        return Ok(Handlers {
            dispatcher,
            states: Vec::new(),
        });
    }
    if table(bytes, at, 0x90420002)? != *start {
        return Err(invalid("controller state table offset"));
    }
    let mut states = Vec::with_capacity(n);
    for _ in 0..n {
        let target = word(bytes, *start)?;
        if target != 0x801b2d54 && local(target)? >= limit {
            return Err(invalid("state outside resident code"));
        }
        *start += 4;
        states.push(target);
    }
    Ok(Handlers { dispatcher, states })
}

fn controller(source: &[u8], hint: u8) -> Result<Controller> {
    let ids = SELECTORS[usize::from(hint)];
    let lengths = ids.map(|id| match id {
        0 | 5 | 7 => [3, 3],
        1 | 2 | 8 => [3, 2],
        3 | 6 => [3, 10],
        4 => [3, 0],
        _ => [0, 0],
    });
    let tail = source
        .len()
        .checked_sub(24)
        .ok_or_else(|| invalid("missing controller tail"))?;
    let n = lengths.as_flattened().iter().sum::<usize>();
    let mut start = tail
        .checked_sub(n * 4)
        .ok_or_else(|| invalid("invalid role pointers"))?;
    let dispatch = start
        .checked_sub(136)
        .ok_or_else(|| invalid("missing controller code"))?;
    if word(source, 0)? != 33 + u32::from(hint)
        || table(source, dispatch, 0x9442002c)? != tail
        || table(source, dispatch + 68, 0x9442002c)? != tail + 12
    {
        return Err(invalid("controller and hint disagree"));
    }
    let mut roles = Vec::new();
    for (j, [first, second]) in lengths.into_iter().enumerate() {
        roles.push([
            handlers(
                source,
                word(source, tail + 4 * j)?,
                &mut start,
                first,
                dispatch,
            )?,
            handlers(
                source,
                word(source, tail + 12 + 4 * j)?,
                &mut start,
                second,
                dispatch,
            )?,
        ]);
    }
    let pc = OVERLAY + dispatch as u32;
    let mut fixed_calls = Vec::new();
    for k in (4..dispatch).step_by(4) {
        if word(source, k)? == 0x0c053635 && matches!(word(source, k - 4)?, 0x24040040 | 0x24040041)
        {
            fixed_calls.push(k - 4);
        }
    }
    Ok(Controller {
        hint,
        dispatchers: [pc, pc + 68],
        roles,
        fixed_calls,
    })
}

#[derive(Clone, Debug, PartialEq, Eq, Serialize, Deserialize)]
#[serde(deny_unknown_fields)]
pub struct FixedCall {
    pub offset: usize,
    pub selector: u8,
}

impl Controller {
    pub(crate) fn calls(&self, source: &[u8]) -> Result<Vec<FixedCall>> {
        self.fixed_calls
            .iter()
            .map(|&offset| {
                let op = word(source, offset)?;
                if !matches!(op, 0x24040040 | 0x24040041) {
                    return Err(invalid("expected a fixed action at the original site"));
                }
                Ok(FixedCall {
                    offset,
                    selector: op as u8,
                })
            })
            .collect()
    }
    pub(crate) fn write(&self, bytes: &mut [u8], edits: &[FixedCall]) -> Result<()> {
        let calls = self.calls(bytes)?;
        if calls.len() != edits.len() {
            return Err(invalid("changed fixed call count"));
        }
        for (old, edit) in calls.iter().zip(edits) {
            if old.offset != edit.offset || !matches!(edit.selector, 64 | 65) {
                return Err(invalid("invalid fixed controller selector"));
            }
            bytes[old.offset] = edit.selector;
        }
        Ok(())
    }
}

pub(crate) type Dispatch = [[u32; 2]; 19];

pub(crate) fn read(
    resource: &mut Resource,
    source: &[u8],
    game: &mut Option<Dispatch>,
) -> Result<()> {
    if resource.source.starts_with("BIN/PLCHAR/PLP") && resource.load_argument == Some(OVERLAY) {
        let request = stream_family::request(&resource.source.replace("/PLP", "/PL"))
            .ok_or_else(|| invalid("unknown PLP variant"))?;
        resource.graphics.party_controller = Some(controller(source, request.index)?);
    }
    if resource.source == GAME && resource.entry == Some(0) {
        let mut table = [[0; 2]; 19];
        for (index, row) in table.iter_mut().enumerate() {
            for (cell, base) in row.iter_mut().zip([0x801cd1d8usize, 0x801cd164]) {
                *cell = word(source, base - 0x80195800 + index * 4)?;
                local(*cell)?;
            }
        }
        *game = Some(table);
    }
    if matches!(
        (resource.source.as_str(), resource.entry),
        ("BIN/ETC/START.EMI", Some(8)) | ("BIN/ETC/STATUS.EMI", Some(0))
    ) {
        for (i, name) in stream_family::DEFAULT_NAMES.iter().enumerate() {
            let record = crate::area::bytes(source, 0x801eb514usize - 0x801d0c00 + 0xa4 * i, 0xa4)?;
            if record[..5].split(|&v| v == 0).next() != Some(name.as_bytes())
                || stream_family::PARTY_RECORDS.get(record[5] as usize) != Some(&(i as u8))
            {
                return Err(invalid("saved identity and default table disagree"));
            }
        }
    }
    Ok(())
}

#[derive(Clone, Copy, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct Action {
    pub identifier: u8,
    pub command: u8,
    pub sprite_id: u16,
    pub program: u8,
    pub mirror: bool,
}

pub(crate) fn actions(lists: &[usize], source: &[u8]) -> Result<Vec<Action>> {
    let mut actions = Vec::new();
    for (i, span) in lists.windows(2).enumerate() {
        let width = span[1]
            .checked_sub(span[0])
            .ok_or_else(|| invalid("reversed action list"))?;
        if !width.is_multiple_of(4) || width > 512 || i >= 11 {
            return Err(invalid("invalid action list extent"));
        }
        let rows = crate::area::bytes(source, span[0], width)?;
        for (j, row) in rows.as_chunks::<4>().0.iter().enumerate() {
            if row[3] > 1 {
                return Err(invalid("invalid action mirror"));
            }
            actions.push(Action {
                identifier: i as u8,
                command: 0x80 | j as u8,
                sprite_id: u16::from_le_bytes([row[0], row[1]]),
                program: row[2],
                mirror: row[3] != 0,
            });
        }
    }
    Ok(actions)
}

pub(crate) fn write_actions(
    lists: &[usize],
    original: &[u8],
    edits: &[Action],
    output: &mut [u8],
) -> Result<()> {
    let old = actions(lists, original)?;
    if old.len() != edits.len() {
        return Err(invalid("changed action count"));
    }
    for (a, b) in old.iter().zip(edits) {
        if a == b {
            continue;
        }
        if a.identifier != b.identifier
            || a.command != b.command
            || a.sprite_id == 0
            || a.sprite_id != b.sprite_id
            || !old.iter().any(|p| {
                p.identifier == a.identifier && p.sprite_id == a.sprite_id && p.program == b.program
            })
        {
            return Err(invalid(
                "preserve action identity and select a program defined for this sprite",
            ));
        }
        let at = lists[a.identifier as usize] + 4 * usize::from(a.command & 127);
        output[at + 2] = b.program;
        output[at + 3] = u8::from(b.mirror);
    }
    Ok(())
}
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Installation {
    pub party: PartyRecord,
    pub root_address: u32,
    pub entity: u32,
    pub record_source: u32,
    pub record_destination: u32,
    pub palette_source: usize,
    pub palette_destinations: [u32; 2],
    pub image_origin: [usize; 2],
    pub clut: u16,
}

#[derive(Clone, Debug, PartialEq, Eq)]
pub enum Lookup {
    Selected(Installation),
    Unmatched { ordinal: u8, unchecked_address: u32 },
}

pub fn install(source: &[u8], hint: u8, identifier: u8, slot: u8) -> Result<Lookup> {
    let ids = *SELECTORS
        .get(usize::from(hint & 127))
        .ok_or_else(|| invalid("invalid party hint"))?;
    let roots = sprite_bank::decode(source)?.roots;
    if roots.len() != 3 || slot >= 3 {
        return Err(invalid("expected three party slots"));
    }
    let Some(root) = ids.iter().position(|&key| key == identifier) else {
        return Ok(Lookup::Unmatched {
            ordinal: 3,
            unchecked_address: BANK.wrapping_add(word(source, 12)?),
        });
    };
    let party = stream_family::party_record(root, ids);
    let entity = 0x80145e90 + u32::from(slot) * 0x140;
    let palette = 0x80035600 + u32::from(slot) * 64;
    Ok(Lookup::Selected(Installation {
        entity,
        record_source: 0x80144968 + u32::from(party.record_index) * 0xa4,
        record_destination: entity + 0x74,
        party,
        root_address: BANK + roots[root].offset as u32,
        palette_source: roots[root]
            .palettes
            .first()
            .ok_or_else(|| invalid("missing initial palette"))?
            .offset,
        palette_destinations: [palette, palette + 0x4000],
        image_origin: [320, 80 * usize::from(slot)],
        clut: crate::composition::clut(1, 120 + slot, 2),
    }))
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Motion {
    Direction,
    Walking,
    Paired,
    Alternate,
    Half,
}
impl Motion {
    pub fn selector(self, direction: u8) -> Result<u8> {
        if direction > 7 {
            return Err(invalid("direction exceeds seven"));
        }
        let pair = (i16::from(direction) - 1) / 2;
        Ok(match self {
            Self::Direction => direction,
            Self::Walking => direction + 8,
            Self::Paired => 66 + pair as u8,
            Self::Alternate => 70 + pair as u8,
            Self::Half => 66 + (direction >> 1),
        })
    }
}

fn bind(edge: &mut Dependency, target: &str, reason: &str) {
    edge.target = Some(target.to_owned());
    edge.status = "verified".into();
    edge.reason = reason.into();
}

fn resolve_controller_links(
    resources: &mut [Resource],
    dispatch: Dispatch,
    game: &str,
) -> Result<BTreeMap<u8, String>> {
    let mut found = BTreeMap::new();
    for r in resources {
        let Some(c) = &r.graphics.party_controller else {
            continue;
        };
        if c.dispatchers != dispatch[usize::from(c.hint)]
            || r.transfer
                .as_ref()
                .is_none_or(|t| t.slot != 637 + u16::from(c.hint) || t.admitted_with_flag_20)
            || found.insert(c.hint, r.id.clone()).is_some()
        {
            return Err(invalid("inconsistent request, overlay or GAME callbacks"));
        }
        let edge = r
            .dependencies
            .iter_mut()
            .find(|e| e.kind == "party-bank" && e.target.is_some())
            .ok_or_else(|| invalid("controller has no bank"))?;
        edge.status = "verified".into();
        r.dependencies.push(Dependency{kind:"controller-dispatch".into(),target:Some(game.to_owned()),status:"verified".into(),
            reason:"The two GAME pointer lists match this hint's role tables. Family 3 keeps the hint. A skipped transfer keeps the previous controller.".into()});
        r.evidence_status = "consumer-qualified".into();
    }
    if found.len() != dispatch.len() {
        return Err(invalid("incomplete controller family"));
    }
    Ok(found)
}

fn qualify_action(
    record: &mut Record,
    slots: &BTreeMap<String, &'static str>,
    expected: &[[u8; 3]; 19],
) -> Result<()> {
    let Some(Binding::PartyAction {
        selector_id,
        party_slots,
        ..
    }) = record.binding.as_deref()
    else {
        return Ok(());
    };
    if party_slots.is_empty()
        || party_slots.iter().any(|&[i, j]| {
            expected.get(i as usize).and_then(|row| row.get(j as usize)) != Some(selector_id)
        })
    {
        return Err(invalid("party action identifier"));
    }
    let mut hits = 0;
    let mut programs = 0;
    for edge in &mut record.dependencies {
        let kind = match edge.kind.as_str() {
            "party-state" => {
                edge.status = "verified".into();
                continue;
            }
            "sprite-definition" => {
                hits += 1;
                "sprite-definition"
            }
            "animation" => {
                programs += 1;
                "animation-program"
            }
            _ => continue,
        };
        if edge.target.as_ref().and_then(|id| slots.get(id)).copied() != Some(kind) {
            return Err(invalid(
                "action has no matching resident definition or program",
            ));
        }
        edge.status = "verified".into();
    }
    if hits == 0 || hits != programs {
        return Err(invalid("unpaired party action links"));
    }
    record.dependencies.push(Dependency{kind:"lookup-miss".into(),target:Some(record.parent.clone()),status:"verified".into(),
        reason:"SLUS 0x8014DD3C also searches for ID zero. On a miss the existing group, page and palette survive. The request still supplies program and mirror.".into()});
    Ok(())
}

pub(crate) fn associate(
    resources: &mut [Resource],
    records: &mut [Record],
    dispatch: Option<Dispatch>,
) -> Result<()> {
    let game = resources
        .iter()
        .find(|r| r.source == GAME && r.entry == Some(0))
        .ok_or_else(|| invalid("missing GAME"))?
        .id
        .clone();
    let controllers = resolve_controller_links(
        resources,
        dispatch.ok_or_else(|| invalid("missing GAME dispatch"))?,
        &game,
    )?;
    let exe = resources
        .iter()
        .find(|r| !r.graphics.party_lists.is_empty())
        .ok_or_else(|| invalid("missing executable actions"))?
        .id
        .clone();
    let preview = resources
        .iter()
        .find(|r| r.source == "BIN/ETC/START.EMI" && r.entry == Some(8))
        .ok_or_else(|| invalid("missing naming preview"))?
        .id
        .clone();
    let mut banks = BTreeMap::new();
    for r in resources {
        let naming = crate::field::naming(r);
        let controller = if naming {
            &preview
        } else if let Some(req) = r
            .stream_request
            .as_ref()
            .filter(|q| q.family == 0 && q.party_records.is_some())
        {
            &controllers[&req.index]
        } else {
            continue;
        };
        if r.load_argument != Some(BANK)
            || !r
                .dependencies
                .iter()
                .any(|e| e.kind == "resident-base" && e.status == "verified")
        {
            return Err(invalid("bank is not installed at the field base"));
        }
        for edge in &mut r.dependencies {
            match edge.kind.as_str() {
                "selection" => bind(
                    edge,
                    controller,
                    if naming {
                        "Only root zero and selectors 8..15 reach the name preview."
                    } else {
                        "Read a three-byte row from the installed root. High-bit requests select the resident action list."
                    },
                ),
                "game-role" => bind(
                    edge,
                    if naming { &preview } else { &game },
                    if naming {
                        "The naming bank is replaced before party setup."
                    } else {
                        "The saved identifier selects this field-party root under the matching hint."
                    },
                ),
                "palette" => bind(
                    edge,
                    &exe,
                    "Root palette zero supplies the first 32 indices. Later mutable CLUT writes take precedence.",
                ),
                "texture-page" => bind(
                    edge,
                    &exe,
                    "SLUS 0x8014DC08 and 0x8014E6D0 queue page 5 at V=80*slot. If entity byte zero has mask 2, keep the previous page contents.",
                ),
                _ => {}
            }
        }
        r.evidence_status = "consumer-qualified".into();
        banks.insert(r.id.clone(), controller.clone());
    }
    if banks.len() != 20 {
        return Err(invalid("incomplete naming or field bank family"));
    }
    let slots = records
        .iter()
        .filter_map(|r| match r.kind.as_str() {
            "animation-program" => Some((r.id.clone(), "animation-program")),
            "sprite-definition" => Some((r.id.clone(), "sprite-definition")),
            _ => None,
        })
        .collect();
    for r in records.iter_mut() {
        qualify_action(r, &slots, &SELECTORS)?;
    }
    bind_selections(records, &banks)
}

pub(crate) fn bind_selections(
    records: &mut [Record],
    banks: &BTreeMap<String, String>,
) -> Result<()> {
    let mut selected = BTreeSet::new();
    for r in records.iter_mut() {
        let Some(controller) = banks.get(&r.parent) else {
            continue;
        };
        let selection = matches!(
            r.binding.as_deref(),
            Some(Binding::FieldSelection { .. } | Binding::BattleSelection { .. })
        );
        if selection && r.evidence_status == "conditional" {
            r.evidence_status = "consumer-qualified".into()
        }
        for edge in &mut r.dependencies {
            match edge.kind.as_str() {
                "selector-domain" if selection => {
                    edge.target = Some(controller.clone());
                    edge.status = "verified".into();
                }
                "palette" | "texture-source" if edge.target.is_some() => {
                    edge.status = "verified".into();
                    if !selection {
                        edge.reason="Selected by a bounded triple, subject to the parent's last image and palette writers.".into();
                    }
                }
                "image" | "animation" if selection => {
                    selected.insert(
                        edge.target
                            .clone()
                            .ok_or_else(|| invalid("missing animation selection"))?,
                    );
                }
                _ => {}
            }
        }
    }
    for r in records.iter_mut().filter(|r| banks.contains_key(&r.parent)) {
        if let Some(i) = r
            .dependencies
            .iter()
            .position(|e| e.kind == "palette" && e.target.is_none())
        {
            if selected.contains(&r.id)
                || r.dependencies
                    .iter()
                    .any(|e| e.target.as_ref().is_some_and(|id| selected.contains(id)))
            {
                return Err(invalid(
                    "missing palette on selected program, cell or image",
                ));
            }
            bind(
                &mut r.dependencies[i],
                &r.parent,
                "No stored selection triple references this image or program, directly or through its cell table. There is no selected draw CLUT.",
            );
        }
    }
    Ok(())
}
