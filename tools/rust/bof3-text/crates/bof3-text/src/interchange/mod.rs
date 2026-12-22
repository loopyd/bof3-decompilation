//! Editable JSON, source binding and fixed-allocation writes.

use serde::{Deserialize, Serialize};
use serde_json::Value;
use std::path::Path;

use crate::catalog::{self, Layout, Selection, Selector, Source, TextClass};
use crate::models::{self, invalid};
use crate::{
    Error, ErrorKind, Result, codecs, executable, extract, inline, lexagraph, monsters, pack::Plan,
    records, syntax,
};

mod request;
pub use crate::syntax::Extent;
pub use request::{Operation, execute};

/// Export a complete document for the selected layout, including every shared row.
///
/// # Errors
/// Returns the source and layout error if the selection cannot be decoded.
pub fn export(selection: &Selection<'_>) -> Result<Vec<u8>> {
    let source = selection.source;
    let path = Path::new(source.name);
    let data = source.bytes;
    let payload = selection.payload;
    let result = (|| match selection.layout {
        Layout::Dialogue | Layout::Battle => {
            let section = extract::parse_section(payload)?;
            let document = extract::document(&section, &selection.bank_source()?, data);
            Ok(syntax::render_json(&document)?.into_bytes())
        }
        Layout::Inline => inline::render(&inline::extract(path, data, selection.emi()?, payload)?),
        Layout::RecordNames => records::render(&records::extract(path, data)?),
        Layout::MonsterNames => {
            monsters::render(&monsters::extract(path, data, selection.emi()?, payload)?)
        }
        Layout::ExecutableAscii => executable::render(&executable::extract(path, data)?),
        Layout::Heuristic => Err(Error::new(
            ErrorKind::Unverified,
            "raw text requires an explicit extent",
        )),
    })();
    result.map_err(|error| error.at_source(source.name, selection.entry()))
}

/// Export a bounded raw latch. Its document grants only an exact-length patch.
///
/// # Errors
/// Returns an error for an absent entry, an empty extent or a span outside its payload.
pub fn export_latch(source: Source<'_>, entry: usize, extent: Extent) -> Result<Vec<u8>> {
    let (descriptor, span) = latch_span(source, entry, extent)?;
    let document = syntax::Document {
        schema: syntax::DOCUMENT_SCHEMA.into(),
        version: models::DOCUMENT_VERSION,
        source: models::Source::new(
            source.name,
            Some(entry),
            descriptor.ram_ptr,
            TextClass::Heuristic,
        ),
        fingerprint: syntax::span_fingerprint(span),
        source_sha256: source.sha256(),
        banks: vec![vec![syntax::DocumentRow {
            number: 1,
            text: Some(codecs::decode(span)),
        }]],
        latch: Some(extent),
    };
    Ok(syntax::render_json(&document)?.into_bytes())
}

fn latch_span(source: Source<'_>, entry: usize, extent: Extent) -> Result<(models::Entry, &[u8])> {
    if extent.length == 0 {
        return invalid("latch length must be at least one byte");
    }
    let (descriptor, payload) = lexagraph::entries(source.bytes)?
        .into_iter()
        .find(|(e, _)| e.index == entry)
        .ok_or_else(|| {
            Error::new(
                ErrorKind::MissingSource,
                format!("archive has no subfile #{entry}"),
            )
        })?;
    let end = extent
        .offset
        .checked_add(extent.length)
        .ok_or_else(|| Error::invalid("latch extent overflows".into()))?;
    let span=payload.get(extent.offset..end).ok_or_else(||Error::invalid(format!(
        "latch #{entry}:{:#x}+{} runs past subfile #{entry} size {:#x}; the instance cannot be bounded",
        extent.offset,extent.length,payload.len())))?;
    Ok((descriptor, span))
}

/// Document metadata returned by syntax inspection and source-bound validation.
#[derive(Debug, Serialize)]
pub struct DocumentInfo {
    /// Editable document schema.
    pub schema: &'static str,
    /// Layout selected by the document.
    pub layout: Layout,
    /// Original logical source, including entry and address for bank documents.
    pub source: String,
    /// EMI entry, absent for executables.
    pub entry: Option<usize>,
    /// Number of rows, strings or names.
    pub rows: usize,
    /// Raw extent for a heuristic document.
    pub latch: Option<Extent>,
    /// Number of rows per bank.
    pub banks: Vec<usize>,
    /// Allocated bank slots or literal rows.
    pub used: usize,
    /// Pointer bank or raw extent fingerprint.
    pub fingerprint: Option<String>,
    /// Human-readable command summaries when requested.
    pub summaries: Vec<String>,
    /// Glyph command count when requested.
    pub glyphs: usize,
}

enum Document {
    Bank(syntax::Document),
    Inline(inline::Document),
    Records(records::Document),
    Monsters(monsters::Document),
    Executable(executable::Document),
}

impl Document {
    fn parse(bytes: &[u8]) -> Result<Self> {
        #[derive(Deserialize)]
        struct Header<'a> {
            schema: &'a str,
        }
        let header: Header<'_> = serde_json::from_slice(bytes)?;
        Ok(match header.schema {
            syntax::DOCUMENT_SCHEMA => {
                let text = std::str::from_utf8(bytes)
                    .map_err(|_| Error::invalid("document must be UTF-8".into()))?;
                let document = syntax::parse_json(text)?;
                if (document.source.class == TextClass::Heuristic) != document.latch.is_some() {
                    return invalid("only raw-text instances must carry a latch extent");
                }
                Self::Bank(document)
            }
            inline::SCHEMA => Self::Inline(inline::parse(bytes)?),
            records::SCHEMA => Self::Records(records::parse(bytes)?),
            monsters::SCHEMA => Self::Monsters(monsters::parse(bytes)?),
            executable::SCHEMA => Self::Executable(executable::parse(bytes)?),
            schema => {
                return Err(Error::new(
                    ErrorKind::Unsupported,
                    format!("unsupported schema {schema}"),
                ));
            }
        })
    }

    fn info(&self, commands: bool) -> Result<DocumentInfo> {
        let (layout, schema, source, entry, rows) = match self {
            Self::Bank(doc) => {
                return Ok(DocumentInfo {
                    schema: syntax::DOCUMENT_SCHEMA,
                    layout: doc.source.class.into(),
                    source: doc.source.to_string(),
                    entry: doc.source.entry,
                    rows: doc.rows(),
                    latch: doc.latch,
                    banks: doc.bank_sizes(),
                    used: doc.used(),
                    fingerprint: Some(doc.fingerprint.clone()),
                    summaries: if commands {
                        doc.summaries()
                    } else {
                        Vec::new()
                    },
                    glyphs: 0,
                });
            }
            Self::Inline(doc) => (
                Layout::Inline,
                inline::SCHEMA,
                &doc.source,
                Some(doc.entry),
                doc.strings.len(),
            ),
            Self::Records(doc) => (
                Layout::RecordNames,
                records::SCHEMA,
                &doc.source,
                Some(0),
                doc.names.len(),
            ),
            Self::Monsters(doc) => (
                Layout::MonsterNames,
                monsters::SCHEMA,
                &doc.source,
                Some(doc.entry),
                doc.names.len(),
            ),
            Self::Executable(doc) => (
                Layout::ExecutableAscii,
                executable::SCHEMA,
                &doc.source,
                None,
                doc.strings.len(),
            ),
        };
        let glyphs = match self {
            Self::Inline(doc) if commands => doc.glyph_count()?,
            _ => 0,
        };
        Ok(DocumentInfo {
            schema,
            layout,
            source: source.clone(),
            entry,
            rows,
            latch: None,
            banks: Vec::new(),
            used: rows,
            fingerprint: None,
            summaries: Vec::new(),
            glyphs,
        })
    }

    fn identity(&self) -> (&str, &str) {
        match self {
            Self::Bank(doc) => (&doc.source.archive, &doc.source_sha256),
            Self::Inline(doc) => (&doc.source, &doc.source_sha256),
            Self::Records(doc) => (&doc.source, &doc.source_sha256),
            Self::Monsters(doc) => (&doc.source, &doc.source_sha256),
            Self::Executable(doc) => (&doc.source, &doc.source_sha256),
        }
    }

    fn plan_literals(&self, plan: &mut Plan) -> Result<()> {
        match self {
            Self::Inline(document) => {
                for row in &document.strings {
                    plan.write(
                        row.file_offset,
                        row.capacity,
                        row.codec.encode_field(&row.text, row.capacity)?,
                    )?;
                }
            }
            Self::Executable(document) => {
                for row in &document.strings {
                    plan.write(row.file_offset, row.capacity, row.encode()?)?;
                }
            }
            Self::Records(document) => plan_names(plan, &document.names)?,
            Self::Monsters(document) => plan_names(plan, &document.names)?,
            Self::Bank(_) => return invalid("expected a literal document"),
        }
        Ok(())
    }
}

fn plan_names(plan: &mut Plan, names: &[records::Name]) -> Result<()> {
    for row in names {
        plan.write(
            row.file_offset,
            row.capacity,
            records::encode_name(&row.text, row.capacity)?,
        )?;
    }
    Ok(())
}

/// Inspect document syntax and codec validity without granting permission to write.
///
/// # Errors
/// Returns a schema, metadata, command or encoding error for an invalid document.
pub fn inspect(document: &[u8], commands: bool) -> Result<DocumentInfo> {
    Document::parse(document)?.info(commands)
}

fn stale(message: &str) -> Error {
    Error::new(ErrorKind::Stale, message)
}

fn plan_latch(
    source: Source<'_>,
    doc: &syntax::Document,
    extent: Extent,
    plan: &mut Plan,
) -> Result<()> {
    let entry = doc
        .source
        .entry
        .ok_or_else(|| Error::invalid("missing latch entry".into()))?;
    let (descriptor, span) = latch_span(source, entry, extent)?;
    if descriptor.ram_ptr != doc.source.address || doc.fingerprint != syntax::span_fingerprint(span)
    {
        return Err(stale(
            "document fingerprint or load address does not match this instance; re-extract before editing",
        ));
    }
    if doc.banks.len() != 1 || doc.banks[0].len() != 1 {
        return invalid("a raw-text document requires exactly one row");
    }
    let encoded = codecs::encode(doc.banks[0][0].text.as_deref().unwrap_or_default())?;
    let offset = descriptor.offset + extent.offset;
    if encoded.len() != extent.length {
        return Err(Error::capacity(encoded.len(),extent.length,format!(
            "raw-text instance {} has no proven allocation: {} byte(s) available but the edit encodes to {}; only a same-length edit can be packed",
            doc.source,extent.length,encoded.len())).at_rows(None,vec![1],Some(offset)));
    }
    plan.write(offset, extent.length, encoded)
}

fn check_metadata(original: &[u8], edited: &[u8]) -> Result<()> {
    let mut expected: Value = serde_json::from_slice(original)?;
    let actual: Value = serde_json::from_slice(edited)?;
    let field = if expected.get("names").is_some() {
        "names"
    } else {
        "strings"
    };
    if let Some(rows) = expected[field].as_array_mut() {
        for (index, row) in rows.iter_mut().enumerate() {
            row["text"] = actual[field][index]["text"].clone();
            if *row != actual[field][index] {
                let offset = row["file_offset"]
                    .as_u64()
                    .and_then(|offset| usize::try_from(offset).ok());
                return Err(stale(
                    "literal allocation or reference sites cannot be edited or relocated",
                )
                .at_rows(None, vec![index], offset));
            }
        }
    }
    if expected != actual {
        return Err(stale(
            "literal document metadata does not match this source layout",
        ));
    }
    Ok(())
}

fn plan_document(
    source: Source<'_>,
    digest: &str,
    body: &[u8],
    plan: &mut Plan,
) -> Result<DocumentInfo> {
    let document = Document::parse(body)?;
    let info = document.info(false)?;
    let (name, hash) = document.identity();
    let mut bind = || -> Result<()> {
        if name != source.name {
            return Err(stale(
                "document source does not match the original archive and entry; re-extract before editing",
            ));
        }
        if hash != digest {
            return Err(stale(
                "source_sha256 does not match the entire original archive; re-extract before editing",
            ));
        }
        if let Document::Bank(doc) = &document
            && let Some(extent) = doc.latch
        {
            return plan_latch(source, doc, extent, plan);
        }
        let selector = Selector {
            entry: info.entry,
            layout: Some(info.layout),
            ..Default::default()
        };
        let selection = catalog::select(&[source], &selector)?;
        if let Document::Bank(doc) = &document {
            let section = extract::parse_section(selection.payload)?;
            if doc.source != selection.bank_source()? {
                return Err(stale(
                    "document source does not match the original archive and entry; re-extract before editing",
                ));
            }
            if doc.fingerprint != extract::fingerprint(&section) {
                return Err(stale(
                    "document fingerprint does not match this block; re-extract before editing",
                ));
            }
            return plan.banks(selection.emi()?.offset, &section, doc);
        }
        check_metadata(&export(&selection)?, body)?;
        document.plan_literals(plan)
    };
    bind().map_err(|error| error.at_source(source.name, info.entry))?;
    Ok(info)
}

fn planned(source: Source<'_>, documents: &[&[u8]]) -> Result<(Plan, Vec<DocumentInfo>)> {
    if documents.is_empty() {
        return invalid("no editable documents supplied");
    }
    let digest = source.sha256();
    let mut plan = Plan::default();
    let infos = documents
        .iter()
        .map(|body| {
            plan_document(source, &digest, body, &mut plan)
                .map_err(|error| error.at_source(source.name, None))
        })
        .collect::<Result<Vec<_>>>()?;
    Ok((plan, infos))
}

/// Validate the document against its complete original without returning edited bytes.
///
/// # Errors
/// Reports source, allocation, shared-row, metadata, codec and capacity failures.
pub fn validate(source: Source<'_>, document: &[u8]) -> Result<DocumentInfo> {
    let (_, mut infos) = planned(source, &[document])?;
    infos
        .pop()
        .ok_or_else(|| Error::invalid("no document supplied".into()))
}

/// Rebuild an entire source from one exported document.
///
/// # Errors
/// Fails on invalid edits or when the rebuilt layout cannot reproduce the requested text.
pub fn repack(source: Source<'_>, document: &[u8]) -> Result<Vec<u8>> {
    repack_all(source, &[document])
}

/// Plan every edit against the same original before applying any of them.
///
/// # Errors
/// As for [`repack`]. Overlapping or conflicting writes also fail.
pub fn repack_all(source: Source<'_>, documents: &[&[u8]]) -> Result<Vec<u8>> {
    let (plan, infos) = planned(source, documents)?;
    let output = plan
        .apply(source.bytes)
        .map_err(|error| error.at_source(source.name, None))?;
    if output != source.bytes {
        let rebuilt = Source::new(source.name, &output)?;
        for (info, body) in infos.iter().zip(documents) {
            verify_edit(rebuilt, info, body)
                .map_err(|error| error.at_source(source.name, info.entry))?;
        }
    }
    Ok(output)
}

fn verify_edit(rebuilt: Source<'_>, info: &DocumentInfo, body: &[u8]) -> Result<()> {
    let actual = if let Some(latch) = info.latch {
        export_latch(
            rebuilt,
            info.entry
                .ok_or_else(|| Error::invalid("latch has no entry".into()))?,
            latch,
        )?
    } else {
        let selector = Selector {
            entry: info.entry,
            layout: Some(info.layout),
            ..Default::default()
        };
        export(&catalog::select(&[rebuilt], &selector)?)?
    };
    let mut expected: Value = serde_json::from_slice(body)?;
    let actual: Value = serde_json::from_slice(&actual)?;
    expected["source_sha256"] = actual["source_sha256"].clone();
    if info.fingerprint.is_some() {
        expected["fingerprint"] = actual["fingerprint"].clone();
        let banks = expected["banks"]
            .as_array_mut()
            .ok_or_else(|| Error::invalid("missing banks".into()))?;
        for (bank, rows) in banks.iter_mut().enumerate() {
            let rows = rows
                .as_array_mut()
                .ok_or_else(|| Error::invalid("missing rows".into()))?;
            for (row, edit) in rows.iter_mut().enumerate() {
                let now = &actual["banks"][bank][row];
                let requested = codecs::encode(edit["text"].as_str().unwrap_or_default())?;
                let found = codecs::encode(now["text"].as_str().unwrap_or_default())?;
                if found.starts_with(&requested)
                    && found[requested.len()..].iter().all(|byte| *byte == 0)
                {
                    *edit = now.clone();
                }
            }
        }
    }
    if expected != actual {
        return Err(Error::new(
            ErrorKind::Verification,
            "re-extraction did not reproduce the requested text",
        ));
    }
    Ok(())
}
