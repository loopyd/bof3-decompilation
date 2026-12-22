use crate::models::{Section, invalid};
use crate::{Error, ErrorKind, Result, codecs, syntax::Document};
use std::collections::BTreeMap;

#[derive(Default)]
pub(crate) struct Plan {
    writes: BTreeMap<usize, Vec<u8>>,
}

impl Plan {
    pub(crate) fn write(
        &mut self,
        start: usize,
        capacity: usize,
        mut encoded: Vec<u8>,
    ) -> Result<()> {
        if encoded.len() > capacity {
            return Err(Error::capacity(
                encoded.len(),
                capacity,
                "encoded text exceeds its allocation",
            ));
        }
        encoded.resize(capacity, crate::models::STRING_TERMINATOR);
        if let Some(other) = self.writes.get(&start) {
            if *other == encoded {
                return Ok(());
            }
            return Err(Error::new(
                ErrorKind::Conflict,
                format!("conflicting edits at {start:#x}"),
            ));
        }
        self.writes.insert(start, encoded);
        Ok(())
    }

    pub(crate) fn banks(
        &mut self,
        base: usize,
        section: &Section,
        document: &Document,
    ) -> Result<()> {
        if document.banks.len() != section.banks.len() {
            return invalid(format!(
                "expected {} banks, found {}",
                section.banks.len(),
                document.banks.len()
            ));
        }
        for (bank, edits) in section.banks.iter().zip(&document.banks) {
            if bank.rows.len() != edits.len() {
                return invalid(format!(
                    "bank {}: expected {} entries, found {}",
                    bank.index,
                    bank.rows.len(),
                    edits.len()
                ));
            }
            let mut groups = BTreeMap::new();
            for (row, edit) in bank.rows.iter().zip(edits) {
                let Some(span) = row.span else {
                    if edit.text.is_some() {
                        return Err(Error::invalid(format!(
                            "bank {} entry {} has no allocated span in the original bank",
                            bank.index, row.number
                        ))
                        .at_rows(Some(bank.index), vec![row.number], None));
                    }
                    continue;
                };
                groups
                    .entry(span)
                    .or_insert_with(|| (row.encoded.as_slice(), Vec::new()))
                    .1
                    .push(edit);
            }
            for ((from, to), (original, edits)) in groups {
                let start = base + bank.start + from;
                let capacity = to - from;
                let rows: Vec<_> = edits.iter().map(|edit| edit.number).collect();
                let mut bytes = None;
                for edit in edits {
                    let Some(text) = edit.text.as_deref() else {
                        return Err(Error::invalid(
                            "allocated bank row requires its text field".into(),
                        )
                        .at_rows(Some(bank.index), rows, Some(start)));
                    };
                    let encoded = codecs::encode(text)?;
                    let needed = encoded.len();
                    if needed > capacity {
                        return Err(Error::capacity(needed,capacity,format!("bank {} entry {}: {needed} bytes needed, {capacity} available in its extent (the extent may also hold its option list)",bank.index,edit.number)).at_rows(Some(bank.index),rows,Some(start)));
                    }
                    if bytes.as_ref().is_some_and(|first| first != &encoded) {
                        return Err(Error::new(ErrorKind::Conflict,format!("bank {} entries {rows:?} share one extent but were edited differently",bank.index)).at_rows(Some(bank.index),rows,Some(start)));
                    }
                    bytes = Some(encoded);
                }
                let mut bytes = bytes.unwrap_or_default();
                if bytes != original && crate::command::ends_with_terminator(original) {
                    bytes.resize(capacity, crate::models::STRING_TERMINATOR);
                    if !crate::command::ends_with_terminator(&bytes) {
                        return Err(Error::capacity(capacity+1,capacity,format!(
                            "bank {} entries {rows:?} require a final terminator inside their {capacity}-byte extent",bank.index
                        )).at_rows(Some(bank.index),rows,Some(start)));
                    }
                }
                self.write(start, capacity, bytes)?;
            }
        }
        Ok(())
    }

    pub(crate) fn apply(self, original: &[u8]) -> Result<Vec<u8>> {
        let mut previous_end = 0;
        for (&start, bytes) in &self.writes {
            if start < previous_end {
                return Err(Error::new(
                    ErrorKind::Conflict,
                    format!("overlapping edits at {start:#x}"),
                ));
            }
            previous_end = start
                .checked_add(bytes.len())
                .filter(|end| *end <= original.len())
                .ok_or_else(|| {
                    Error::invalid(format!("write at {start:#x} escapes the original"))
                })?;
        }
        let mut output = original.to_vec();
        for (start, bytes) in self.writes {
            output[start..start + bytes.len()].copy_from_slice(&bytes);
        }
        Ok(output)
    }
}

pub(crate) fn rebuild(payload: &[u8], section: &Section, document: &Document) -> Result<Vec<u8>> {
    let mut plan = Plan::default();
    plan.banks(0, section, document)?;
    plan.apply(payload)
}
