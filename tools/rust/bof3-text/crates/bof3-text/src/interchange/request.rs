use crate::{
    Result, analysis,
    catalog::{self, Layout, Selector, Source},
    models::invalid,
    search, verification,
};
use serde::Deserialize;
use serde_json::json;

/// The native operation selects one Rust API and determines the output format.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Operation {
    /// Return the verified identity and selected rows.
    Select,
    /// Search verified rows.
    Search,
    /// Return a row analysis.
    Analyze,
    /// Return the editable document.
    Export,
    /// Check an editable document against its original.
    Validate,
    /// Return complete rebuilt bytes.
    Repack,
    /// Compare supplied output with the document's authorized bytes.
    Verify,
}

#[derive(Deserialize)]
#[serde(deny_unknown_fields)]
struct Request {
    schema: String,
    source: Option<String>,
    entry: Option<usize>,
    layout: Option<Layout>,
    bank: Option<usize>,
    row: Option<usize>,
    grep: Option<String>,
    ignore_case: Option<bool>,
    limit: Option<usize>,
}

/// Execute one `bof3.text-request/v1` with caller-owned inputs.
///
/// Pass empty slices for inputs the operation does not consume. The result is JSON
/// except for [`Operation::Repack`], which returns the complete rebuilt source.
///
/// # Errors
/// Returns the same errors as the typed operation or an invalid-request diagnostic.
pub fn execute(
    operation: Operation,
    sources: &[Source<'_>],
    request: &[u8],
    document: &[u8],
    rebuilt: &[u8],
) -> Result<Vec<u8>> {
    let Request {
        schema,
        source,
        entry,
        layout,
        bank,
        row,
        grep,
        ignore_case,
        limit,
    } = serde_json::from_slice(request)?;
    if schema != "bof3.text-request/v1" {
        return invalid("expected bof3.text-request/v1");
    }
    if operation != Operation::Search
        && (grep.is_some() || ignore_case.is_some() || limit.is_some())
    {
        return invalid("search arguments require the search operation");
    }
    let requires_document = matches!(
        operation,
        Operation::Validate | Operation::Repack | Operation::Verify
    );
    if requires_document == document.is_empty() {
        return invalid("supply a document only for validate, repack or verify");
    }
    if operation != Operation::Verify && !rebuilt.is_empty() {
        return invalid("a rebuilt buffer is only valid for verify");
    }
    let selector = Selector {
        source,
        entry,
        layout,
        bank,
        row,
    };
    match operation {
        Operation::Search => {
            let options = search::SearchOptions {
                selector,
                grep: grep.unwrap_or_default(),
                ignore_case: ignore_case.unwrap_or_default(),
                limit: limit.unwrap_or_default(),
            };
            let hits = search::search(sources, &options)?;
            Ok(serde_json::to_vec(
                &json!({"schema":"bof3.text-search/v1","results":hits}),
            )?)
        }
        Operation::Select | Operation::Analyze | Operation::Export => {
            let selection = catalog::select(sources, &selector)?;
            if operation == Operation::Export {
                return super::export(&selection);
            }
            Ok(serde_json::to_vec(&analysis::analyze(&selection)?)?)
        }
        Operation::Validate | Operation::Repack | Operation::Verify => {
            let source = catalog::one_source(sources, selector.source.as_deref())?;
            if bank.is_some() || row.is_some() {
                return invalid("document operations apply to an entire layout");
            }
            if entry.is_some() || layout.is_some() {
                let info = super::inspect(document, false)?;
                if entry.is_some_and(|entry| info.entry != Some(entry))
                    || layout.is_some_and(|layout| info.layout != layout)
                {
                    return invalid("requested selector disagrees with document");
                }
            }
            if operation == Operation::Repack {
                return super::repack(source, document);
            }
            if operation == Operation::Verify {
                return Ok(serde_json::to_vec(&verification::verify(
                    source, document, rebuilt,
                )?)?);
            }
            let validation = super::validate(source, document)?;
            Ok(serde_json::to_vec(
                &json!({"schema":"bof3.text-validation/v1","document":validation}),
            )?)
        }
    }
}
