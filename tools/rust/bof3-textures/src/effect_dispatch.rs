use std::collections::BTreeMap;

use crate::{
    Error, Result,
    catalog::{Dependency, Resource},
    record::{Binding, Record},
};

const BASE: u32 = 0x80096800;
const COMMANDS: usize = (0x800b6510 - BASE) as usize;
pub(crate) const ROWS: usize = (0x800b65f8 - BASE) as usize;
const GROUPS: usize = (0x800b6ab0 - BASE) as usize;
const END: usize = (0x800b6bf0 - BASE) as usize;
const OVERLAY: u32 = 0x801eec00;

fn invalid() -> Error {
    Error::Invalid(
        "effect selector, handler or installed archive disagrees with the US tables".into(),
    )
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Key {
    Command(u8),
    Grouped(u16),
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Request {
    pub selector: u8,
    pub slot: Option<u16>,
    pub handler: u32,
}

impl Request {
    pub fn ready(self, flags: u16, work: &[u8]) -> bool {
        flags & 0x800 != 0
            && work.get(6) == Some(&2)
            && work.get(5) == Some(&self.selector)
            && work.first().is_some_and(|v| v & 1 != 0)
    }
}

pub struct Table<'a> {
    commands: &'a [u8],
    grouped: [&'a [u8]; 4],
    rows: &'a [u8],
}

impl<'a> Table<'a> {
    pub fn decode(bytes: &'a [u8]) -> Result<Self> {
        let bytes = bytes.get(..END).ok_or_else(invalid)?;
        let mut grouped = [&bytes[0..0]; 4];
        let mut end = END;
        for (i, pointer) in bytes[GROUPS..GROUPS + 16]
            .as_chunks::<4>()
            .0
            .iter()
            .enumerate()
            .rev()
        {
            let start = u32::from_le_bytes(*pointer)
                .checked_sub(BASE)
                .ok_or_else(invalid)? as usize;
            if start != [0x202c0, 0x20324, 0x20380, 0x203c8][i] || start >= end {
                return Err(invalid());
            }
            grouped[i] = &bytes[start..end];
            end = start;
        }
        let commands = &bytes[COMMANDS..ROWS];
        if commands
            .iter()
            .chain(grouped.iter().flat_map(|v| v.iter()))
            .any(|&v| v >= 151)
        {
            return Err(invalid());
        }
        Ok(Self {
            commands,
            grouped,
            rows: &bytes[ROWS..GROUPS],
        })
    }

    pub fn lookup(&self, key: Key) -> Result<Request> {
        let &i = match key {
            Key::Command(v) => self.commands.get(usize::from(v)),
            Key::Grouped(v) => self
                .grouped
                .get(usize::from(v >> 8))
                .and_then(|bytes| bytes.get(usize::from(v & 255))),
        }
        .ok_or_else(invalid)?;
        self.request(i)
    }

    pub fn request(&self, selector: u8) -> Result<Request> {
        let row = self
            .rows
            .as_chunks::<8>()
            .0
            .get(usize::from(selector))
            .ok_or_else(invalid)?;
        let slot = u16::from_le_bytes([row[0], row[1]]);
        let handler = u32::from_le_bytes(row[4..].try_into().unwrap());
        if row[2..4] != [0, 0] || handler & 3 != 0 {
            return Err(invalid());
        }
        match slot {
            293..=433 if (OVERLAY..0x80200000).contains(&handler) => (),
            0xffff if matches!(handler, 0x800ae014 | 0x800a83f8 | 0x800c19a8 | 0x800c19c4) => (),
            _ => return Err(invalid()),
        }
        Ok(Request {
            selector,
            slot: (slot != 0xffff).then_some(slot),
            handler,
        })
    }

    pub(crate) fn inputs(&self, selector: u8) -> (Vec<u8>, Vec<u16>) {
        let indices = |bytes: &[u8]| {
            bytes
                .iter()
                .enumerate()
                .filter_map(|(i, &v)| (v == selector).then_some(i as u8))
                .collect::<Vec<_>>()
        };
        let grouped = self
            .grouped
            .iter()
            .enumerate()
            .flat_map(|(g, group)| {
                indices(group)
                    .into_iter()
                    .map(move |v| (g as u16) << 8 | u16::from(v))
            })
            .collect();
        (indices(self.commands), grouped)
    }
}

pub(crate) fn check_boss(r: &Resource, bytes: &[u8]) -> Result<()> {
    if r.load_argument != Some(0x800c1800) {
        return Ok(());
    }
    let (dispatcher, states): (usize, &[u32]) = match r.source.as_str() {
        "BIN/BOSS/BOSS050.EMI" => (0x1a8, &[0x1a08, 0x1a84, 0x1aec]),
        "BIN/BOSS/BOSS054.EMI" => (
            0x1c4,
            &[
                0x1a54, 0x1ab4, 0x1b40, 0x1ba8, 0x1c18, 0x1ba8, 0x1c18, 0x1ba8, 0x1c18, 0x1cfc,
            ],
        ),
        _ => return Ok(()),
    };
    let code = crate::dispatch::Code::new(0x800c1800, bytes)?;
    code.word(0x800c1800 + dispatcher as u32)?;
    for (i, &target) in states.iter().enumerate() {
        if code.word(0x800c1804 + 4 * i as u32)? != 0x800c0000 + target {
            return Err(invalid());
        }
        code.word(0x800c0000 + target)?;
    }
    Ok(())
}

pub(crate) fn associate(resources: &mut [Resource], records: &mut [Record]) -> Result<()> {
    let mut loaded = BTreeMap::new();
    let mut bosses = BTreeMap::new();
    for (i, r) in resources.iter().enumerate() {
        if r.kind == "effect-overlay" {
            let t = r.transfer.as_ref().ok_or_else(invalid)?;
            if t.admitted_with_flag_20
                || crate::effects::request(&r.source) != Some(t.slot)
                || loaded.insert(t.slot, i).is_some()
            {
                return Err(invalid());
            }
        }
        if r.kind == "boss-overlay" {
            bosses.insert(r.source.clone(), i);
        }
    }
    for r in records {
        let Some(Binding::Effect {
            slot,
            handler,
            commands,
            grouped,
            disposition,
            ..
        }) = r.binding.as_deref_mut()
        else {
            continue;
        };
        let (target, reason) = if let Some(slot) = *slot {
            let i = *loaded.get(&slot).ok_or_else(invalid)?;
            let entry = &resources[i];
            let offset = handler.checked_sub(OVERLAY).ok_or_else(invalid)?;
            if entry.load_argument != Some(OVERLAY)
                || u64::from(offset) + 4 > entry.size
                || entry.source != *disposition
                || !r
                    .dependencies
                    .iter()
                    .any(|d| d.kind == "effect-handler" && d.target.as_ref() == Some(&entry.id))
            {
                return Err(invalid());
            }
            let why = if commands.is_empty() && grouped.is_empty() {
                "Stored action only. Neither command map selects it. Its pointer lies inside the slot's image."
            } else {
                "The same byte selects the request and the queued handler. Completion at 0x801D39C4 or 0x801D3C24 precedes activation. A skipped request does not install this code."
            };
            (entry.id.clone(), why)
        } else {
            let (owner, role, reason) = match *handler {
                0x800ae014 => (
                    None,
                    "timer-only",
                    "No request. The local handler counts down 60 updates before completion and release.",
                ),
                0x800a83f8 => (
                    None,
                    "party-state",
                    "No request. 0x800A8450 sets the selected party member's action state. 0x800A84FC waits for the counter to clear.",
                ),
                0x800c19a8 => (
                    Some("BIN/BOSS/BOSS050.EMI"),
                    "boss-050",
                    "Requires BOSS050 at 0x800C1800. Three states select program 2 for the current owner, tick until complete and release.",
                ),
                0x800c19c4 => (
                    Some("BIN/BOSS/BOSS054.EMI"),
                    "boss-054",
                    "Requires BOSS054 at 0x800C1800. Ten states select program 2, wait, queue three actions and release.",
                ),
                _ => return Err(invalid()),
            };
            *disposition = role.into();
            let id = if let Some(owner) = owner {
                let entry = &mut resources[*bosses.get(owner).ok_or_else(invalid)?];
                entry.uses.push(r.id.clone());
                entry.id.clone()
            } else {
                r.parent.clone()
            };
            (id, reason)
        };
        let kind = if slot.is_some() {
            "effect-handler"
        } else {
            "resident-effect"
        };
        r.dependencies.retain(|d| d.kind != kind);
        r.dependencies
            .push(Dependency::verified(kind, &target, reason));
        r.evidence.push("0x800AE20C/0x800AE2EC and 0x800AE144/0x800AE298 use the command byte or high-byte table and low-byte index. 0x801E590C claims one of 48 slots or returns 255. Mode 2 dispatch at 0x800ADFBC requires bit 0x800 set by 0x801E1A60 or 0x801E4E5C. A clear bit skips the call.".into());
        r.pack = "fixed-gameplay-dispatch-verified".into();
    }
    Ok(())
}
