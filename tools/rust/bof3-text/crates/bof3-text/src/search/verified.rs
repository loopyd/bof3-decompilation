use super::{LanguageGuess, Span, literal_script_profile, script_profile};
use crate::{
    Error, ErrorKind, Result,
    catalog::{self, Layout, Selection, Selector, Source},
    extract, interchange,
    models::invalid,
    query as rows,
};
use serde::{Deserialize, Serialize};
use serde_json::{Value, json};

/// Direct search parameters. Missing selectors include all verified layouts.
#[derive(Clone, Debug, Default)]
pub struct SearchOptions {
    /// Limit the source, entry, layout, bank or row.
    pub selector: Selector,
    /// Visible text to match.
    pub grep: String,
    /// Compare ASCII letters without case distinctions.
    pub ignore_case: bool,
    /// Maximum returned hits. Zero requests all hits.
    pub limit: usize,
}

/// A visible match in a single independent row.
#[derive(Debug, Serialize)]
pub struct SearchHit {
    /// Original logical source.
    pub source: String,
    /// EMI entry, absent in executables.
    pub entry: Option<usize>,
    /// Verified layout discriminator.
    pub layout: Layout,
    /// Row, offsets and confidence information.
    #[serde(flatten)]
    pub hit: Match,
}

/// Matching allocation and its visible bytes.
#[derive(Debug, Serialize, Deserialize)]
pub struct Match {
    /// Zero-based bank, absent for literal allocations.
    pub bank: Option<usize>,
    /// One-based slot number for banked text or zero-based literal allocation.
    #[serde(alias = "number")]
    pub row: usize,
    /// Absolute start of the allocation.
    pub string_offset: usize,
    /// Length of the allocation.
    pub string_length: usize,
    /// Absolute start of the match.
    pub match_offset: usize,
    /// Distance through the last matched byte including intervening commands.
    pub match_length: usize,
    /// Ordered literal bytes of this match excluding commands and operands.
    pub literal_spans: Vec<Span>,
    /// Decoded allocation including markup.
    pub text: String,
    /// Visible phrase.
    pub matched: String,
    /// Rendering in which the phrase was found.
    pub reading: String,
    /// Detector confidence and reliability flag. An unreliable result is only a lead.
    pub language_guess: Option<LanguageGuess>,
}

/// Retrieve one layout's matching rows or command histogram in the CLI report format.
///
/// # Errors
/// Rejects invalid allocations and selections without a verified layout.
pub fn query(
    selection: &Selection<'_>,
    needle: Option<&str>,
    ignore_case: bool,
    match_offset: bool,
    commands: bool,
) -> Result<Value> {
    if selection.layout().bank_class().is_some() {
        let section = extract::parse_section(selection.payload)?;
        let source = selection.bank_source()?.to_string();
        if commands {
            let usage: Vec<_> = rows::command_usage(&section)
                .into_iter()
                .map(|(name, count)| json!({"command":name,"count":count}))
                .collect();
            return Ok(json!({"source":source,"usage":usage}));
        }
        let matches = rows::query(
            &section,
            needle,
            ignore_case,
            selection.emi()?.offset,
            match_offset,
        );
        return Ok(
            json!({"source":source,"matched":matches.len(),"rows":section.rows(),"matches":matches}),
        );
    }
    let document: Value = serde_json::from_slice(&interchange::export(selection)?)?;
    rows::literal(document, needle, ignore_case, match_offset, commands)
}

/// Search only verified layouts, in source, entry and allocation order.
///
/// # Errors
/// Rejects empty phrases, missing or duplicate sources, invalid selectors and malformed containers.
pub fn search(sources: &[Source<'_>], options: &SearchOptions) -> Result<Vec<SearchHit>> {
    if options.grep.trim().is_empty() {
        return invalid("search requires a nonempty visible phrase");
    }
    let selector = &options.selector;
    if selector.layout == Some(Layout::Heuristic) {
        return Err(Error::new(
            ErrorKind::Unverified,
            "use a retained index to search heuristic discoveries",
        ));
    }
    let sources = catalog::by_name(sources)?;
    if sources.is_empty()
        || selector
            .source
            .as_deref()
            .is_some_and(|key| !sources.contains_key(key))
    {
        return Err(Error::new(
            ErrorKind::MissingSource,
            "missing original search source",
        ));
    }
    let mut hits = Vec::new();
    for (name, data) in sources {
        if selector.source.as_deref().is_some_and(|s| s != name) {
            continue;
        }
        let source = Source::new(name, data)?;
        for selection in catalog::layouts(source)? {
            if selector
                .entry
                .is_some_and(|entry| selection.entry() != Some(entry))
                || selector
                    .layout
                    .is_some_and(|layout| selection.layout() != layout)
                || (selector.bank.is_some() && selection.layout().bank_class().is_none())
            {
                continue;
            }
            let mut report = query(
                &selection,
                Some(&options.grep),
                options.ignore_case,
                true,
                false,
            )?;
            let rows = report["matches"]
                .as_array_mut()
                .ok_or_else(|| Error::invalid("query returned no rows".into()))?;
            for row in rows {
                let mut hit: Match = serde_json::from_value(row.take())?;
                if selector.bank.is_some_and(|n| hit.bank != Some(n))
                    || selector.row.is_some_and(|n| hit.row != n)
                {
                    continue;
                }
                hit.language_guess =
                    if selection.layout().bank_class().is_some() || hit.reading != "literal" {
                        script_profile(&hit.text).1
                    } else {
                        literal_script_profile(&hit.text).1
                    };
                hits.push(SearchHit {
                    source: name.to_owned(),
                    entry: selection.entry(),
                    layout: selection.layout(),
                    hit,
                });
                if options.limit != 0 && hits.len() == options.limit {
                    return Ok(hits);
                }
            }
        }
    }
    Ok(hits)
}
