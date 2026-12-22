//! Explicit policies for scanner leads and reviewed corpus evidence.

pub use crate::filters::{
    INVENTORY_SCHEMA, KnownPayload, MIN_RUN, PayloadCheckSpec, PayloadFamily, PayloadMeasurements,
    Readability, ScanFilters, VOCABULARY_SCHEMA, Verdict, Vocabulary, compose,
};
pub use crate::lexagraph::{Latch, Tally, Window, WindowDetail, WindowTally};
pub use crate::models::PayloadRemoval;
pub use crate::segmentmap::{Archive, Report, Role, Run, Subfile, map};
pub use crate::windows::{PARSER_RECORD, WINDOW_SCHEMA, WindowIndex};

use crate::{
    Error, ErrorKind, Result,
    catalog::{Source, TextClass},
    extract, pack,
};
use serde_json::Value;

fn window_key<'a>(
    windows: &'a crate::windows::WindowIndex,
    label: &str,
) -> Result<Option<&'a str>> {
    // An explicit opt-out is a choice, not an unavailable ownership source: validate nothing.
    if windows.disabled() {
        return Ok(None);
    }
    match windows.key_for(label)? {
        Some(key) => Ok(Some(key)),
        None if windows.inspected(label) => Ok(None),
        None => Err(Error::invalid(format!(
            "{label}: not inspected by the window registry; rebuild it with `bin/harness text windows`, or pass --no-windows"
        ))),
    }
}

/// One subfile's independent scan, before any caller filters by class.
pub struct Scan {
    /// Index within the EMI file.
    pub index: usize,
    /// Verified load class, if any.
    pub class: Option<TextClass>,
    /// Logical source, entry and load address.
    pub source: String,
    /// Absolute payload offset.
    pub offset: usize,
    /// Declared payload size.
    pub size: u32,
    /// Unverified scanner leads.
    pub latches: Vec<Latch>,
    /// Measurements for the applied policy.
    pub tally: Tally,
}

/// Scan each payload with the same admissibility policy used by retained search.
///
/// # Errors
/// Rejects invalid containers or sources absent from the required registry.
pub fn scan(source: Source<'_>, min_run: usize, filters: &ScanFilters<'_>) -> Result<Vec<Scan>> {
    let key = window_key(filters.windows, source.name)?.unwrap_or("");
    let scanned = crate::lexagraph::scan_archive_excluding(source.bytes, min_run, key, filters)?;
    Ok(scanned
        .into_iter()
        .map(|(entry, latches, tally)| Scan {
            index: entry.index,
            class: TextClass::from_load_argument(entry.ram_ptr),
            source: crate::models::Source::new(
                source.name,
                Some(entry.index),
                entry.ram_ptr,
                TextClass::Heuristic,
            )
            .to_string(),
            offset: entry.offset,
            size: entry.size,
            latches,
            tally,
        })
        .collect())
}
pub use crate::lexagraph::details;

/// Results from a heuristic query. These ranges have no verified layout.
pub struct Leads {
    /// Hits with offsets relative to the original source.
    pub hits: Vec<Value>,
    /// Number of candidate groups containing each decoded command, in histogram mode.
    pub usage: Vec<(&'static str, usize)>,
    /// Number of leads before matching.
    pub total: usize,
    /// Applied window and payload policy.
    pub tally: Tally,
}

/// Match visible text or count commands in scanner leads. Empty entry lists select all entries.
///
/// # Errors
/// Rejects unreadable containers, missing registry entries and duplicate or absent selectors.
pub fn query_latches(
    source: Source<'_>,
    entries: &[usize],
    needle: Option<&str>,
    ignore_case: bool,
    match_offset: bool,
    commands: bool,
    filters: &ScanFilters<'_>,
) -> Result<Leads> {
    let scanned = scan(source, MIN_RUN, filters)?;
    for (i, &entry) in entries.iter().enumerate() {
        if entries[..i].contains(&entry) {
            return Err(
                Error::new(ErrorKind::Ambiguous, format!("duplicate entry {entry}"))
                    .at_source(source.name, Some(entry)),
            );
        }
        if !scanned.iter().any(|item| item.index == entry) {
            return Err(
                Error::new(ErrorKind::MissingSource, format!("no entry {entry}"))
                    .at_source(source.name, Some(entry)),
            );
        }
    }
    let mut hits = Vec::new();
    let mut counts = std::collections::BTreeMap::new();
    let mut total = 0usize;
    let mut tally = Tally::default();
    for entry in scanned {
        if !entries.is_empty() && !entries.contains(&entry.index) {
            continue;
        }
        let payload = &source.bytes[entry.offset..entry.offset + entry.size as usize];
        tally.add(&entry.tally);
        total += entry.latches.len();
        for group in entry
            .latches
            .chunk_by(|left, right| left.offset + left.length == right.offset)
        {
            let first = &group[0];
            let span: usize = group.iter().map(|latch| latch.length).sum();
            let group_end = first.offset + span;
            let raw = &payload[first.offset..group_end];
            if commands {
                for command in crate::command::commands_in(&crate::command::deserialize(raw)) {
                    *counts.entry(command.name).or_insert(0usize) += 1;
                }
                continue;
            }
            let mut begin = first.offset;
            let mut matched = None;
            let mut literal_spans = Vec::new();
            if let Some(needle) = needle {
                let spans: Vec<_> = group
                    .iter()
                    .map(|latch| (latch.offset, latch.length))
                    .collect();
                let Some((start, end)) =
                    crate::search::find_in_group(payload, &spans, needle, ignore_case)
                else {
                    continue;
                };
                begin = crate::lexagraph::walk_back_to_chain_start(&spans, start)
                    .unwrap_or(first.offset);
                matched = Some((entry.offset + start, end - start));
                literal_spans =
                    crate::search::bank_spans(&payload[start..end], entry.offset + start);
            }
            let string = (entry.offset + begin, group_end - begin);
            let (anchor, reported) = match matched {
                Some(found) if match_offset => ("match", found),
                _ => ("string", string),
            };
            hits.push(serde_json::json!({
                "source": entry.source,
                "entry": entry.index,
                "offset": first.offset,
                "length": span,
                "string_offset": string.0,
                "string_length": string.1,
                "instances": group.len(),
                "ratio": first.ratio,
                "text": crate::command::deserialize(raw),
                "reading": "command-aware",
                "match_offset": matched.map(|found| found.0),
                "match_length": matched.map(|found| found.1),
                "literal_spans": literal_spans,
                "anchor": anchor,
                "reported_offset": reported.0,
                "reported_length": reported.1,
            }));
        }
    }
    let mut usage: Vec<_> = counts.into_iter().collect();
    usage.sort_by(|left, right| right.1.cmp(&left.1).then(left.0.cmp(right.0)));
    Ok(Leads {
        hits,
        usage,
        total,
        tally,
    })
}

/// Collect command-transparent vocabulary inputs from verified banks.
///
/// # Errors
/// Rejects missing or invalid bank layouts.
pub fn verified_readings(source: Source<'_>) -> Result<Vec<String>> {
    let mut readings = Vec::new();
    for (entry, payload) in crate::lexagraph::entries(source.bytes)? {
        if TextClass::from_load_argument(entry.ram_ptr).is_none() {
            continue;
        }
        let section = extract::parse_section(payload)
            .map_err(|error| Error::invalid(format!("{}#{}: {error}", source.name, entry.index)))?;
        for bank in section.banks {
            for row in bank.rows {
                if row.span.is_some() {
                    readings.push(crate::search::readings(&row.encoded).0.text);
                }
            }
        }
    }
    Ok(readings)
}

/// Count input rows and collect sorted, unique words for the vocabulary policy.
pub fn vocabulary_words<'a>(
    readings: impl IntoIterator<Item = &'a str>,
) -> (usize, std::collections::BTreeSet<String>) {
    let mut words: std::collections::BTreeSet<String> = std::collections::BTreeSet::new();
    let mut verified = 0usize;
    for reading in readings {
        verified += 1;
        let mut current = String::new();
        for character in reading.chars() {
            if character.is_ascii_alphabetic() {
                current.push(character.to_ascii_lowercase());
            } else {
                if current.len() >= crate::filters::MIN_WORD_LETTERS {
                    words.insert(std::mem::take(&mut current));
                } else {
                    current.clear();
                }
            }
        }
        if current.len() >= crate::filters::MIN_WORD_LETTERS {
            words.insert(current);
        }
    }
    (verified, words)
}

/// Judge one piece of text with the **actual** readability rule, so a calibration measures the real
/// thresholds rather than a re-implementation of them.
pub fn judge_text(text: &str, vocabulary: &crate::filters::Vocabulary) -> crate::filters::Verdict {
    let mut distinct = std::collections::BTreeSet::new();
    let mut characters = 0usize;
    let mut alpha = 0usize;
    for character in text.chars() {
        distinct.insert(character);
        if !character.is_whitespace() {
            characters += 1;
        }
        if character.is_alphabetic() {
            alpha += 1;
        }
    }
    let candidate = crate::models::PostFilterInput {
        length: text.len(),
        printable: characters,
        distinct: distinct.len(),
        characters,
        alpha,
        literal: text,
        min_run: crate::lexagraph::MIN_RUN,
    };
    crate::filters::readability_verdict(&candidate, text, Some(vocabulary))
}

/// Apply the structural and contextual payload rules to each subfile.
///
/// # Errors
/// Reports unrecognized containers or invalid texture evidence.
pub fn identify(source: Source<'_>, payloads: &KnownPayload) -> Result<Vec<Value>> {
    let mut results = Vec::new();
    let data = source.bytes;
    let archive = source.name;
    let textures = payloads.archive_context(data)?;
    let mut preceding: Vec<(crate::models::Entry, &[u8])> = Vec::new();
    for (entry, payload) in crate::lexagraph::entries(data)? {
        let identified = payloads.identify(payload).or_else(|| {
            payloads.identify_context(&crate::models::PreFilterInput {
                archive,
                entry: entry.index,
                payload,
                toc: Some(entry),
                textures: Some(&textures),
                preceding: &preceding,
            })
        });
        preceding.push((entry, payload));
        let Some(family) = identified else {
            continue;
        };
        results.push(serde_json::json!({
            "archive": archive,
            "entry": entry.index,
            "offset": entry.offset,
            "size": entry.size,
            "family": family.family,
            "magic": family.magic,
            "format": family.format,
            "records": family.records,
            "check": family.check.kind,
        }));
    }
    Ok(results)
}

/// Inspect all subfiles for bank structure, including unclassified entries.
pub struct Probe {
    /// Subfiles with a valid pointer layout.
    pub parsed: usize,
    /// Subfiles that reproduced byte-identically, when requested.
    pub reproduced: usize,
    /// Per-entry evidence.
    pub results: Vec<Value>,
}

/// Probe all entries on the same structural terms.
///
/// # Errors
/// Rejects malformed containers.
pub fn probe(source: Source<'_>, round_trip: bool) -> Result<Probe> {
    let data = source.bytes;
    let mut results = Vec::new();
    let mut parsed = 0usize;
    let mut reproduced = 0usize;
    for (entry, payload) in crate::lexagraph::entries(data)? {
        let class = TextClass::from_load_argument(entry.ram_ptr);
        let mut record = serde_json::json!({
            "entry": entry.index,
            "offset": entry.offset,
            "address": format!("{:#010x}", entry.ram_ptr),
            "size": entry.size,
            "class": class,
        });
        match extract::parse_section(payload) {
            Ok(section) => {
                parsed += 1;
                record["parsed"] = serde_json::json!(true);
                record["banks"] = serde_json::json!(section.banks.len());
                record["rows"] = serde_json::json!(section.rows());
                record["used"] = serde_json::json!(section.used());
                record["options"] = serde_json::json!(extract::option_rows(&section));
                // The classified windows this parse owns: the bank's pointer table and every row
                // extent. Emitted so the corpus window registry can be built from the parse rather
                // than from a re-derived guess.
                let windows: Vec<serde_json::Value> = section
                    .banks
                    .iter()
                    .map(|bank| {
                        serde_json::json!({
                            "bank": bank.index,
                            "start": bank.start,
                            "size": bank.size,
                            "pointer_bytes": bank.pointer_bytes,
                            "rows": bank
                                .rows
                                .iter()
                                .filter_map(|row| {
                                    row.span.map(|(start, end)| {
                                        serde_json::json!({"start": start, "length": end - start})
                                    })
                                })
                                .collect::<Vec<_>>(),
                        })
                    })
                    .collect();
                record["windows"] = serde_json::json!(windows);
                if round_trip {
                    // The class is irrelevant to rebuilding; a stand-in keeps this a probe of
                    // structure rather than of any class claim.
                    let source = crate::models::Source::new(
                        source.name,
                        Some(entry.index),
                        entry.ram_ptr,
                        class.unwrap_or(TextClass::Heuristic),
                    );
                    let document = extract::document(&section, &source, data);
                    match pack::rebuild(payload, &section, &document) {
                        Ok(rebuilt) if rebuilt == payload => {
                            reproduced += 1;
                            record["round_trip"] = serde_json::json!(true);
                        }
                        Ok(rebuilt) => {
                            record["round_trip"] = serde_json::json!(false);
                            record["rebuilt_bytes"] = serde_json::json!(rebuilt.len());
                        }
                        Err(error) => {
                            record["round_trip"] = serde_json::json!(false);
                            record["round_trip_error"] = serde_json::json!(error.to_string());
                        }
                    }
                }
            }
            Err(error) => {
                record["parsed"] = serde_json::json!(false);
                record["error"] = serde_json::json!(error.to_string());
            }
        }
        results.push(record);
    }
    Ok(Probe {
        parsed,
        reproduced,
        results,
    })
}

/// Report every parsed payload, pointer table and row extent.
///
/// # Errors
/// Fails closed for a known bank class that cannot be parsed.
pub fn parsed_windows(source: Source<'_>, owner: &Value) -> Result<Vec<Value>> {
    let mut windows = Vec::new();
    let name = source.name;
    for (entry, payload) in crate::lexagraph::entries(source.bytes)? {
        let class = TextClass::from_load_argument(entry.ram_ptr);
        windows.extend(windows_for_subfile(
            name,
            entry.index,
            entry.size,
            class,
            payload,
            owner,
        )?);
    }
    Ok(windows)
}

/// The windows one subfile contributes through the parse.
///
/// A subfile whose class is known is itself a classified window — its class owns the whole payload,
/// including the unused slot space — and its pointer table and row extents follow. A known-class subfile
/// whose windows cannot be read is an **unavailable** ownership source, not an empty one, so it is
/// refused rather than skipped; a subfile with no class simply contributes nothing.
fn windows_for_subfile(
    name: &str,
    entry: usize,
    size: u32,
    class: Option<TextClass>,
    payload: &[u8],
    owner: &serde_json::Value,
) -> Result<Vec<serde_json::Value>> {
    let mut windows = Vec::new();
    match crate::extract::parse_section(payload) {
        Ok(section) => {
            windows.push(serde_json::json!({
                "archive": name,
                "entry": entry,
                "start": 0,
                "length": size,
                "kind": "banked_payload",
                "owner": owner,
            }));
            for bank in &section.banks {
                if bank.pointer_bytes > 0 {
                    windows.push(serde_json::json!({
                        "archive": name, "entry": entry,
                        "start": bank.start, "length": bank.pointer_bytes,
                        "kind": "pointer_table", "owner": owner,
                    }));
                }
                for row in &bank.rows {
                    let Some((start, end)) = row.span else {
                        continue;
                    };
                    windows.push(serde_json::json!({
                        "archive": name, "entry": entry,
                        "start": bank.start + start, "length": end - start,
                        "kind": "row_extent", "owner": owner,
                    }));
                }
            }
        }
        Err(error) => {
            if class.is_some() {
                return Err(Error::invalid(format!(
                    "{name}#{entry}: known class produced no windows (parse error: {error})"
                )));
            }
        }
    }
    Ok(windows)
}
#[cfg(test)]
mod window_tests {
    use super::*;

    #[test]
    fn a_known_class_with_no_windows_is_refused_and_an_unknown_one_is_silent() {
        let owner = serde_json::json!({"kind": "parse", "record": "x", "hash": "sha256:0"});
        let garbage = [0u8; 8];
        let refused = windows_for_subfile(
            "A/B.EMI",
            11,
            8,
            Some(TextClass::Dialogue),
            &garbage,
            &owner,
        );
        let message = refused
            .expect_err("a known-class subfile with no windows must be refused")
            .to_string();
        assert!(
            message.contains("known class produced no windows"),
            "{message}"
        );
        let silent = windows_for_subfile("A/B.EMI", 11, 8, None, &garbage, &owner)
            .expect("an unclassed subfile contributes nothing without failing");
        assert!(
            silent.is_empty(),
            "an unclassed subfile contributes no windows"
        );
    }
}
