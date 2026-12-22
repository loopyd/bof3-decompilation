use super::{Index, current_hash};
use crate::{
    Error, ErrorKind, Result,
    catalog::{Source, by_name},
    discovery::ScanFilters,
    models::{TextClass, invalid},
};

/// Everything `search` selects on.
#[derive(Default, Debug)]
pub struct SearchQuery<'a> {
    pub needle: Option<&'a str>,
    pub ignore_case: bool,
    pub class: Option<TextClass>,
    pub script: Option<&'a str>,
    pub language: Option<&'a str>,
    pub entry: Option<usize>,
    pub archive: Option<&'a str>,
    pub limit: usize,
    /// Report the match start rather than the containing string's start.
    pub match_offset: bool,
    /// Resolve every selected instance and verify it, instead of reporting text hits.
    pub verify_entries: bool,
}

/// Matching groups and the number of indexed rows checked against their sources.
#[derive(Debug, serde::Serialize)]
pub struct SearchReport {
    /// Number of matching groups before applying a display limit.
    pub total: usize,
    /// Number of selected instances before matching.
    pub selected_instances: usize,
    /// Number reproduced from their original bytes.
    pub verified_instances: usize,
    /// Rows with source-specific metadata and physical literal spans.
    pub results: Vec<serde_json::Value>,
}

enum CorpusHit<'a> {
    Bank(
        Vec<&'a crate::textindex::Instance>,
        Option<String>,
        Option<&'static str>,
    ),
    Literal(&'a crate::literalindex::Document, serde_json::Value),
}

impl CorpusHit<'_> {
    fn key(&self) -> (&str, Option<usize>, usize) {
        match self {
            Self::Bank(group, _, _) => (&group[0].archive, Some(group[0].entry), group[0].offset),
            Self::Literal(document, row) => (
                &document.archive,
                document.entry(),
                row["file_offset"]
                    .as_u64()
                    .and_then(|offset| usize::try_from(offset).ok())
                    .unwrap_or(usize::MAX),
            ),
        }
    }

    fn instances(&self) -> usize {
        match self {
            Self::Bank(group, _, _) => group.len(),
            Self::Literal(_, _) => 1,
        }
    }
}

/// Search retained readings and reproduce each reported hit from its original.
///
/// # Errors
/// Returns [`ErrorKind::Stale`] for changed sources or interpretation, and an
/// input error when a retained hit cannot be reproduced.
pub fn search_index(
    index: &Index,
    sources: &[Source<'_>],
    filters: &ScanFilters<'_>,
    query: &SearchQuery<'_>,
) -> Result<SearchReport> {
    let current = current_hash(&index.inputs.root, sources)?;
    if !index.is_fresh(&current, &filters.fingerprint()?) {
        return Err(Error::new(
            ErrorKind::Stale,
            "stale text index: inputs or interpretation changed",
        ));
    }
    let sources = by_name(sources)?;
    let needle = query.needle.filter(|_| !query.verify_entries);

    // 1. Filter, keeping the index's own order.
    let mut selected: Vec<&crate::textindex::Instance> = Vec::new();
    for instance in &index.instances {
        if query.class.is_some_and(|class| instance.class != class) {
            continue;
        }
        if query
            .script
            .is_some_and(|script| instance.script.as_deref() != Some(script))
        {
            continue;
        }
        if query
            .language
            .is_some_and(|language| instance.language.as_deref() != Some(language))
        {
            continue;
        }
        if query.entry.is_some_and(|entry| instance.entry != entry) {
            continue;
        }
        if query
            .archive
            .is_some_and(|archive| !instance.archive.contains(archive))
        {
            continue;
        }
        selected.push(instance);
    }

    // 2. Group consecutive instances of one subfile. A phrase may straddle the edge between two
    //    windows of the same subfile, so each group is matched as one joined reading.
    let mut groups: Vec<Vec<&crate::textindex::Instance>> = Vec::new();
    for instance in &selected {
        let continues = groups.last().is_some_and(|group| {
            let previous = group[group.len() - 1];
            previous.archive == instance.archive
                && previous.entry == instance.entry
                && crate::search::continues_run(
                    (previous.class, previous.offset, previous.length),
                    (instance.class, instance.offset),
                )
        });
        if continues {
            groups.last_mut().expect("checked").push(instance);
        } else {
            groups.push(vec![instance]);
        }
    }

    // 3. Decide which groups matched.
    let mut hits = Vec::new();
    for group in &groups {
        match needle {
            None => hits.push(CorpusHit::Bank(group.clone(), None, None)),
            Some(needle) => {
                let spaced = crate::search::join_instance_readings(
                    &group
                        .iter()
                        .map(|instance| {
                            (instance.offset, instance.length, instance.reading.as_str())
                        })
                        .collect::<Vec<_>>(),
                );
                let bare = crate::search::join_instance_readings(
                    &group
                        .iter()
                        .map(|instance| {
                            (
                                instance.offset,
                                instance.length,
                                instance
                                    .joined
                                    .as_deref()
                                    .unwrap_or(instance.reading.as_str()),
                            )
                        })
                        .collect::<Vec<_>>(),
                );
                if let Some((start, end)) =
                    crate::search::find_in_reading_pair(&spaced, &bare, needle, query.ignore_case)
                {
                    let matched: String = spaced.chars().skip(start).take(end - start).collect();
                    hits.push(CorpusHit::Bank(
                        group.clone(),
                        Some(matched),
                        Some("command-aware"),
                    ));
                }
            }
        }
    }
    let mut selected_instances = selected.len();
    if query.class.is_none() {
        for document in &index.literals {
            if query
                .entry
                .is_some_and(|entry| document.entry() != Some(entry))
                || query
                    .archive
                    .is_some_and(|archive| !document.archive.contains(archive))
            {
                continue;
            }
            let mut selection = crate::literalindex::Selection {
                needle: None,
                ignore_case: query.ignore_case,
                match_offset: query.match_offset,
                script: query.script,
                language: query.language,
            };
            let all = crate::literalindex::matches(document, &selection)?;
            selected_instances += all.len();
            let matched = if needle.is_none() {
                all
            } else {
                selection.needle = needle;
                crate::literalindex::matches(document, &selection)?
            };
            hits.extend(
                matched
                    .into_iter()
                    .map(|row| CorpusHit::Literal(document, row)),
            );
        }
    }
    hits.sort_by(|left, right| left.key().cmp(&right.key()));
    let total = hits.len();
    // A display limit must never shorten an integrity check.
    if query.limit > 0 && !query.verify_entries {
        hits.truncate(query.limit);
    }
    let verified_instances: usize = hits.iter().map(CorpusHit::instances).sum();

    // 4. Resolve every hit against its own archive, verifying rather than trusting the index.

    let mut results = Vec::new();
    let mut literal_cache = std::collections::BTreeMap::new();
    for hit in &hits {
        let (group, matched, reading) = match hit {
            CorpusHit::Bank(group, matched, reading) => (group, matched, reading),
            CorpusHit::Literal(document, row) => {
                crate::literalindex::verify(document, &sources, &mut literal_cache)?;
                results.push(row.clone());
                continue;
            }
        };
        let first = group[0];
        let last = group[group.len() - 1];
        let data = sources
            .get(first.archive.as_str())
            .copied()
            .ok_or_else(|| {
                Error::new(
                    ErrorKind::MissingSource,
                    format!("missing indexed source {}", first.archive),
                )
            })?;
        let entries = crate::lexagraph::entries(data)?;
        let (entry, payload) = entries
            .into_iter()
            .find(|(entry, _)| entry.index == first.entry)
            .ok_or_else(|| {
                Error::invalid(format!(
                    "{} has no subfile #{}, which the index records",
                    first.archive, first.entry
                ))
            })?;
        // Each instance must still reproduce from the archive.
        for instance in group {
            let begin = instance.offset.checked_sub(entry.offset).ok_or_else(|| {
                Error::invalid(format!(
                    "index offset {} precedes subfile #{} of {}",
                    instance.offset, instance.entry, instance.archive
                ))
            })?;
            let finish = begin
                .checked_add(instance.length)
                .ok_or_else(|| Error::invalid("index entry overflows".into()))?;
            if finish > payload.len() {
                return invalid(format!(
                    "index entry {}#{} at {} runs past its subfile; rebuild the index",
                    instance.archive, instance.entry, instance.offset
                ));
            }
            let (spaced, joined) = crate::search::readings(&payload[begin..finish]);
            let fresh_joined = (joined.text != spaced.text).then(|| joined.text.clone());
            if spaced.text != instance.reading
                || fresh_joined.as_deref() != instance.joined.as_deref()
            {
                return invalid(format!(
                    "index entry {}#{} at {} does not reproduce from the archive (readings differ); rebuild the index",
                    instance.archive, instance.entry, instance.offset
                ));
            }
        }
        // The group's whole byte span is the unit a boundary-spanning phrase lives in.
        let group_start = first.offset - entry.offset;
        let group_end = last.offset - entry.offset + last.length;
        // Resolve through the same group matcher the other modes use, so all three agree.
        let spans: Vec<(usize, usize)> = group
            .iter()
            .map(|instance| (instance.offset - entry.offset, instance.length))
            .collect();
        let decoded = crate::command::deserialize(&payload[group_start..group_end]);
        let mut match_offset = None;
        let mut match_length = None;
        let mut literal_spans = Vec::new();
        if let Some(needle) = needle {
            // `find_in_group` returns an inclusive start and an **exclusive end**; the length is
            // their difference, not the end offset.
            let Some((relative, end)) =
                crate::search::find_in_group(payload, &spans, needle, query.ignore_case)
            else {
                return invalid(format!(
                    "index hit {}#{} at {} is not reproducible in the archive; rebuild the index",
                    first.archive, first.entry, first.offset
                ));
            };
            literal_spans =
                crate::search::bank_spans(&payload[relative..end], entry.offset + relative);
            match_offset = Some(entry.offset + relative);
            match_length = Some(end - relative);
        }
        // The string begins where a walk **back** from the match through the group's abutting
        // instances reaches, rather than at the first instance the grouping happened to record.
        let begin = match_offset
            .and_then(|offset| {
                crate::lexagraph::walk_back_to_chain_start(&spans, offset - entry.offset)
            })
            .unwrap_or(group_start);
        let anchored = (begin, group_end - begin);
        let anchor = if query.match_offset {
            "match"
        } else {
            "string"
        };
        let reported_offset = if query.match_offset {
            match_offset
        } else {
            Some(entry.offset + anchored.0)
        };
        let reported_length = if query.match_offset {
            match_length.unwrap_or(anchored.1)
        } else {
            anchored.1
        };
        results.push(serde_json::json!({
            "source": format!("{}#{}@{}", first.archive, first.entry, first.address),
            "archive": first.archive,
            "entry": first.entry,
            "address": first.address,
            "class": first.class,
            "instances": group.len(),
            "bank":first.bank,"row":first.number,"literal_spans":literal_spans,
            "offset": first.offset,
            "length": group_end - group_start,
            "string_offset": entry.offset + anchored.0,
            "string_length": anchored.1,
            "match_offset": match_offset,
            "match_length": match_length,
            "anchor": anchor,
            "reported_offset": reported_offset,
            "reported_length": reported_length,
            "matched": matched,
            "reading": reading,
            "script": first.script,
            "language": first.language,
            "language_guess":crate::lexagraph::script_profile(&decoded).1,
            "text": decoded,
        }));
    }
    Ok(SearchReport {
        total,
        selected_instances,
        verified_instances,
        results,
    })
}
