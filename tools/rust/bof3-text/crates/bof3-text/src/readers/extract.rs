//! Dialogue extraction: EMI subfile discovery, bank parsing, document rendering.
//!
//! A row's bytes are its slot extent: from the slot's pointer up to the next
//! larger pointer in the table (or the end of the bank). That extent holds the
//! visible string plus, for choice rows, the option strings that follow the
//! `{end}` terminator. Extents tile the string region, so every byte belongs to
//! exactly one row (modulo shared pointers) and nothing is orphaned.

use crate::models::{Bank, DOCUMENT_VERSION, DialogueRow, Result, Section, invalid};

/// A subfile that begins with this word declares two pointer banks.
const TWO_BANK_MARKER: [u8; 4] = [0x08, 0x00, 0x00, 0x00];

/// Parse one dialogue subfile into one or two banks.
pub fn parse_section(data: &[u8]) -> Result<Section> {
    if data.len() < 4 {
        return invalid("dialogue subfile is shorter than one bank header");
    }
    let bounds = bank_bounds(data)?;
    let mut banks = Vec::with_capacity(bounds.len());
    for (index, (start, end)) in bounds.iter().enumerate() {
        banks.push(parse_bank(data, *start, *end, index)?);
    }
    Ok(Section { banks })
}

/// Bank extent(s) within a subfile.
///
/// A subfile whose first word is `0x00000008` is a **two-bank** file: an 8-byte
/// header (`u32 8`, `u32 block1_start`) precedes the first bank, and the second
/// bank runs from that word to the end. Verified on 51 US battle/system text
/// subfiles (load argument `0x8001A000`); both banks obey the same rules as a
/// dialogue bank. The header is preserved verbatim by packing.
fn bank_bounds(data: &[u8]) -> Result<Vec<(usize, usize)>> {
    if data[..4] != TWO_BANK_MARKER {
        return Ok(vec![(0, data.len())]);
    }
    if data.len() < 8 {
        return invalid("two-bank subfile is shorter than its header");
    }
    let first = u32::from_le_bytes(data[0..4].try_into().unwrap()) as usize;
    let second = u32::from_le_bytes(data[4..8].try_into().unwrap()) as usize;
    if first < 8 || second < first || second >= data.len() {
        return invalid(format!(
            "invalid two-bank header: block0 0x{first:x}..0x{second:x} of {}",
            data.len()
        ));
    }
    Ok(vec![(first, second), (second, data.len())])
}

/// Parse one bank, whose bytes are `data[start..end]`.
fn parse_bank(data: &[u8], start: usize, end: usize, index: usize) -> Result<Bank> {
    let available = end - start;
    if available < 4 {
        return invalid(format!(
            "bank {index}: {} byte(s) at subfile offset {start} are shorter than a bank header",
            available
        ));
    }
    let pointer_bytes = u16::from_le_bytes(data[start..start + 2].try_into().unwrap()) as usize;
    if pointer_bytes < 4 || !pointer_bytes.is_multiple_of(2) || pointer_bytes > available {
        return invalid(format!(
            "bank {index}: invalid pointer_bytes {pointer_bytes} at subfile offset {start}"
        ));
    }
    let count = pointer_bytes / 2;
    let mut offsets = Vec::with_capacity(count);
    for slot in 0..count {
        let at = start + slot * 2;
        offsets.push(u16::from_le_bytes(data[at..at + 2].try_into().unwrap()));
    }
    if offsets[0] as usize != pointer_bytes {
        return invalid(format!(
            "bank {index}: offset table is not self-describing ({} != {pointer_bytes})",
            offsets[0]
        ));
    }
    // Every distinct in-range pointer, used to find each slot's extent end.
    let mut starts: Vec<usize> = offsets
        .iter()
        .map(|value| *value as usize)
        .filter(|value| *value <= available)
        .collect();
    starts.sort_unstable();
    starts.dedup();

    let mut rows = Vec::with_capacity(count);
    for (slot, offset) in offsets.iter().enumerate() {
        let number = slot + 1;
        let from = *offset as usize;
        // A pointer into the offset table itself is malformed: rows live after it.
        // Rejecting here is what keeps packing from subtracting past the table.
        if from < pointer_bytes && from != available {
            return invalid(format!(
                "bank {index}: row {number} points inside the offset table ({from} < {pointer_bytes})"
            ));
        }
        if from >= available {
            if from > available {
                return invalid(format!(
                    "bank {index}: row {number} points past the subfile"
                ));
            }
            rows.push(DialogueRow {
                number,
                span: None,
                encoded: Vec::new(),
            });
            continue;
        }
        let to = starts
            .iter()
            .copied()
            .find(|value| *value > from)
            .unwrap_or(available);
        rows.push(DialogueRow {
            number,
            span: Some((from, to)),
            encoded: data[start + from..start + to].to_vec(),
        });
    }
    Ok(Bank {
        index,
        start,
        size: available,
        pointer_bytes,
        rows,
    })
}

/// Build the JSON text-object document for a section.
pub fn document(
    section: &Section,
    source: &crate::models::Source,
    archive: &[u8],
) -> crate::syntax::Document {
    crate::syntax::Document {
        schema: crate::syntax::DOCUMENT_SCHEMA.into(),
        version: DOCUMENT_VERSION,
        source: source.clone(),
        fingerprint: fingerprint(section),
        source_sha256: crate::digest::sha256_hex(archive),
        latch: None,
        banks: section
            .banks
            .iter()
            .map(|bank| {
                bank.rows
                    .iter()
                    .map(|row| crate::syntax::DocumentRow {
                        number: row.number,
                        text: if row.is_empty() {
                            None
                        } else {
                            Some(crate::command::deserialize(&row.encoded))
                        },
                    })
                    .collect()
            })
            .collect(),
    }
}

/// Whether decoded text has content after an end command, apart from NUL padding.
/// Consumer evidence determines whether that content is a choice list.
pub fn has_options(text: &str) -> bool {
    text.trim_end_matches("{end}").contains("{end}")
}

/// Number of rows with content after an end command, apart from NUL padding.
pub fn option_rows(section: &Section) -> usize {
    section
        .banks
        .iter()
        .flat_map(|bank| bank.rows.iter())
        .filter(|row| has_options(&crate::command::deserialize(&row.encoded)))
        .count()
}

/// A dependency-free fingerprint of a section's row text, for document headers.
pub fn fingerprint(section: &Section) -> String {
    let mut hash: u64 = 0xcbf2_9ce4_8422_2325;
    let mut mix = |byte: u8| {
        hash ^= u64::from(byte);
        hash = hash.wrapping_mul(0x0000_0100_0000_01b3);
    };
    for bank in &section.banks {
        mix(0x1e);
        for row in &bank.rows {
            for byte in &row.encoded {
                mix(*byte);
            }
            mix(0x1f);
        }
    }
    format!("{hash:016x}")
}
