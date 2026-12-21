use serde::Serialize;

use super::ByteRange;
use crate::{
    Error, Result,
    digest::sha256_hex,
    targets::{Changes, Inputs, Resolved, Source},
};

#[derive(Serialize)]
pub struct CheckedFile {
    pub source: String,
    pub original_sha256: String,
    pub output_sha256: String,
    pub checked_bytes: usize,
    pub changed_bytes: usize,
    pub changes: Vec<ByteRange>,
}

#[derive(Serialize)]
pub struct Check {
    pub scope: &'static str,
    pub target: String,
    pub byte_checks_passed: bool,
    pub files: Vec<CheckedFile>,
    pub affected: Vec<String>,
}

#[cfg(test)]
#[test]
fn unchanged_round_trip_detects_one_unrelated_padding_byte() {
    let original = [17, 18, 19, 20, 0, 0, 0, 0];
    let edits = Changes::new(Vec::new());
    let check = file("sample.emi", "same", &original, &original, &edits).unwrap();
    assert_eq!(check.checked_bytes, 8);
    assert_eq!(check.changed_bytes, 0);
    let mut damaged = original;
    damaged[7] = 1;
    let Err(Error::Verification(reason)) = file("sample.emi", "same", &original, &damaged, &edits)
    else {
        panic!("damaged padding passed verification");
    };
    assert!(reason.contains("sample.emi") && reason.contains("offset 7"));
}

fn mismatch(name: &str, offset: usize) -> Error {
    Error::Verification(format!(
        "{name} differs at file offset {offset} (0x{offset:x})"
    ))
}

fn file(
    name: &str,
    hash: &str,
    original: &[u8],
    actual: &[u8],
    changes: &Changes<'_>,
) -> Result<CheckedFile> {
    let mut expected = original.to_vec();
    for change in changes
        .replacements
        .iter()
        .filter(|e| e.resource.source == name)
    {
        let resource = change.resource;
        let range = resource.extent().checked(expected.len())?;
        if range.len() != change.payload.len() {
            return Err(mismatch(name, range.start));
        }
        expected[range].copy_from_slice(&change.payload);
        if let Some(slot) = resource.entry {
            let first = 0x18 + slot * 0x10;
            let mut cached = [0; 4];
            let count = change.payload.len().min(4);
            cached[..count].copy_from_slice(&change.payload[..count]);
            expected
                .get_mut(first..first + 4)
                .ok_or_else(|| mismatch(name, first))?
                .copy_from_slice(&cached);
        }
    }
    let mut runs: Vec<ByteRange> = Vec::new();
    let mut changed_bytes = 0;
    for (offset, (&before, &want)) in original.iter().zip(&expected).enumerate() {
        if actual.get(offset) != Some(&want) {
            return Err(mismatch(name, offset));
        }
        if before != want {
            changed_bytes += 1;
            if let Some(run) = runs.last_mut()
                && run.offset + run.length == offset
            {
                run.length += 1;
            } else {
                runs.push(ByteRange { offset, length: 1 });
            }
        }
    }
    if actual.len() != original.len() {
        return Err(mismatch(name, original.len()));
    }
    Ok(CheckedFile {
        source: name.into(),
        original_sha256: hash.into(),
        output_sha256: sha256_hex(actual),
        checked_bytes: actual.len(),
        changed_bytes,
        changes: runs,
    })
}

pub(crate) fn compare(
    inputs: &Inputs<'_>,
    target: &Resolved,
    changes: Changes<'_>,
    outputs: &[Source<'_>],
) -> Result<Check> {
    let mut files = Vec::new();
    for (binding, original) in inputs.originals() {
        let mut sources = outputs.iter().filter(|source| source.name == binding.path);
        let Some(actual) = sources.next() else {
            return Err(Error::MissingSource(format!(
                "missing reconstructed file {}",
                binding.path
            )));
        };
        if sources.next().is_some() {
            return Err(Error::Verification(format!(
                "duplicate output {}",
                binding.path
            )));
        }
        files.push(file(
            &binding.path,
            &binding.sha256,
            original,
            actual.bytes,
            &changes,
        )?);
    }
    if files.len() != outputs.len() {
        return Err(Error::Verification("unexpected additional archive".into()));
    }
    Ok(Check {
        scope: "individual-target",
        target: target.id.clone(),
        byte_checks_passed: true,
        files,
        affected: changes.affected,
    })
}
