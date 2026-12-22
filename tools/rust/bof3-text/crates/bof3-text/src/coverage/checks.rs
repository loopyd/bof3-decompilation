use super::{DiscMembership, FileRecord};
use crate::{
    Error, ErrorKind, Result,
    analysis::{self, Row},
    catalog::{self, Layout, Selection, Source},
    interchange::{export, repack},
    models::invalid,
};
use serde::Serialize;
use serde_json::Value;
use std::collections::BTreeMap;

const REQUIRED: [Layout; 6] = [
    Layout::Dialogue,
    Layout::Battle,
    Layout::RecordNames,
    Layout::MonsterNames,
    Layout::Inline,
    Layout::ExecutableAscii,
];

#[derive(Default, Serialize)]
pub struct Verification {
    pub policy_current: bool,
    pub original_bytes: usize,
    pub resolved_bytes: usize,
    pub matched_emi_entries: usize,
    pub documents: BTreeMap<&'static str, Documents>,
    pub failures: Vec<String>,
}

#[derive(Default, Serialize)]
pub struct Documents {
    pub selected: usize,
    pub byte_exact: usize,
    pub edited: bool,
    pub overflow_rejected: bool,
}

impl Verification {
    pub(super) fn account(&mut self, file: &FileRecord) -> Result<()> {
        let mut offset = 0usize;
        for span in &file.ranges {
            if span.offset != offset || span.length == 0 || span.evidence.is_empty() {
                return invalid(format!(
                    "{}: invalid physical partition at {offset:#x}",
                    file.path
                ));
            }
            offset = offset
                .checked_add(span.length)
                .filter(|&end| end <= file.size)
                .ok_or_else(|| Error::invalid(format!("{}: span outside original", file.path)))?;
            match span.status {
                "known-text" | "known-nontext" => self.resolved_bytes += span.length,
                "unresolved" => {}
                _ => {
                    return invalid(format!(
                        "{}: invalid disposition {}",
                        file.path, span.status
                    ));
                }
            }
        }
        if offset != file.size {
            return invalid(format!("{}: partition ends at {offset:#x}", file.path));
        }
        Ok(())
    }

    pub(super) fn check(&mut self, source: Source<'_>, expected: usize) {
        let selections = match catalog::layouts(source) {
            Ok(selections) => selections,
            Err(error) => {
                self.failures.push(format!("{}: {error}", source.name()));
                return;
            }
        };
        if selections.len() != expected {
            self.failures.push(format!(
                "{}: {expected} classified layouts but {} editable documents",
                source.name(),
                selections.len()
            ));
        }
        for selected in selections {
            let class = selected.layout().class();
            let results = self.documents.entry(class).or_default();
            results.selected += 1;
            if let Err(error) = results.verify(&selected) {
                self.failures.push(format!(
                    "{} entry {:?} {class}: {error}",
                    source.name(),
                    selected.entry()
                ));
            }
        }
    }

    pub(super) fn blockers(
        &self,
        disc_membership: &DiscMembership,
        unresolved_ranges: usize,
    ) -> Vec<&'static str> {
        let mut blockers = Vec::new();
        if !disc_membership.unqualified_additional_files.is_empty() {
            blockers.push("additional files do not match qualified disc or archive exports");
        }
        if !disc_membership.original_files_match {
            blockers.push("original US disc files are missing or changed");
        }
        if !self.policy_current {
            blockers.push("payload policy differs from the qualified inventory");
        }
        if self.matched_emi_entries != disc_membership.expected_emi_entries {
            blockers.push("one or more EMI descriptors are missing or unverified");
        }
        if unresolved_ranges != 0 || self.resolved_bytes != self.original_bytes {
            blockers.push("original source intervals remain unresolved");
        }
        if !self.complete() {
            blockers.push(
                "required text layout, encoding, reference or write checks are missing or failed",
            );
        }
        blockers
    }

    fn complete(&self) -> bool {
        self.failures.is_empty()
            && REQUIRED.iter().all(|layout| {
                self.documents.get(layout.class()).is_some_and(|status| {
                    status.selected > 0
                        && status.byte_exact == status.selected
                        && status.edited
                        && status.overflow_rejected
                })
            })
    }
}

impl Documents {
    fn verify(&mut self, selected: &Selection<'_>) -> Result<()> {
        let source = selected.source();
        let document = export(selected)?;
        if repack(source, &document)? != source.bytes() {
            return invalid("unchanged document did not reproduce the original");
        }
        self.byte_exact += 1;
        if self.edited {
            return Ok(());
        }
        let analysis = analysis::analyze(selected)?;
        let Some(row) = analysis.rows.iter().find(|row| {
            row.file_offset.is_some()
                && row.text.starts_with(|c: char| c.is_ascii_uppercase())
                && row
                    .codec
                    .as_deref()
                    .is_none_or(|codec| matches!(codec, "ascii-literal" | "game-literal"))
        }) else {
            return Ok(());
        };
        let mut edited = row.text.clone();
        edited.replace_range(..1, if edited.starts_with('A') { "B" } else { "A" });
        let mut body = serde_json::from_slice(&document)?;
        let output = repack(source, &rewrite(&mut body, row, &edited)?)?;
        let start = row
            .file_offset
            .ok_or_else(|| Error::invalid("unallocated row".into()))?;
        let end = start
            .checked_add(row.capacity)
            .filter(|&end| end <= source.bytes().len())
            .ok_or_else(|| Error::invalid("invalid row extent".into()))?;
        let original = source.bytes();
        if output.len() != original.len()
            || output[..start] != original[..start]
            || output[start..end] == original[start..end]
            || output[end..] != original[end..]
        {
            return invalid("edit did not change only the selected allocation");
        }
        self.edited = true;
        let oversized = "A".repeat(row.capacity + 1);
        match repack(source, &rewrite(&mut body, row, &oversized)?) {
            Err(error) if error.kind() == ErrorKind::Capacity => {
                self.overflow_rejected = true;
                Ok(())
            }
            Err(error) => Err(error),
            Ok(_) => invalid("an oversized edit was accepted"),
        }
    }
}

fn rewrite(body: &mut Value, row: &Row, text: &str) -> Result<Vec<u8>> {
    let replace = |slot: Option<&mut Value>| -> Result<()> {
        let field = slot
            .and_then(|s| s.get_mut("text"))
            .filter(|v| v.is_string())
            .ok_or_else(|| Error::invalid("analysis and exported row disagree".into()))?;
        *field = text.into();
        Ok(())
    };
    if let Some(bank) = row.bank {
        for &number in &row.shared_rows {
            let index = number
                .checked_sub(1)
                .ok_or_else(|| Error::invalid("invalid bank row".into()))?;
            replace(
                body.get_mut("banks")
                    .and_then(|banks| banks.get_mut(bank))
                    .and_then(|rows| rows.get_mut(index)),
            )?;
        }
    } else {
        let key = if body.get("strings").is_some() {
            "strings"
        } else {
            "names"
        };
        replace(body.get_mut(key).and_then(|rows| rows.get_mut(row.row)))?;
    }
    Ok(serde_json::to_vec(body)?)
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::coverage::{POLICY, report};

    #[test]
    fn each_missing_or_failed_check_blocks_the_same_inventory() {
        let mut input = report(&[], POLICY).unwrap().disc_membership;
        input.original_files_match = true;
        input.matched_files = input.expected_files;
        input.missing_files.clear();
        let mut verification = Verification {
            policy_current: true,
            original_bytes: 16,
            resolved_bytes: 16,
            matched_emi_entries: input.expected_emi_entries,
            ..Default::default()
        };
        for layout in REQUIRED {
            assert!(!verification.blockers(&input, 0).is_empty());
            verification.documents.insert(
                layout.class(),
                Documents {
                    selected: 1,
                    byte_exact: 1,
                    edited: true,
                    overflow_rejected: true,
                },
            );
        }
        assert!(verification.blockers(&input, 0).is_empty());
        assert!(!verification.blockers(&input, 1).is_empty());
        verification.policy_current = false;
        assert!(!verification.blockers(&input, 0).is_empty());
        verification.policy_current = true;
        verification.matched_emi_entries -= 1;
        assert!(!verification.blockers(&input, 0).is_empty());
        verification.matched_emi_entries += 1;
        let class = Layout::Inline.class();
        verification.documents.get_mut(class).unwrap().edited = false;
        assert!(!verification.blockers(&input, 0).is_empty());
        verification.documents.get_mut(class).unwrap().edited = true;
        verification
            .documents
            .get_mut(class)
            .unwrap()
            .overflow_rejected = false;
        assert!(!verification.blockers(&input, 0).is_empty());
        verification
            .documents
            .get_mut(class)
            .unwrap()
            .overflow_rejected = true;
        verification.documents.get_mut(class).unwrap().byte_exact = 0;
        assert!(!verification.blockers(&input, 0).is_empty());
        verification.documents.get_mut(class).unwrap().byte_exact = 1;
        verification
            .failures
            .push("edited bytes did not re-export".into());
        assert!(!verification.blockers(&input, 0).is_empty());
    }
}
