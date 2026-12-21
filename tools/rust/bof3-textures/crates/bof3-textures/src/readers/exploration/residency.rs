use std::collections::BTreeMap;

use serde::{Deserialize, Serialize};

use crate::{
    Error, Result,
    catalog::record::Record,
    catalog::{Dependency, Resource},
    readers::exploration::loader::Destination,
};

pub const AREA: u32 = 0x800d_3800;
pub const BATTLE: u32 = 0x800f_0800;
pub const EFFECT: u32 = 0x800c_3800;
pub const STREAM: u32 = 0x8003_b800;
pub const DEFINITIONS: u32 = 0x800e_3804;

#[derive(Clone, Copy, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct Callback {
    pub install: u32,
    pub base: u32,
    pub call: u32,
    pub reset: u32,
}

pub(crate) fn callbacks(address: u32, payload: &[u8]) -> Result<Vec<Callback>> {
    if !matches!(address, 0x801d_0c00 | 0x8009_6800 | 0x801e_ec00) {
        return Ok(Vec::new());
    }
    let code = payload.as_chunks::<4>().0;
    let word = |i: usize| u32::from_le_bytes(code[i]);
    let pc = |i: usize| address + 4 * i as u32;
    let mut sites = Vec::new();
    let mut start = None;
    let bad = || {
        Error::Invalid(format!(
            "unpaired resident switch in overlay at {address:#x}"
        ))
    };
    for i in 11..code.len() {
        if word(i - 1) != 0x3c01_8014 || !matches!(word(i), 0xac22_59f0 | 0xac24_59f0) {
            continue;
        }
        if let Some((install, base)) = start.take() {
            if word(i - 3) != 0x3c02_800d || word(i - 2) != 0x3442_3800 || word(i) != 0xac22_59f0 {
                return Err(bad());
            }
            let mut calls = (install + 1..i).filter(|&j| word(j) == 0x0040_f809);
            let call = calls.next().ok_or_else(bad)?;
            if calls.next().is_some() {
                return Err(bad());
            }
            sites.push(Callback {
                install: pc(install),
                base,
                call: pc(call),
                reset: pc(i),
            });
            continue;
        }
        let selected = match (word(i), word(i - 5), word(i - 2), word(i - 6), word(i - 3)) {
            (0xac24_59f0, ..) if word(i - 11) == 0x3c04_800f && word(i - 10) == 0x3484_0800 => {
                BATTLE
            }
            (0xac22_59f0, 0x3c02_800f, 0x3442_0800, _, _) => BATTLE,
            (0xac22_59f0, 0x3c02_800c, 0x3442_3800, _, _)
            | (0xac22_59f0, _, _, 0x3c02_800c, 0x3442_3800) => EFFECT,
            (0xac22_59f0, _, _, 0x3c02_8003, 0x3442_b800) => STREAM,
            _ => return Err(bad()),
        };
        start = Some((i, selected));
    }
    if start.is_some() {
        return Err(bad());
    }
    Ok(sites)
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Load {
    Completed,
    AudioOnly,
    Bypassed,
    Interrupted,
}

impl Load {
    pub(crate) fn writes(self, resource: &Resource) -> bool {
        match self {
            Self::Completed | Self::Interrupted => true,
            Self::AudioOnly => resource
                .transfer
                .as_ref()
                .is_some_and(|t| t.admitted_with_flag_20),
            Self::Bypassed => false,
        }
    }
}

fn address_range(r: &Resource) -> Option<std::ops::Range<u32>> {
    match r.transfer.as_ref()?.destination {
        Destination::Ram { address, bytes } | Destination::Expanded { address, bytes, .. } => {
            Some(address..address.checked_add(bytes)?)
        }
        _ => None,
    }
}

pub struct Ram<'a> {
    writes: Vec<(std::ops::Range<u32>, Option<&'a Resource>)>,
    pointer: u32,
}

impl Default for Ram<'_> {
    fn default() -> Self {
        Self {
            writes: Vec::new(),
            pointer: AREA,
        }
    }
}

impl<'a> Ram<'a> {
    pub fn load(&mut self, entries: &'a [Resource], mode: Load) {
        for r in entries {
            if mode.writes(r)
                && let Some(span) = address_range(r)
            {
                if r.emi_type == Some(1) {
                    self.writes.push((0x8003_27a0..0x8003_27a4, None));
                    self.writes.push((0x8003_27a8..0x8003_27e0, None));
                }
                self.writes
                    .push((span, (mode != Load::Interrupted).then_some(r)));
            }
        }
    }

    pub fn owner(&self, range: std::ops::Range<u32>) -> Option<&'a Resource> {
        if range.is_empty() {
            return None;
        }
        let (last, source) = self
            .writes
            .iter()
            .rev()
            .find(|(s, _)| s.start < range.end && range.start < s.end)?;
        if last.start > range.start || last.end < range.end {
            return None;
        }
        *source
    }

    pub fn enter(&mut self, callback: Callback) -> Result<()> {
        let valid = self
            .owner(
                callback.install
                    ..callback
                        .reset
                        .checked_add(4)
                        .ok_or_else(|| Error::Invalid("invalid callback bounds".into()))?,
            )
            .is_some_and(|code| code.callbacks.contains(&callback));
        if !valid {
            return Err(Error::Invalid("resident callback is not installed".into()));
        }
        self.pointer = callback.base;
        Ok(())
    }

    pub fn leave(&mut self) {
        self.pointer = AREA;
    }

    pub fn resident(&self) -> Option<&'a Resource> {
        let bank = self.owner(self.pointer..self.pointer + 4)?;
        let span = address_range(bank)?;
        if self.pointer != span.start || bank.resident_animation.is_none() {
            return None;
        }
        self.owner(span)
    }
}
fn bound(r: &Resource) -> Result<std::ops::Range<u32>> {
    address_range(r).ok_or_else(|| Error::Invalid(format!("{} lacks a RAM transfer", r.id)))
}

fn prove_base(
    r: &Resource,
    archive: &[Resource],
    ram: &Ram<'_>,
    kaizar: bool,
) -> Result<&'static str> {
    let range = bound(r)?;
    let bad = || Error::Invalid(format!("{} has no qualified resident selection", r.id));
    if !ram.owner(range.clone()).is_some_and(|s| s.id == r.id)
        || r.transfer.as_ref().is_none_or(|t| t.admitted_with_flag_20)
    {
        return Err(bad());
    }
    if r.sprite_definitions.is_some()
        && range.start == DEFINITIONS - 4
        && ram
            .owner(DEFINITIONS..range.end)
            .is_some_and(|s| s.id == r.id)
    {
        return Ok(
            "SLUS 0x801459F4 points four bytes into the last installed AREA definition table. A bypass leaves the table in place.",
        );
    }
    if r.sprite_bank.is_some() && range.start == STREAM {
        return Ok(
            "The field root uses the last completed 0x8003B800 stream. A bypass retains it. An overlapping load invalidates it.",
        );
    }
    if range.start == AREA && ram.resident().is_some_and(|s| s.id == r.id) {
        return Ok(
            "AREA is the initial base and the value written on callback return. A skipped switch leaves the current pointer untouched.",
        );
    }
    if range.start == STREAM && kaizar && r.source.starts_with("BIN/BMAGIC/KAIZAR_") {
        return Ok(
            "MAGIC131 selects the last KAIZAR transfer at 0x8003B800 until reset to AREA. A later party stream invalidates the bank.",
        );
    }
    if matches!(range.start, BATTLE | EFFECT)
        && archive
            .iter()
            .any(|overlay| overlay.callbacks.iter().any(|cb| cb.base == range.start))
    {
        return Ok(
            "The overlay callback selects the installed bank until its reset store. A skipped callback retains the current pointer.",
        );
    }
    if range.start == EFFECT
        && matches!(
            r.source.as_str(),
            "BIN/BMAGIC/MAGIC006.EMI"
                | "BIN/BMAGIC/MAGIC121.EMI"
                | "BIN/BMAGIC/MAGIC122.EMI"
                | "BIN/BMAGIC/MAGIC123.EMI"
        )
        && archive
            .iter()
            .any(|code| code.kind == "effect-overlay" && code.callbacks.is_empty())
    {
        return Ok(
            "Installed at 0x800C3800 without a local switch. The pointer stays unchanged. A read requires a separate effect switch before replacement.",
        );
    }
    Err(bad())
}

pub(crate) fn associate(resources: &mut [Resource], records: &mut [Record]) -> Result<()> {
    let kaizar = resources.iter().any(|r| {
        r.source == "BIN/BMAGIC/MAGIC131.EMI" && r.callbacks.iter().any(|c| c.base == STREAM)
    });
    let mut banks = BTreeMap::new();
    let mut bindings = Vec::new();
    let mut start = 0;
    for archive in resources.chunk_by(|a, b| a.source == b.source) {
        let mut ram = Ram::default();
        ram.load(archive, Load::Completed);
        let mut restricted = Ram::default();
        restricted.load(archive, Load::AudioOnly);
        for (i, r) in archive.iter().enumerate() {
            for &cb in &r.callbacks {
                ram.enter(cb)?;
                ram.leave();
            }
            if r.resident_animation.is_some()
                || r.sprite_definitions.is_some()
                || r.sprite_bank.is_some()
                    && r.dependencies.iter().any(|d| d.kind == "resident-base")
            {
                let reason = prove_base(r, archive, &ram, kaizar)?;
                let span = bound(r)?;
                if restricted.owner(span.clone()).is_some() {
                    return Err(Error::Invalid(format!(
                        "restricted graphics transfer {}",
                        r.id
                    )));
                }
                if r.resident_animation.is_some() {
                    banks.insert(r.id.clone(), (span.start, r.size));
                }
                let target = if r.sprite_definitions.is_some() {
                    archive
                        .iter()
                        .find(|s| s.resident_animation.is_some() && s.load_argument == Some(AREA))
                        .ok_or_else(|| Error::Invalid("missing AREA program bank".into()))?
                        .id
                        .clone()
                } else {
                    format!(
                        "{}:{}#file",
                        crate::targets::sources::RELEASE,
                        crate::targets::sources::RELEASE
                    )
                };
                bindings.push((start + i, target, reason));
            }
        }
        start += archive.len();
    }
    for (index, target, reason) in bindings {
        let r = &mut resources[index];
        r.evidence.extend([
            "SLUS_004.22@0x8014EBE4:initial-program-base".into(),
            "SLUS_004.22@0x8014D85C:resident-or-stream-branch".into(),
        ]);
        if let Some(edge) = r
            .dependencies
            .iter_mut()
            .find(|d| d.kind == "reverse-animation")
        {
            edge.target = Some(target.clone());
            edge.status = "verified".into();
        }
        let dependency = Dependency {
            kind: "resident-base".into(),
            target: Some(target),
            status: "verified".into(),
            reason: reason.into(),
        };
        if let Some(edge) = r
            .dependencies
            .iter_mut()
            .find(|d| d.kind == "resident-base")
        {
            *edge = dependency;
        } else {
            r.dependencies.push(dependency);
        }
    }
    for record in records {
        let Some((base, size)) = banks.get(&record.parent) else {
            continue;
        };
        if record.offset as u64 + record.size as u64 > *size {
            return Err(Error::Invalid(format!(
                "{} crosses its resident bank",
                record.id
            )));
        }
        for edge in record
            .dependencies
            .iter_mut()
            .filter(|d| d.kind == "resident-base")
        {
            edge.target = Some(record.parent.clone());
            edge.status = "verified".into();
            edge.reason = format!("+24 bit 0 clear, last bank at {base:#x}.");
        }
    }
    Ok(())
}

pub(crate) fn link_sources(existing: &mut Vec<Dependency>, links: &[Dependency]) -> Result<()> {
    for old in existing.iter().filter(|d| {
        d.status != "verified"
            && matches!(
                d.kind.as_str(),
                "consumer-selection" | "palette" | "texture-source"
            )
    }) {
        if !links.iter().any(|d| {
            (d.kind == old.kind || old.kind == "palette" && d.kind == "palette-base")
                && (old.target.is_none() || old.target == d.target)
        }) {
            return Err(Error::Invalid(format!(
                "missing resident {} branch {:?}",
                old.kind, old.target
            )));
        }
    }
    existing.retain(|d| {
        d.status == "verified"
            || !matches!(
                d.kind.as_str(),
                "consumer-selection" | "palette" | "texture-source"
            )
    });
    existing.extend_from_slice(links);
    existing.sort_by(|a, b| (&a.kind, &a.target, &a.reason).cmp(&(&b.kind, &b.target, &b.reason)));
    existing.dedup();
    Ok(())
}

#[derive(Default)]
pub(crate) struct Routes {
    members: BTreeMap<String, Vec<Dependency>>,
}

impl Routes {
    pub(crate) fn register(
        &mut self,
        group: &Record,
        offsets: &[usize],
        sources: &[Dependency],
        mut route: impl FnMut(u8) -> Result<Vec<Dependency>>,
    ) -> Result<()> {
        self.members.insert(group.id.clone(), sources.to_vec());
        for (j, offset) in offsets.iter().enumerate() {
            let id = format!(
                "{}/entry-payload/animation-program@{offset:08x}",
                group.parent
            );
            if !group.dependencies.iter().any(|d| {
                d.kind == "animation" && d.target.as_ref() == Some(&id) && d.status == "verified"
            }) {
                return Err(Error::Invalid(format!("missing resident program {id}")));
            }
            let selector =
                u8::try_from(j).map_err(|_| Error::Invalid("resident selector overflow".into()))?;
            self.members.entry(id).or_default().extend(route(selector)?);
        }
        Ok(())
    }

    pub(crate) fn apply<T>(
        mut self,
        banks: &BTreeMap<String, T>,
        records: &mut [Record],
    ) -> Result<()> {
        for r in records
            .iter()
            .filter(|r| r.kind == "animation-program" && banks.contains_key(&r.parent))
        {
            let Some(links) = self.members.get(&r.id).cloned() else {
                return Err(Error::Invalid(format!("orphan program {}", r.id)));
            };
            for edge in r.dependencies.iter().filter(|d| d.kind == "cell") {
                let id = edge
                    .target
                    .as_ref()
                    .filter(|_| edge.status == "verified")
                    .ok_or_else(|| Error::Invalid(format!("missing cell on {}", r.id)))?;
                self.members
                    .entry(id.clone())
                    .or_default()
                    .extend_from_slice(&links);
            }
        }
        for r in records.iter_mut().filter(|r| banks.contains_key(&r.parent)) {
            let Some(links) = self.members.remove(&r.id) else {
                if r.size == 1
                    && r.dependencies
                        .iter()
                        .any(|d| d.kind == "metadata-lookup" && d.status == "verified")
                {
                    continue;
                }
                return Err(Error::Invalid(format!("orphan resident record {}", r.id)));
            };
            link_sources(&mut r.dependencies, &links)?;
        }
        if let Some((id, _)) = self.members.first_key_value() {
            return Err(Error::Invalid(format!("missing resident record {id}")));
        }
        Ok(())
    }
}
