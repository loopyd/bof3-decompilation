use super::{FileRecord, RangeRecord, range};
use crate::{
    Error, Result,
    filters::KnownPayload,
    models::{Entry, FIRST_PAYLOAD, SECTOR, TextClass},
};
use std::path::Path;

pub(super) fn validate(
    name: &str,
    bytes: &[u8],
    expected: usize,
    entries: &[(Entry, &[u8])],
) -> Result<u32> {
    let [count, version, ..] = bytes.as_chunks::<4>().0 else {
        return Err(Error::invalid("truncated EMI header".into()));
    };
    let version = u32::from_le_bytes(*version);
    if expected != entries.len() || u32::from_le_bytes(*count) as usize != expected || version != 1
    {
        return Err(Error::invalid(format!(
            "{name}: US EMI header or entry count mismatch"
        )));
    }
    for (entry, payload) in entries {
        let descriptor = 16 + 16 * entry.index;
        if bytes.get(descriptor + 14..descriptor + 16) != Some(b"..")
            || payload.first_chunk::<4>().copied().map(u32::from_le_bytes) != Some(entry.check_word)
        {
            return Err(Error::invalid(format!(
                "{name} entry {}: descriptor or first word mismatch",
                entry.index
            )));
        }
    }
    Ok(version)
}

fn padding(bytes: &[u8], start: usize, end: usize, header: bool) -> Result<Option<RangeRecord>> {
    let (expected, fill, evidence) = if header {
        (
            FIRST_PAYLOAD,
            0x2e,
            "MATH_TBL descriptor tail, 2E fill to the initial payload sector (SLUS 0x80162500)",
        )
    } else {
        (
            start.next_multiple_of(SECTOR),
            0x5f,
            "EMI 5F sector fill after declared size (SLUS 0x80162500 and 0x80162C14), includes any final word overread",
        )
    };
    if end != expected
        || !bytes
            .get(start..end)
            .is_some_and(|gap| gap.iter().all(|byte| *byte == fill))
    {
        return Err(Error::invalid(format!(
            "EMI alignment at {start:#x}..{end:#x} disagrees with the US loader and fill profile"
        )));
    }
    Ok((end > start).then(|| range(start, end - start, "known-nontext", evidence.into())))
}

pub(super) fn account(
    record: &mut FileRecord,
    bytes: &[u8],
    entries: &[(Entry, &[u8])],
    inventory: &KnownPayload,
) -> Result<usize> {
    let name = record.path.as_str();
    let path = Path::new(name);
    let mut text_count = 0;
    let names = crate::records::supports(bytes)
        .then(|| crate::records::extract(path, bytes))
        .transpose()?
        .map(|document| (0, document.names));
    let header_end = 16 + entries.len() * 16;
    record.ranges.push(range(
        0,
        header_end,
        "known-nontext",
        "EMI header and TOC".into(),
    ));
    let mut cursor = header_end;
    let textures = inventory.archive_context(bytes)?;
    let original_us = textures.original_us;
    for (entry, payload) in entries {
        if let Some(gap) = padding(bytes, cursor, entry.offset, entry.index == 0)? {
            record.ranges.push(gap);
        }
        let (status, evidence) = if let Some(class) = TextClass::from_load_argument(entry.ram_ptr) {
            match crate::extract::parse_section(payload) {
                Ok(section) => {
                    text_count += 1;
                    (
                        "known-text",
                        format!(
                            "{} pointer banks; {} rows; load argument {}",
                            section.banks.len(),
                            section.rows(),
                            class.name()
                        ),
                    )
                }
                Err(error) => (
                    "unresolved",
                    format!("declared text bank failed parsing: {error}"),
                ),
            }
        } else if let Some(reason) = crate::qualification::audio::nontext(entries, *entry) {
            ("known-nontext", reason.into())
        } else if textures.whole_vram_tiles(*entry) {
            (
                "known-nontext",
                "US raw VRAM tiles, checked physical transfer descriptor and upload bounds".into(),
            )
        } else {
            (
                "unresolved",
                format!("consumer unverified; load argument 0x{:08x}", entry.ram_ptr),
            )
        };
        let inline = crate::inline::supports(bytes, *entry, payload)
            .then(|| crate::inline::extract(path, bytes, *entry, payload))
            .transpose()?;
        let monster = crate::monsters::supports(*entry, payload)
            .then(|| crate::monsters::extract(path, bytes, *entry, payload))
            .transpose()?;
        let entry_names = monster
            .as_ref()
            .map(|document| &document.names)
            .or_else(|| {
                names
                    .as_ref()
                    .filter(|(index, _)| entry.index == *index)
                    .map(|(_, names)| names)
            });
        let inline_layout = inline.is_some();
        let mixed = inline_layout && entry_names.is_some();
        let mut allocations = Vec::new();
        if let Some(document) = inline {
            if document.consumers.is_empty() {
                return Err(Error::invalid(format!(
                    "{name}: {} has no verified reader",
                    document.layout
                )));
            }
            let consumers = super::addresses(&document.consumers);
            for text in document.strings {
                for reference in &text.references {
                    let relative = reference
                        .checked_sub(entry.ram_ptr)
                        .ok_or_else(|| Error::invalid("inline pointer precedes payload".into()))?
                        as usize;
                    let reference_end = relative
                        .checked_add(4)
                        .ok_or_else(|| Error::invalid("inline pointer offset overflow".into()))?;
                    let word = payload
                        .get(relative..reference_end)
                        .ok_or_else(|| Error::invalid("inline pointer outside payload".into()))?;
                    if u32::from_le_bytes(
                        word.try_into()
                            .map_err(|_| Error::invalid("truncated inline pointer".into()))?,
                    ) != text.address
                    {
                        return Err(Error::invalid("inline pointer target mismatch".into()));
                    }
                    let offset = entry.offset.checked_add(relative).ok_or_else(|| {
                        Error::invalid("inline pointer file offset overflow".into())
                    })?;
                    allocations.push(RangeRecord {
                        offset,
                        length: 4,
                        entry: Some(entry.index),
                        status: "known-nontext",
                        evidence: format!(
                            "{} source-bound pointer word {reference:#x} targets inline allocation {:#x}",
                            document.layout, text.address
                        ),
                    });
                }
                let renderers = if text.renderers.is_empty() {
                    "unverified".into()
                } else {
                    super::addresses(&text.renderers)
                };
                allocations.push(RangeRecord {
                    offset: text.file_offset,
                    length: text.capacity,
                    entry: Some(entry.index),
                    status: "known-text",
                    evidence: format!(
                        "{} allocation {:#x}, consumers {consumers}, renderers {renderers}, codec {}",
                        document.layout, text.address, text.codec.as_str()
                    ),
                });
            }
        }
        if let Some(names) = entry_names {
            for row in names {
                let consumer = if row.family == "monsters" {
                    "battle template copy 0x800ac218; lookup 0x800ac704; eight-byte name copy 0x801dea18"
                } else if row.family == "characters" {
                    "START/STATUS initializer 0x801d15c0; SISYOU five-byte copy 0x801d39cc and draw call 0x801d1848"
                } else if row.family == "abilities" {
                    "SISYOU entry 0 twelve-byte copy 0x801d3d64"
                } else {
                    "resolver 0x80165d48; COMMU00 entry 0 twelve-byte copy 0x801f1a30"
                };
                allocations.push(RangeRecord {
                    offset: row.file_offset,
                    length: row.capacity,
                    entry: Some(entry.index),
                    status: "known-text",
                    evidence: format!(
                        "{} record {}; {consumer}; rendering not assessed by coverage",
                        row.family, row.index
                    ),
                });
            }
        }
        let has_text = !allocations.is_empty();
        if let Some(spans) = crate::original::payload_nontext_ranges(
            *entry,
            payload,
            original_us,
            textures.payload_ranges(*entry),
            entries,
        ) {
            allocations.extend(spans.into_iter().map(|span| RangeRecord {
                offset: entry.offset + span.offset,
                length: span.length,
                entry: Some(entry.index),
                status: "known-nontext",
                evidence: span.evidence.into(),
            }));
        }
        if !allocations.is_empty() {
            if has_text {
                text_count += if mixed { 2 } else { 1 };
            }
            allocations.sort_by_key(|text| text.offset);
            let nontext_gap = if entry.transfer_mode == 1 {
                "compressed-bank bytes outside reviewed token metadata"
            } else if entry.transfer_mode == 3 {
                "raw VRAM chunks outside reviewed in-bounds submissions"
            } else if entry.ram_ptr == 0x8009_6800 {
                "payload bytes outside reviewed instruction bodies"
            } else {
                "payload bytes outside reviewed storage"
            };
            let gap = if !has_text {
                nontext_gap
            } else if mixed {
                "bytes outside the supported text allocations"
            } else if inline_layout {
                "bytes outside the supported inline allocations"
            } else {
                "bytes outside the supported name record fields"
            };
            let tail = if !has_text {
                nontext_gap
            } else if mixed {
                "remaining text entry consumers unverified"
            } else if inline_layout {
                "remaining inline payload consumers unverified"
            } else {
                "remaining record entry consumers unverified"
            };
            let mut at = entry.offset;
            let end = entry
                .offset
                .checked_add(payload.len())
                .ok_or_else(|| Error::invalid("inline payload end overflow".into()))?;
            for allocation in allocations {
                let allocation_end = allocation
                    .offset
                    .checked_add(allocation.length)
                    .ok_or_else(|| Error::invalid("allocation end overflow".into()))?;
                if allocation.offset < at || allocation_end > end {
                    return Err(Error::invalid(format!(
                        "{name} entry {} has overlapping or out-of-entry supported allocations at {:#x}..{allocation_end:#x} (expected {at:#x}..{end:#x}): {}",
                        entry.index, allocation.offset, allocation.evidence
                    )));
                }
                if allocation.offset > at {
                    record.ranges.push(RangeRecord {
                        offset: at,
                        length: allocation.offset - at,
                        entry: Some(entry.index),
                        status: "unresolved",
                        evidence: gap.into(),
                    });
                }
                at = allocation_end;
                record.ranges.push(allocation);
            }
            if at < end {
                record.ranges.push(RangeRecord {
                    offset: at,
                    length: end - at,
                    entry: Some(entry.index),
                    status: "unresolved",
                    evidence: tail.into(),
                });
            }
        } else {
            record.ranges.push(RangeRecord {
                offset: entry.offset,
                length: payload.len(),
                entry: Some(entry.index),
                status,
                evidence,
            });
        }
        cursor = entry.offset + payload.len();
    }
    if let Some(gap) = padding(bytes, cursor, bytes.len(), false)? {
        record.ranges.push(gap);
    }

    record.status = "container".into();
    Ok(text_count)
}
