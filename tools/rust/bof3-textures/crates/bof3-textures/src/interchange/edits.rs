use crate::{Error, Result};
use std::collections::{BTreeMap, BTreeSet};

pub(crate) struct ByteEdits<'a> {
    original: &'a [u8],
    changes: BTreeMap<usize, (u8, BTreeSet<String>)>,
    conflicts: BTreeSet<usize>,
}

impl<'a> ByteEdits<'a> {
    pub(crate) fn new(original: &'a [u8]) -> Self {
        Self {
            original,
            changes: BTreeMap::new(),
            conflicts: BTreeSet::new(),
        }
    }

    pub(crate) fn add(&mut self, member: &str, replacement: Vec<u8>) -> Result<()> {
        self.add_units(member, replacement, 1)
    }

    pub(crate) fn add_units(
        &mut self,
        member: &str,
        replacement: Vec<u8>,
        unit: usize,
    ) -> Result<()> {
        if replacement.len() != self.original.len() {
            return Err(Error::Invalid(format!(
                "{member}: edit changes original allocation"
            )));
        }
        for (index, (old, new)) in self
            .original
            .chunks(unit)
            .zip(replacement.chunks(unit))
            .enumerate()
        {
            if old == new {
                continue;
            }
            for (byte, &value) in new.iter().enumerate() {
                let offset = index * unit + byte;
                let (other, owners) = self
                    .changes
                    .entry(offset)
                    .or_insert_with(|| (value, BTreeSet::new()));
                owners.insert(member.into());
                if *other != value {
                    self.conflicts.insert(offset);
                }
            }
        }
        Ok(())
    }

    pub(crate) fn finish(self) -> Result<Vec<u8>> {
        if !self.conflicts.is_empty() {
            let mut groups: BTreeMap<Vec<&str>, usize> = BTreeMap::new();
            for offset in &self.conflicts {
                let owners = self.changes[offset].1.iter().map(String::as_str).collect();
                groups.entry(owners).or_insert(*offset);
            }
            return Err(Error::Conflict(
                groups
                    .into_iter()
                    .map(|(owners, offset)| {
                        format!(
                            "[{}] disagree at source byte 0x{offset:x}",
                            owners.join(", ")
                        )
                    })
                    .collect::<Vec<_>>()
                    .join("; "),
            ));
        }
        let mut output = self.original.to_vec();
        for (offset, (byte, _)) in self.changes {
            output[offset] = byte;
        }
        Ok(output)
    }
}
