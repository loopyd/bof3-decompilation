use crate::{Error, Result};
use serde::{Deserialize, Serialize};
use std::collections::{BTreeMap, BTreeSet};

#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct BranchTable {
    pub site: u32,
    pub offset: u32,
    pub targets: Vec<u32>,
}

#[derive(Clone, Debug, Default, Deserialize, Serialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct Calls {
    pub tables: Vec<BranchTable>,
    pub external: Vec<DirectCall>,
}

#[derive(Clone, Copy, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct DirectCall {
    pub site: u32,
    pub target: u32,
}

pub(crate) struct Code<'a> {
    bytes: &'a [u8],
    start: u32,
    end: u32,
    tables: BTreeMap<u32, u32>,
    boundaries: BTreeSet<u32>,
}

fn invalid(pc: u32) -> Error {
    Error::Invalid(format!("unqualified US dispatch at {pc:#010x}"))
}

fn table(prefix: &[u8]) -> Option<u32> {
    let at = |k| u32::from_le_bytes(prefix[k..k + 4].try_into().unwrap());
    if !matches!(at(16), 0x0040f809 | 0x00400008)
        || at(0) >> 16 != 0x3c01
        || at(4) != 0x00220821
        || at(8) >> 16 != 0x8c22
    {
        return None;
    }
    Some((at(0) << 16).wrapping_add_signed(at(8) as i16 as i32))
}

impl<'a> Code<'a> {
    pub fn new(start: u32, bytes: &'a [u8]) -> Result<Self> {
        let end = start
            .checked_add(u32::try_from(bytes.len() & !3).map_err(|_| invalid(start))?)
            .ok_or_else(|| invalid(start))?;
        let tables = bytes
            .windows(20)
            .step_by(4)
            .enumerate()
            .filter_map(|(i, prefix)| {
                table(prefix).map(|address| (start + 4 * i as u32 + 16, address))
            })
            .collect();
        Ok(Self {
            start,
            end,
            bytes,
            tables,
            boundaries: BTreeSet::new(),
        })
    }

    pub fn word(&self, pc: u32) -> Result<u32> {
        if pc < self.start || pc >= self.end || pc & 3 != 0 {
            return Err(invalid(pc));
        }
        let offset = (pc - self.start) as usize;
        Ok(u32::from_le_bytes(
            self.bytes[offset..offset + 4].try_into().unwrap(),
        ))
    }

    pub(crate) fn boundary(&mut self, address: u32) {
        self.boundaries.insert(address);
    }

    pub(crate) fn indirect(&mut self, pc: u32, table: u32) -> Result<()> {
        if self.word(pc)? != 0x0040f809 || self.tables.insert(pc, table).is_some() {
            return Err(invalid(pc));
        }
        self.word(self.word(table)?)?;
        Ok(())
    }

    pub(crate) fn switch(&self, pc: u32) -> Result<BranchTable> {
        let base = *self.tables.get(&pc).ok_or_else(|| invalid(pc))?;
        let mut targets = Vec::new();
        let mut p = base;
        while p == base || !(self.boundaries.contains(&p) || self.tables.values().any(|&a| a == p))
        {
            let Ok(t) = self.word(p) else {
                break;
            };
            if self.word(t).is_err() {
                break;
            }
            targets.push(t);
            p += 4;
        }
        if targets.is_empty() {
            return Err(invalid(pc));
        }
        Ok(BranchTable {
            site: pc,
            offset: base - self.start,
            targets,
        })
    }

    pub fn calls(&self, entry: u32) -> Result<Calls> {
        self.calls_in(entry, self.start..self.end)
    }

    pub fn calls_in(&self, entry: u32, local: std::ops::Range<u32>) -> Result<Calls> {
        let mut todo = vec![entry];
        let mut seen = BTreeSet::new();
        let mut calls = Calls::default();
        while let Some(mut pc) = todo.pop() {
            while seen.insert(pc) {
                let op = self.word(pc)?;
                let rs = (op >> 21) & 31;
                let rt = (op >> 16) & 31;
                let branch = match op >> 26 {
                    0 if matches!(op & 63, 8 | 9) => {
                        if rs == 31 {
                            break;
                        }
                        let table = self.switch(pc)?;
                        todo.extend(table.targets.iter().copied());
                        calls.tables.push(table);
                        if op & 63 == 8 {
                            break;
                        }
                        true
                    }
                    code @ (2 | 3) => {
                        let target = (pc & 0xf000_0000) | ((op & 0x03ff_ffff) << 2);
                        if local.contains(&target) && self.word(target).is_ok() {
                            todo.push(target);
                        } else {
                            calls.external.push(DirectCall { site: pc, target });
                        }
                        if code == 2 {
                            break;
                        }
                        true
                    }
                    code if matches!(code, 1 | 4..=7) || code == 18 && rs == 8 => {
                        let target = (pc + 4).wrapping_add_signed(4 * i32::from(op as i16));
                        todo.push(target);
                        if code == 4 && rs == rt {
                            break;
                        }
                        true
                    }
                    _ => false,
                };
                pc += if branch { 8 } else { 4 };
            }
        }
        calls.tables.sort_unstable_by_key(|x| x.site);
        calls.external.sort_unstable_by_key(|x| x.site);
        Ok(calls)
    }
}
