//! Compare a complete rebuilt source to the result authorized by a document.

use crate::{Result, catalog::Source, digest::sha256_hex, interchange};
use serde::Serialize;

/// Whole-file byte comparison. A mismatch is a completed check.
#[derive(Debug, Serialize)]
pub struct Verification {
    /// Report schema identifier.
    pub schema: &'static str,
    /// Logical name of the original.
    pub source: String,
    /// Digest of the complete original.
    pub source_sha256: String,
    /// Digest of the authorized result.
    pub expected_sha256: String,
    /// Digest of the supplied result.
    pub actual_sha256: String,
    /// True exactly when the complete output matches the validated edit.
    pub matches: bool,
    /// Whether the supplied bytes are byte-identical to the original.
    pub unchanged: bool,
    /// First different byte or first missing or unexpected byte.
    pub first_difference: Option<usize>,
}

/// Rebuild independently and compare every byte with the caller's output.
///
/// # Errors
/// Fails if the document cannot be applied to this original.
pub fn verify(source: Source<'_>, document: &[u8], rebuilt: &[u8]) -> Result<Verification> {
    let expected = interchange::repack(source, document)?;
    let first_difference = expected
        .iter()
        .zip(rebuilt)
        .position(|(a, b)| a != b)
        .or_else(|| (expected.len() != rebuilt.len()).then_some(expected.len().min(rebuilt.len())));
    Ok(Verification {
        schema: "bof3.text-verification/v1",
        source: source.name().to_owned(),
        source_sha256: source.sha256(),
        expected_sha256: sha256_hex(&expected),
        actual_sha256: sha256_hex(rebuilt),
        matches: first_difference.is_none(),
        unchanged: source.bytes() == rebuilt,
        first_difference,
    })
}

/// Verify all known pointer banks without treating unclassified payloads as text.
#[derive(Default, Debug)]
pub struct BankReport {
    /// Total and byte-identical payloads by bank class.
    pub per_class: std::collections::BTreeMap<String, (usize, usize)>,
    /// Failures identified by source and entry.
    pub failures: Vec<String>,
}

impl BankReport {
    /// Add one archive to the class totals.
    ///
    /// # Errors
    /// Rejects unreadable container metadata. Individual bank failures stay in the report.
    pub fn check(&mut self, source: Source<'_>) -> Result<()> {
        use crate::{extract, models::TextClass, pack};
        let data = source.bytes;
        let name = source.name;
        let Self {
            failures,
            per_class,
        } = self;
        for (entry, payload) in crate::lexagraph::entries(data)? {
            let Some(class) = TextClass::from_load_argument(entry.ram_ptr) else {
                continue;
            };
            let counts = per_class.entry(class.name().to_string()).or_default();
            counts.0 += 1;
            let section = match extract::parse_section(payload) {
                Ok(section) => section,
                Err(error) => {
                    failures.push(format!("{name}#{}: {error}", entry.index));
                    continue;
                }
            };
            let source = crate::models::Source::new(name, Some(entry.index), entry.ram_ptr, class);
            let document = extract::document(&section, &source, data);
            match pack::rebuild(payload, &section, &document) {
                Ok(rebuilt) if rebuilt == payload => counts.1 += 1,
                Ok(rebuilt) => failures.push(format!(
                    "{name}#{}: rebuilt {} byte(s) for a {} byte payload",
                    entry.index,
                    rebuilt.len(),
                    payload.len()
                )),
                Err(error) => failures.push(format!("{name}#{}: {error}", entry.index)),
            }
        }
        Ok(())
    }
}
